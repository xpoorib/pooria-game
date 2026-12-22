/* Text: TrueType fonts rasterised on demand into a shared glyph atlas (any
 * Unicode character the font has, no character list to declare), Arabic-script
 * joining and right-to-left ordering, wrapping and alignment. */
#include "pg.h"
#include "pg_arabic.h"
#include "pg_gfx.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "rlgl.h"

#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#endif
#define STBTT_STATIC
#define STB_TRUETYPE_IMPLEMENTATION
#include "external/stb_truetype.h"
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

extern const unsigned char pg_default_font[];
extern const unsigned int pg_default_font_size;

/* ---- fonts ------------------------------------------------------------------ */
typedef struct {
  unsigned char *data; /* owned TrueType data */
  stbtt_fontinfo info;
  double asc, desc, em; /* ascent/descent per em; em = font units per em */
  bool bitmap;
  Font bmp; /* .fnt or image fonts */
} PgFont;

static void flush_atlas(void);
static void font_free(void *item) {
  PgFont *f = item;
  flush_atlas();
  if (f->bitmap) UnloadFont(f->bmp);
  free(f->data);
}
PG_POOL(fonts, "font", PgFont, font_free);
static int64_t default_font, current_font;

static bool font_init(PgFont *f, const unsigned char *data) {
  int off = stbtt_GetFontOffsetForIndex(data, 0);
  if (off < 0 || !stbtt_InitFont(&f->info, data, off)) return false;
  int asc, desc, gap;
  stbtt_GetFontVMetrics(&f->info, &asc, &desc, &gap);
  f->em = 1.0 / stbtt_ScaleForMappingEmToPixels(&f->info, 1);
  f->asc = asc / f->em;
  f->desc = (gap - desc) / f->em;
  return true;
}

static PgFont *font_now(VM *vm, int64_t id) {
  if (id == 0) id = current_font;
  if (id == 0) {
    if (!default_font) {
      PgFont *f = pg_pool_add(&fonts, &default_font);
      if (!font_init(f, pg_default_font)) pg_fail(vm, "asset", "the built-in font is damaged");
    }
    id = default_font;
  }
  return pg_pool_get(vm, &fonts, id);
}

/* ---- glyph atlas --------------------------------------------------------------- */
enum { PAGE = 1024, MAX_PAGES = 4 };
typedef struct { uint64_t key; int page; float x, y, w, h, ox, oy, adv; } Glyph;
static Glyph *cache;
static int cache_cap, cache_n;
static struct { Texture2D tex; int x, y, row; } pages[MAX_PAGES];
static int n_pages;

static void flush_atlas(void) {
  if (n_pages) rlDrawRenderBatchActive();
  for (int i = 0; i < n_pages; i++) pages[i].x = pages[i].y = pages[i].row = 0;
  if (cache) memset(cache, 0, (size_t)cache_cap * sizeof *cache);
  cache_n = 0;
}

void pg_text_shutdown(void) {
  pg_pool_clear(&fonts);
  for (int i = 0; i < n_pages; i++) UnloadTexture(pages[i].tex);
  memset(pages, 0, sizeof pages);
  free(cache);
  cache = NULL;
  n_pages = cache_cap = cache_n = 0;
  default_font = current_font = 0;
}

static Glyph *cache_slot(uint64_t key) {
  uint64_t h = key * 0x9e3779b97f4a7c15u;
  for (uint32_t i = (uint32_t)(h >> 32);; i++) {
    Glyph *g = &cache[i & (uint32_t)(cache_cap - 1)];
    if (g->key == key || g->key == 0) return g;
  }
}

/* Finds room for w x h pixels; false when every page is full. */
static bool atlas_place(int w, int h, int *page, int *x, int *y) {
  for (int p = 0; p < MAX_PAGES; p++) {
    if (p == n_pages) {
      Image img = {MemAlloc(PAGE * PAGE * 2), PAGE, PAGE, 1, PIXELFORMAT_UNCOMPRESSED_GRAY_ALPHA};
      pages[p].tex = LoadTextureFromImage(img);
      UnloadImage(img);
      if (!pages[p].tex.id) return false;
      SetTextureFilter(pages[p].tex, TEXTURE_FILTER_BILINEAR);
      pages[p].x = pages[p].y = pages[p].row = 0;
      n_pages++;
    }
    if (pages[p].x + w > PAGE) { pages[p].y += pages[p].row; pages[p].x = pages[p].row = 0; }
    if (pages[p].y + h > PAGE) continue;
    *page = p; *x = pages[p].x; *y = pages[p].y;
    pages[p].x += w;
    if (h > pages[p].row) pages[p].row = h;
    return true;
  }
  return false;
}

static const Glyph *glyph_of(PgFont *f, int64_t font_id, int px, uint32_t cp, uint32_t alt) {
  if (!cache) { cache_cap = 4096; cache = por_calloc((size_t)cache_cap, sizeof *cache); }
  uint64_t key = (1ull << 63) | ((uint64_t)(font_id & 0xffffff) << 33) | ((uint64_t)px << 21) | cp;
  Glyph *g = cache_slot(key);
  if (g->key) return g;
  if (cache_n * 4 >= cache_cap * 3) { flush_atlas(); g = cache_slot(key); }
  int index = stbtt_FindGlyphIndex(&f->info, (int)cp);
  if (!index && alt) index = stbtt_FindGlyphIndex(&f->info, (int)alt);
  float scale = stbtt_ScaleForMappingEmToPixels(&f->info, (float)px);
  int adv, lsb, x0, y0, x1, y1, page = 0, x = 0, y = 0;
  stbtt_GetGlyphHMetrics(&f->info, index, &adv, &lsb);
  stbtt_GetGlyphBitmapBox(&f->info, index, scale, scale, &x0, &y0, &x1, &y1);
  int w = x1 - x0, h = y1 - y0;
  if (w > 0 && h > 0 && w < PAGE - 2 && h < PAGE - 2) {
    if (!atlas_place(w + 2, h + 2, &page, &x, &y)) {
      flush_atlas();
      g = cache_slot(key);
      if (!atlas_place(w + 2, h + 2, &page, &x, &y)) w = h = 0;
    }
  } else w = h = 0;
  if (w > 0) {
    unsigned char *cover = por_calloc((size_t)(w + 2) * (size_t)(h + 2), 1);
    unsigned char *ga = por_alloc((size_t)(w + 2) * (size_t)(h + 2) * 2);
    stbtt_MakeGlyphBitmap(&f->info, cover + (w + 2) + 1, w, h, w + 2, scale, scale, index);
    for (int i = 0; i < (w + 2) * (h + 2); i++) { ga[2 * i] = 255; ga[2 * i + 1] = cover[i]; }
    UpdateTextureRec(pages[page].tex, (Rectangle){(float)x, (float)y, (float)(w + 2), (float)(h + 2)}, ga);
    free(ga);
    free(cover);
  }
  *g = (Glyph){key, page, (float)(x + 1), (float)(y + 1), (float)w, (float)h, (float)x0, (float)y0, (float)adv * scale};
  cache_n++;
  return g;
}

/* ---- text layout ----------------------------------------------------------------- */
enum { L, R, AL, EN, AN, ES, ET, CS, NSM, WS, ON, BN };
typedef struct { uint32_t cp, alt; uint8_t type, lvl; bool mark; } Ch;
static Ch *line;
static int line_cap;

static uint32_t next_cp(const char **s, const char *end) {
  const unsigned char *p = (const unsigned char *)*s;
  int left = (int)(end - *s), n = p[0] < 0x80 ? 1 : p[0] >= 0xf0 ? 4 : p[0] >= 0xe0 ? 3 : p[0] >= 0xc0 ? 2 : 0;
  if (n == 1) { (*s)++; return p[0]; }
  if (n == 0 || n > left) { (*s)++; return 0xfffd; }
  uint32_t c = p[0] & (0x7f >> n);
  for (int i = 1; i < n; i++) {
    if ((p[i] & 0xc0) != 0x80) { (*s)++; return 0xfffd; }
    c = (c << 6) | (p[i] & 0x3f);
  }
  *s += n;
  return c;
}

static bool in(uint32_t c, uint32_t lo, uint32_t hi) { return c >= lo && c <= hi; }

static uint8_t bidi_type(uint32_t c) {
  if (c < 0x80) {
    if (in(c | 32, 'a', 'z')) return L;
    if (in(c, '0', '9')) return EN;
    if (c == '+' || c == '-') return ES;
    if (c == '#' || c == '$' || c == '%') return ET;
    if (c == ',' || c == '.' || c == '/' || c == ':') return CS;
    if (c == ' ' || c == '\t') return WS;
    return c < 0x20 ? BN : ON;
  }
  if (c < 0x590) {
    if (in(c, 0x300, 0x36f)) return NSM;
    if (c == 0xa0) return CS;
    if (in(c, 0xa2, 0xa5) || c == 0xb0 || c == 0xb1) return ET;
    if (c == 0xb2 || c == 0xb3 || c == 0xb9) return EN;
    return in(c, 0xa1, 0xbf) && c != 0xaa && c != 0xb5 && c != 0xba ? ON : c == 0xd7 || c == 0xf7 ? ON : L;
  }
  if (c < 0x700) {
    if (in(c, 0x591, 0x5bd) || in(c, 0x610, 0x61a) || in(c, 0x64b, 0x65f) || c == 0x670 || in(c, 0x6d6, 0x6dc) ||
        in(c, 0x6df, 0x6e4) || c == 0x6e7 || c == 0x6e8 || in(c, 0x6ea, 0x6ed)) return NSM;
    if (in(c, 0x6f0, 0x6f9)) return EN; /* Persian digits */
    if (in(c, 0x660, 0x669) || c == 0x66b || c == 0x66c || c < 0x606) return c < 0x600 ? R : AN;
    if (c == 0x60c) return CS;
    if (c == 0x66a || c == 0x609 || c == 0x60a) return ET;
    if (c == 0x606 || c == 0x607 || c == 0x60e || c == 0x60f || c == 0x6de || c == 0x6e9) return ON;
    return AL;
  }
  if (c < 0x780 || in(c, 0x8a0, 0x8ff) || in(c, 0xfb50, 0xfdff) || in(c, 0xfe70, 0xfefc)) return AL;
  if (in(c, 0x7c0, 0x89f) || in(c, 0xfb1d, 0xfb4f) || c == 0x200f) return R;
  if (in(c, 0x200b, 0x200d) || c == 0xfeff || in(c, 0x202a, 0x202e) || in(c, 0x2066, 0x2069)) return BN;
  if (in(c, 0x2000, 0x200a) || c == 0x2028 || c == 0x3000) return WS;
  if (in(c, 0x20a0, 0x20cf) || in(c, 0x2030, 0x2034)) return ET;
  if (c == 0x2212) return ES;
  if (in(c, 0x2010, 0x2070) || in(c, 0x2190, 0x2bff) || in(c, 0x3001, 0x3020)) return ON;
  return L;
}

static const uint16_t *forms_of(uint32_t cp) {
  int lo = 0, hi = (int)(sizeof arabic_forms / sizeof *arabic_forms) - 1;
  while (lo <= hi) {
    int mid = (lo + hi) / 2;
    if (arabic_forms[mid][0] == cp) return arabic_forms[mid];
    if (arabic_forms[mid][0] < cp) lo = mid + 1; else hi = mid - 1;
  }
  return NULL;
}

static bool links_next(uint32_t cp) { /* joins with the following letter */
  const uint16_t *f = forms_of(cp);
  return cp == 0x640 || cp == 0x200d || (f && f[3]);
}
static bool links_prev(uint32_t cp) { /* joins with the preceding letter */
  const uint16_t *f = forms_of(cp);
  return cp == 0x640 || cp == 0x200d || (f && f[2]);
}

/* Replaces letters by their contextual forms; returns the new length. */
static int join_letters(Ch *v, int n) {
  for (int i = 0; i < n; i++) { /* choose forms from the original letters (kept in alt) */
    const uint16_t *f = forms_of(v[i].alt);
    if (!f) continue;
    int p = i - 1, q = i + 1;
    while (p >= 0 && v[p].mark) p--;
    while (q < n && v[q].mark) q++;
    bool before = p >= 0 && links_next(v[p].alt) && links_prev(v[i].alt);
    bool after = q < n && links_prev(v[q].alt) && links_next(v[i].alt);
    int k = before && after && f[4] ? 4 : before && f[2] ? 2 : after && f[3] ? 3 : 1;
    if (f[k]) v[i].cp = f[k];
  }
  int out = 0;
  for (int i = 0; i < n; i++) {
    if (v[i].alt == 0x644 && i + 1 < n) /* lam + alef become one glyph */
      for (int k = 0; k < 4; k++)
        if (lam_alef[k][0] == v[i + 1].alt) {
          bool joined = v[i].cp == forms_of(0x644)[4];
          v[i].cp = v[i].alt = lam_alef[k][joined ? 2 : 1];
          v[i + 1].type = BN;
        }
    if (v[i].type != BN) v[out++] = v[i]; /* zero-width joiners are not drawn */
  }
  return out;
}

static uint32_t mirrored(uint32_t c) {
  static const uint16_t m[][2] = {{'(', ')'}, {'<', '>'}, {'[', ']'}, {'{', '}'}, {0xab, 0xbb}, {0x2039, 0x203a}};
  for (int i = 0; i < 6; i++) {
    if (c == m[i][0]) return m[i][1];
    if (c == m[i][1]) return m[i][0];
  }
  return c;
}

/* The implicit part of the Unicode Bidirectional Algorithm (UAX #9): rules W1-W7,
 * N1-N2, I1-I2, L1-L4. Explicit embedding controls and bracket pairing are not used. */
static void reorder(Ch *v, int n) {
  int para = 0;
  for (int i = 0; i < n; i++)
    if (v[i].type == L || v[i].type == R || v[i].type == AL) { para = v[i].type != L; break; }
  uint8_t base = para ? R : L, last = base;
  uint8_t *t = por_alloc((size_t)n * 2 + 1), *orig = t + n;
  for (int i = 0; i < n; i++) orig[i] = t[i] = v[i].type;
  for (int i = 0; i < n; i++) if (t[i] == NSM) t[i] = i ? t[i - 1] : base;
  for (int i = 0; i < n; i++) {
    if (t[i] == L || t[i] == R || t[i] == AL) last = t[i];
    else if (t[i] == EN && last == AL) t[i] = AN;
  }
  for (int i = 0; i < n; i++) if (t[i] == AL) t[i] = R;
  for (int i = 1; i + 1 < n; i++)
    if (t[i - 1] == t[i + 1] && ((t[i] == CS && (t[i - 1] == EN || t[i - 1] == AN)) || (t[i] == ES && t[i - 1] == EN))) t[i] = t[i - 1];
  for (int i = 0; i < n; i++)
    if (t[i] == ET) {
      int j = i;
      while (j < n && t[j] == ET) j++;
      if ((i && t[i - 1] == EN) || (j < n && t[j] == EN)) for (int k = i; k < j; k++) t[k] = EN;
      i = j - 1;
    }
  last = base;
  for (int i = 0; i < n; i++) {
    if (t[i] == ES || t[i] == ET || t[i] == CS) t[i] = ON;
    if (t[i] == L || t[i] == R) last = t[i];
    else if (t[i] == EN && last == L) t[i] = L;
  }
  for (int i = 0; i < n; i++)
    if (t[i] == ON || t[i] == WS) {
      int j = i;
      while (j < n && (t[j] == ON || t[j] == WS)) j++;
      uint8_t p = i ? (t[i - 1] == L ? L : R) : base, q = j < n ? (t[j] == L ? L : R) : base;
      for (int k = i; k < j; k++) t[k] = p == q ? p : base;
      i = j - 1;
    }
  int top = 0;
  for (int i = 0; i < n; i++) {
    v[i].lvl = (uint8_t)(para ? (t[i] == R ? 1 : 2) : t[i] == L ? 0 : t[i] == R ? 1 : 2);
    if (v[i].lvl > top) top = v[i].lvl;
  }
  for (int i = n - 1; i >= 0 && orig[i] == WS; i--) v[i].lvl = (uint8_t)para;
  free(t);
  for (int lvl = top; lvl > 0; lvl--)
    for (int i = 0; i < n; i++)
      if (v[i].lvl >= lvl) {
        int j = i;
        while (j < n && v[j].lvl >= lvl) j++;
        for (int p = i, q = j - 1; p < q; p++, q--) { Ch c = v[p]; v[p] = v[q]; v[q] = c; }
        i = j;
      }
  for (int i = 0; i < n; i++) {
    if (v[i].lvl & 1) v[i].cp = mirrored(v[i].cp);
    if (v[i].mark && (v[i].lvl & 1)) { /* marks follow their letter */
      int j = i;
      while (j < n && v[j].mark) j++;
      if (j < n) { Ch c = v[j]; memmove(v + i + 1, v + i, (size_t)(j - i) * sizeof *v); v[i] = c; }
      i = j;
    }
  }
}

/* Lays out one line in visual order into `line`; returns the number of characters. */
static int layout(const char *s, int len) {
  const char *end = s + len;
  int n = 0;
  bool rtl = false;
  while (s < end) {
    if (n == line_cap) { line_cap = line_cap ? line_cap * 2 : 256; line = por_realloc(line, (size_t)line_cap * sizeof *line); }
    uint32_t c = next_cp(&s, end);
    if (c == '\t') c = ' ';
    uint8_t type = c < 0x300 ? (uint8_t)(c < 0x20 ? BN : L) : bidi_type(c);
    if (type == R || type == AL || type == AN) rtl = true;
    line[n++] = (Ch){c, c, type, 0, type == NSM};
  }
  if (rtl) for (int i = 0; i < n; i++) if (line[i].cp < 0x300) line[i].type = bidi_type(line[i].cp);
  n = join_letters(line, n);
  if (rtl && n > 0) reorder(line, n);
  return n;
}

/* The same algorithm on plain text, so that tests can compare it with a reference. */
PG_FN(text_visual) {
  const char *s = AT(0);
  PG_CHECK();
  int n = layout(s, (int)strlen(s));
  Buf b;
  buf_init(&b);
  for (int i = 0; i < n; i++) {
    int size = 0;
    const char *u = CodepointToUTF8((int)line[i].cp, &size);
    buf_write(&b, u, (size_t)size);
  }
  Value v = val_obj(str_new(vm, b.data ? b.data : "", (int)b.len));
  buf_free(&b);
  return v;
}

/* ---- measuring and drawing ------------------------------------------------------- */
static int raster_size(double px) {
  if (px < 5) px = 5;
  if (px <= 48) return (int)lround(px);
  int step = px <= 96 ? 4 : px <= 192 ? 8 : 16;
  int n = (int)ceil(px / step) * step;
  return n > 512 ? 512 : n;
}

static double bitmap_advance(const PgFont *f, uint32_t cp, double size) {
  int i = GetGlyphIndex(f->bmp, (int)cp);
  float w = f->bmp.glyphs[i].advanceX ? (float)f->bmp.glyphs[i].advanceX : f->bmp.recs[i].width + 1;
  return w * size / f->bmp.baseSize;
}

/* Draws one line when color is set; returns its width. */
static double run(PgFont *f, int64_t id, const char *s, int len, double x, double y, double size, const Color *color) {
  int n = layout(s, len);
  double pen = 0, prev_x = 0, prev_adv = 0;
  if (f->bitmap) {
    for (int i = 0; i < n; i++) {
      if (color) DrawTextCodepoint(f->bmp, (int)line[i].cp, (Vector2){(float)(x + pen), (float)y}, (float)size, *color);
      pen += bitmap_advance(f, line[i].cp, size);
    }
    return pen;
  }
  double scale = pg_window_open() ? pg_draw_scale() : 1;
  int px = raster_size(size * scale);
  double k = size / px, base = y + f->asc * size;
  if (!color) { /* measuring needs neither window nor atlas */
    float unit = stbtt_ScaleForMappingEmToPixels(&f->info, (float)size);
    for (int i = 0; i < n; i++) {
      if (line[i].mark) continue;
      int g = stbtt_FindGlyphIndex(&f->info, (int)line[i].cp), adv, lsb;
      if (!g) g = stbtt_FindGlyphIndex(&f->info, (int)line[i].alt);
      stbtt_GetGlyphHMetrics(&f->info, g, &adv, &lsb);
      pen += adv * unit;
    }
    return pen;
  }
  bool snap = fabs(k * scale - 1) < 0.02;
  for (int i = 0; i < n; i++) {
    const Glyph *g = glyph_of(f, id, px, line[i].cp, line[i].alt);
    double gx = x + pen + g->ox * k, gy = base + g->oy * k;
    if (line[i].mark) gx = prev_x + (prev_adv - g->w * k) / 2;
    if (snap) { gx = floor(gx * scale + 0.5) / scale; gy = floor(gy * scale + 0.5) / scale; }
    if (g->w > 0)
      DrawTexturePro(pages[g->page].tex, (Rectangle){g->x, g->y, g->w, g->h},
                     (Rectangle){(float)gx, (float)gy, (float)(g->w * k), (float)(g->h * k)}, (Vector2){0, 0}, 0, *color);
    if (!line[i].mark) { prev_x = x + pen; prev_adv = g->adv * k; pen += g->adv * k; }
  }
  return pen;
}

static double line_height(const PgFont *f, double size) {
  return f->bitmap ? size * 1.2 : (f->asc + f->desc) * size;
}

static int64_t id_of(int64_t id) { return id ? id : current_font ? current_font : default_font; }

/* Several lines separated by \n; ax aligns each line, ay the whole block. */
static void draw_block(VM *vm, int64_t font, const char *s, double x, double y, double size, Color c, double ax, double ay) {
  PgFont *f = font_now(vm, font);
  if (!f) return;
  font = id_of(font);
  double lh = line_height(f, size);
  int lines = 1;
  for (const char *p = s; *p; p++) lines += *p == '\n';
  y -= ay * lh * lines;
  for (const char *p = s;; y += lh) {
    int len = (int)strcspn(p, "\n");
    double w = ax != 0 ? run(f, font, p, len, 0, 0, size, NULL) : 0;
    run(f, font, p, len, x - ax * w, y, size, &c);
    if (!p[len]) break;
    p += len + 1;
  }
}

static bool size_ok(VM *vm, double size) {
  if (!vm->has_error && !(size > 0 && size <= 4096)) pg_fail(vm, "value", "text size %g is out of range", size);
  return !vm->has_error;
}
#define SIZE(v) do { if (!size_ok(vm, v)) return val_nil(); } while (0)
#define DRAW() do { PG_CHECK(); if (!pg_need_window(vm)) return val_nil(); } while (0)

PG_FN(text) { const char *s = AT(0); double x = AN(1), y = AN(2), z = AN(3); Color c = pg_color(AI(4)); SIZE(z); DRAW(); draw_block(vm, 0, s, x, y, z, c, 0, 0); return val_nil(); }
PG_FN(text_center) { const char *s = AT(0); double x = AN(1), y = AN(2), z = AN(3); Color c = pg_color(AI(4)); SIZE(z); DRAW(); draw_block(vm, 0, s, x, y, z, c, 0.5, 0.5); return val_nil(); }
PG_FN(text_right) { const char *s = AT(0); double x = AN(1), y = AN(2), z = AN(3); Color c = pg_color(AI(4)); SIZE(z); DRAW(); draw_block(vm, 0, s, x, y, z, c, 1, 0); return val_nil(); }
PG_FN(text_anchor) { const char *s = AT(0); double x = AN(1), y = AN(2), z = AN(3); Color c = pg_color(AI(4)); double ax = AN(5), ay = AN(6); SIZE(z); DRAW(); draw_block(vm, 0, s, x, y, z, c, ax, ay); return val_nil(); }

PG_FN(text_width) {
  const char *s = AT(0);
  double size = AN(1), best = 0;
  SIZE(size);
  PgFont *f = font_now(vm, 0);
  PG_CHECK();
  for (const char *p = s;;) {
    int len = (int)strcspn(p, "\n");
    best = fmax(best, run(f, id_of(0), p, len, 0, 0, size, NULL));
    if (!p[len]) break;
    p += len + 1;
  }
  return val_num(best);
}

PG_FN(text_line_height) { double size = AN(0); SIZE(size); PgFont *f = font_now(vm, 0); PG_CHECK(); return val_num(line_height(f, size)); }

/* Breaks text into lines of at most `width`; draws them when color is set. Returns the height. */
static double box(PgFont *f, const char *s, double x, double y, double width, double size, const Color *color, double align) {
  double lh = line_height(f, size), top = y;
  int64_t id = id_of(0);
  while (*s) {
    int para = (int)strcspn(s, "\n"), end = 0, at = 0;
    while (at < para) { /* take words while they fit */
      int next = at;
      while (next < para && s[next] == ' ') next++;
      next += (int)strcspn(s + next, " \n");
      if (run(f, id, s, next, 0, 0, size, NULL) > width) break;
      end = at = next;
    }
    if (end == 0 && para > 0) { /* a single long word: break between characters */
      const char *p = s;
      do { end = (int)(p - s); next_cp(&p, s + para); } while (p < s + para && run(f, id, s, (int)(p - s), 0, 0, size, NULL) <= width);
      if (run(f, id, s, (int)(p - s), 0, 0, size, NULL) <= width || end == 0) end = (int)(p - s);
    }
    if (color) {
      double w = align != 0 ? run(f, id, s, end, 0, 0, size, NULL) : 0;
      run(f, id, s, end, x + (width - w) * align, y, size, color);
    }
    y += lh;
    s += end;
    if (end < para) while (*s == ' ') s++;
    else if (*s == '\n') { s++; if (!*s) y += lh; }
  }
  return y - top;
}

PG_FN(text_box) {
  const char *s = AT(0);
  double x = AN(1), y = AN(2), w = AN(3), size = AN(4);
  Color c = pg_color(AI(5));
  double align = AN(6);
  SIZE(size);
  DRAW();
  PgFont *f = font_now(vm, 0);
  PG_CHECK();
  return val_num(box(f, s, x, y, w, size, &c, align));
}

PG_FN(text_box_height) {
  const char *s = AT(0);
  double w = AN(1), size = AN(2);
  SIZE(size);
  PgFont *f = font_now(vm, 0);
  PG_CHECK();
  return val_num(box(f, s, 0, 0, w, size, NULL, 0));
}

/* ---- font natives ------------------------------------------------------------------- */
PG_FN(font_load) {
  const char *path = AT(0);
  DRAW();
  int64_t id;
  if (IsFileExtension(path, ".fnt;.png;.bmp")) {
    Font b = LoadFont(path);
    if (!IsFontValid(b) || b.texture.id == GetFontDefault().texture.id) { pg_fail(vm, "asset", "cannot load the bitmap font '%s'", path); return val_nil(); }
    PgFont *f = pg_pool_add(&fonts, &id);
    f->bitmap = true;
    f->bmp = b;
    SetTextureFilter(b.texture, TEXTURE_FILTER_POINT);
    return val_int(id);
  }
  int size = 0;
  unsigned char *data = pg_file_load(path, &size);
  PgFont tmp = {0};
  if (!data || size < 12 || !font_init(&tmp, data)) { free(data); pg_fail(vm, "asset", "cannot load the font '%s': missing file or not a TrueType font", path); return val_nil(); }
  PgFont *f = pg_pool_add(&fonts, &id);
  *f = tmp;
  f->data = data;
  return val_int(id);
}

PG_FN(font_unload) {
  int64_t id = AI(0);
  PG_CHECK();
  if (id == current_font) current_font = 0;
  if (id != default_font) pg_pool_remove(&fonts, id);
  return val_nil();
}

PG_FN(font_select) { int64_t id = AI(0); PG_CHECK(); if (id && !pg_pool_get(vm, &fonts, id)) return val_nil(); current_font = id; return val_nil(); }

PG_FN(font_has) { /* can this font show every character of the text? */
  int64_t id = AI(0);
  const char *s = AT(1), *end = s + strlen(s);
  PgFont *f = vm->has_error ? NULL : font_now(vm, id);
  PG_CHECK();
  while (s < end) {
    int cp = (int)next_cp(&s, end);
    if (cp > 32 && bidi_type((uint32_t)cp) != BN && (f->bitmap ? GetGlyphInfo(f->bmp, cp).value != cp : !stbtt_FindGlyphIndex(&f->info, cp))) return val_bool(false);
  }
  return val_bool(true);
}

const NativeEntry pg_text_natives[] = {
    {"text", text, 5}, {"text_center", text_center, 5}, {"text_right", text_right, 5},
    {"text_anchor", text_anchor, 7}, {"text_width", text_width, 2}, {"text_line_height", text_line_height, 1},
    {"text_box", text_box, 7}, {"text_box_height", text_box_height, 3}, {"text_visual", text_visual, 1},
    {"font_load", font_load, 1}, {"font_unload", font_unload, 1}, {"font_select", font_select, 1},
    {"font_has", font_has, 2}, {0, 0, 0}};

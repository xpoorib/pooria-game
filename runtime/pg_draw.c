/* 2D drawing: shapes, textures, canvases, the 2D camera and sprites. */
#include "pg.h"
#include "pg_gfx.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "raymath.h"
#include "rlgl.h"

/* ---- state --------------------------------------------------------------- */
static void texture_free(void *item) {
  PgTexture *t = item;
  if (t->target) UnloadRenderTexture(t->rt);
  else UnloadTexture(t->tex);
}
PG_POOL(textures, "texture", PgTexture, texture_free);

static struct {
  bool camera, clip;
  int64_t canvas; /* active canvas or 0 */
  float x0, y0, x1, y1; /* visible area in drawing units, for culling */
} D;

static bool drawing(VM *vm) { return !vm->has_error && pg_need_window(vm); }
#define DRAW() do { if (!drawing(vm)) return val_nil(); } while (0)

Color pg_color(int64_t c) {
  return (Color){(unsigned char)(c >> 24), (unsigned char)(c >> 16), (unsigned char)(c >> 8), (unsigned char)c};
}
#define AC(i) pg_color(AI(i))

void pg_visible(float *x0, float *y0, float *x1, float *y1) {
  if (D.camera) { *x0 = D.x0; *y0 = D.y0; *x1 = D.x1; *y1 = D.y1; return; }
  *x0 = *y0 = 0;
  PgTexture *c = D.canvas ? pg_pool_try(&textures, D.canvas) : NULL;
  *x1 = c ? (float)c->tex.width : (float)pg_view.w;
  *y1 = c ? (float)c->tex.height : (float)pg_view.h;
}

static bool off_screen(float x, float y, float w, float h) {
  float x0, y0, x1, y1;
  pg_visible(&x0, &y0, &x1, &y1);
  return x + w < x0 || y + h < y0 || x > x1 || y > y1;
}

void pg_draw_frame_end(void) {
  if (D.clip) { EndScissorMode(); D.clip = false; }
  if (D.canvas) { EndTextureMode(); D.canvas = 0; pg_view_apply(); }
  D.camera = false;
  pg_set_camera_zoom(1);
}

void pg_draw_shutdown(void) {
  pg_pool_clear(&textures);
  memset(&D, 0, sizeof D);
}

/* ---- colours (0xRRGGBBAA) ------------------------------------------------- */
static int64_t clamp255(double v) { return v <= 0 ? 0 : v >= 255 ? 255 : (int64_t)(v + 0.5); }
static Value pack(double r, double g, double b, double al) {
  return val_int(clamp255(r) << 24 | clamp255(g) << 16 | clamp255(b) << 8 | clamp255(al));
}
PG_FN(rgb) { double r = AN(0), g = AN(1), b = AN(2); return pack(r, g, b, 255); }
PG_FN(rgba) { double r = AN(0), g = AN(1), b = AN(2), al = AN(3); return pack(r, g, b, al); }
PG_FN(hsv) { Color c = ColorFromHSV(AF(0), AF(1), AF(2)); return pack(c.r, c.g, c.b, 255); }
PG_FN(fade) { Color c = AC(0); double k = AN(1); return pack(c.r, c.g, c.b, c.a * k); }
PG_FN(mix) {
  Color p = AC(0), q = AC(1);
  double t = AN(2);
  t = t < 0 ? 0 : t > 1 ? 1 : t;
  return pack(p.r + (q.r - p.r) * t, p.g + (q.g - p.g) * t, p.b + (q.b - p.b) * t, p.a + (q.a - p.a) * t);
}
PG_FN(color_part) {
  Color c = AC(0);
  int64_t i = AI(1);
  return val_int(i == 0 ? c.r : i == 1 ? c.g : i == 2 ? c.b : c.a);
}

/* ---- shapes ---------------------------------------------------------------- */
static int segments(float r) {
  double px = fmax(1.0, r * pg_draw_scale()); /* stay within a quarter pixel */
  int n = (int)ceil(PI / acos(1 - fmin(0.9, 0.25 / px)));
  return n < 12 ? 12 : n > 160 ? 160 : n;
}

PG_FN(clear) {
  Color c = AC(0);
  DRAW();
  if (D.canvas || pg_view_is_pixel()) { rlDrawRenderBatchActive(); ClearBackground(c); return val_nil(); }
  rlDrawRenderBatchActive();
  rlEnableScissorTest(); /* leave the letterbox bars alone */
  rlScissor(pg_view.px, GetRenderHeight() - pg_view.py - pg_view.ph, pg_view.pw, pg_view.ph);
  ClearBackground(c);
  rlDisableScissorTest();
  return val_nil();
}

PG_FN(rect) { Rectangle r = {AF(0), AF(1), AF(2), AF(3)}; Color c = AC(4); DRAW(); DrawRectangleRec(r, c); return val_nil(); }

PG_FN(rect_lines) {
  Rectangle r = {AF(0), AF(1), AF(2), AF(3)};
  float t = AF(4);
  Color c = AC(5);
  DRAW();
  DrawRectangleLinesEx(r, t, c);
  return val_nil();
}

PG_FN(rect_round) {
  Rectangle r = {AF(0), AF(1), AF(2), AF(3)};
  float radius = AF(4), m = fminf(r.width, r.height);
  Color c = AC(5);
  DRAW();
  if (radius <= 0 || m <= 0) DrawRectangleRec(r, c);
  else DrawRectangleRounded(r, fminf(1, 2 * radius / m), segments(radius) / 4 + 1, c);
  return val_nil();
}

PG_FN(rect_round_lines) {
  Rectangle r = {AF(0), AF(1), AF(2), AF(3)};
  float radius = AF(4), t = AF(5), m = fminf(r.width, r.height);
  Color c = AC(6);
  DRAW();
  if (radius <= 0 || m <= 0) DrawRectangleLinesEx(r, t, c);
  else DrawRectangleRoundedLinesEx(r, fminf(1, 2 * radius / m), segments(radius) / 4 + 1, t, c);
  return val_nil();
}

PG_FN(rect_rotated) { /* centred on x, y */
  Rectangle r = {AF(0), AF(1), AF(2), AF(3)};
  float angle = AF(4);
  Color c = AC(5);
  DRAW();
  DrawRectanglePro(r, (Vector2){r.width / 2, r.height / 2}, angle, c);
  return val_nil();
}

PG_FN(rect_gradient) {
  Rectangle r = {AF(0), AF(1), AF(2), AF(3)};
  Color top = AC(4), bottom = AC(5);
  DRAW();
  DrawRectangleGradientEx(r, top, bottom, bottom, top);
  return val_nil();
}

PG_FN(circle) {
  Vector2 p = {AF(0), AF(1)};
  float r = AF(2);
  Color c = AC(3);
  DRAW();
  if (r > 0 && !off_screen(p.x - r, p.y - r, 2 * r, 2 * r)) DrawCircleSector(p, r, 0, 360, segments(r), c);
  return val_nil();
}

PG_FN(circle_lines) {
  Vector2 p = {AF(0), AF(1)};
  float r = AF(2), t = AF(3);
  Color c = AC(4);
  DRAW();
  if (r > 0 && t > 0) DrawRing(p, fmaxf(0, r - t), r, 0, 360, segments(r), c);
  return val_nil();
}

PG_FN(ellipse) { Vector2 p = {AF(0), AF(1)}; float rx = AF(2), ry = AF(3); Color c = AC(4); DRAW(); if (rx > 0 && ry > 0) DrawEllipseV(p, rx, ry, c); return val_nil(); }

PG_FN(arc) { /* clockwise from the right, in degrees */
  Vector2 p = {AF(0), AF(1)};
  float inner = AF(2), outer = AF(3), from = AF(4), to = AF(5);
  Color c = AC(6);
  DRAW();
  if (outer > 0) DrawRing(p, fmaxf(0, inner), outer, from, to, segments(outer), c);
  return val_nil();
}

PG_FN(line) {
  Vector2 p = {AF(0), AF(1)}, q = {AF(2), AF(3)};
  float t = AF(4);
  Color c = AC(5);
  DRAW();
  DrawLineEx(p, q, t, c);
  return val_nil();
}

static void tri(Vector2 p, Vector2 q, Vector2 r, Color c) {
  float turn = (q.x - p.x) * (r.y - p.y) - (q.y - p.y) * (r.x - p.x);
  if (turn > 0) DrawTriangle(p, r, q, c); /* raylib only shows one winding */
  else DrawTriangle(p, q, r, c);
}

PG_FN(triangle) {
  Vector2 p = {AF(0), AF(1)}, q = {AF(2), AF(3)}, r = {AF(4), AF(5)};
  Color c = AC(6);
  DRAW();
  tri(p, q, r, c);
  return val_nil();
}

/* [x1, y1, x2, y2, ...] as points; NULL after raising an error */
static Vector2 *points_arg(VM *vm, Value *a, int i, int min, int *n) {
  List *l = pg_list(vm, a, i);
  if (!l) return NULL;
  if (l->len % 2 != 0 || l->len / 2 < min) {
    pg_fail(vm, "value", "expected at least %d points as [x1, y1, x2, y2, ...]", min);
    return NULL;
  }
  *n = l->len / 2;
  Vector2 *p = por_alloc((size_t)*n * sizeof *p);
  for (int k = 0; k < *n; k++) p[k] = (Vector2){(float)pg_as_num(l->items[2 * k]), (float)pg_as_num(l->items[2 * k + 1])};
  return p;
}

PG_FN(polygon) { /* convex */
  int n = 0;
  Vector2 *p = points_arg(vm, a, 0, 3, &n);
  Color c = AC(1);
  if (drawing(vm)) for (int i = 1; i + 1 < n; i++) tri(p[0], p[i], p[i + 1], c);
  free(p);
  return val_nil();
}

PG_FN(polyline) {
  int n = 0;
  Vector2 *p = points_arg(vm, a, 0, 2, &n);
  float t = AF(1);
  Color c = AC(2);
  if (drawing(vm))
    for (int i = 0; i + 1 < n; i++) {
      DrawLineEx(p[i], p[i + 1], t, c);
      if (i && t * pg_draw_scale() > 2) DrawCircleSector(p[i], t / 2, 0, 360, 12, c); /* joints */
    }
  free(p);
  return val_nil();
}

/* ---- textures --------------------------------------------------------------- */
PgTexture *pg_texture(VM *vm, Value v) {
  Rec *r = pg_rec(vm, v, "Texture", 3);
  return r ? pg_pool_get(vm, &textures, r->fields[0].tag == VAL_INT ? r->fields[0].i : 0) : NULL;
}

static Value texture_add(VM *vm, Image img, const char *what) {
  if (!IsImageValid(img)) { pg_fail(vm, "asset", "cannot load the texture '%s': missing file or unsupported format", what); return val_nil(); }
  Texture2D tex = LoadTextureFromImage(img);
  UnloadImage(img);
  if (tex.id == 0) { pg_fail(vm, "asset", "the texture '%s' does not fit into graphics memory", what); return val_nil(); }
  int64_t id;
  PgTexture *t = pg_pool_add(&textures, &id);
  t->tex = tex;
  SetTextureFilter(tex, pg_view_is_pixel() ? TEXTURE_FILTER_POINT : TEXTURE_FILTER_BILINEAR);
  return val_int(id);
}

PG_FN(texture_load) { const char *p = AT(0); DRAW(); return texture_add(vm, LoadImage(p), p); }

PG_FN(texture_pixels) { /* width, colours row by row */
  int64_t w = AI(0);
  List *l = pg_list(vm, a, 1);
  DRAW();
  if (w < 1 || l->len < 1 || l->len % w != 0 || w > 8192 || l->len / w > 8192) { pg_fail(vm, "value", "%d pixels do not form rows of %lld", l->len, (long long)w); return val_nil(); }
  Image img = {MemAlloc((unsigned int)l->len * 4), (int)w, (int)(l->len / w), 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
  for (int i = 0; i < l->len; i++) ((Color *)img.data)[i] = pg_color(l->items[i].tag == VAL_INT ? l->items[i].i : 0);
  return texture_add(vm, img, "pixels");
}

PG_FN(texture_art) { /* rows of characters, a string of keys and their colours */
  List *rows = pg_list(vm, a, 0);
  const char *keys = AT(1);
  List *colors = pg_list(vm, a, 2);
  DRAW();
  int w = 0, h = rows->len;
  for (int y = 0; y < h; y++) {
    if (!is_obj(rows->items[y], OBJ_STR)) { pg_fail(vm, "type", "pixel art rows must be Text"); return val_nil(); }
    int len = ((Str *)rows->items[y].o)->len;
    if (len > w) w = len;
  }
  if (w < 1 || w > 4096 || h > 4096 || (int)strlen(keys) != colors->len) { pg_fail(vm, "value", "pixel art needs rows of text and one colour per key"); return val_nil(); }
  Image img = {MemAlloc((unsigned int)(w * h) * 4), w, h, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
  for (int y = 0; y < h; y++) {
    const Str *s = (const Str *)rows->items[y].o;
    for (int x = 0; x < s->len; x++) {
      const char *k = strchr(keys, s->bytes[x]);
      if (k && s->bytes[x] && colors->items[k - keys].tag == VAL_INT) ((Color *)img.data)[y * w + x] = pg_color(colors->items[k - keys].i);
    }
  }
  return texture_add(vm, img, "pixel art");
}

PG_FN(texture_width) { PgTexture *t = pg_pool_get(vm, &textures, AI(0)); return t ? val_num(t->tex.width) : val_nil(); }
PG_FN(texture_height) { PgTexture *t = pg_pool_get(vm, &textures, AI(0)); return t ? val_num(t->tex.height) : val_nil(); }

PG_FN(texture_unload) {
  Rec *r = pg_rec(vm, a[0], "Texture", 3);
  PG_CHECK();
  if (r->fields[0].tag == VAL_INT) {
    if (r->fields[0].i == D.canvas) { pg_fail(vm, "game", "this canvas is being drawn to"); return val_nil(); }
    rlDrawRenderBatchActive();
    pg_pool_remove(&textures, r->fields[0].i);
  }
  return val_nil();
}

PG_FN(texture_smooth) { PgTexture *t = pg_texture(vm, a[0]); bool on = AB(1); PG_CHECK(); SetTextureFilter(t->tex, on ? TEXTURE_FILTER_BILINEAR : TEXTURE_FILTER_POINT); return val_nil(); }
PG_FN(texture_repeat) { PgTexture *t = pg_texture(vm, a[0]); bool on = AB(1); PG_CHECK(); SetTextureWrap(t->tex, on ? TEXTURE_WRAP_REPEAT : TEXTURE_WRAP_CLAMP); return val_nil(); }

void pg_blit(const PgTexture *t, Rectangle src, Rectangle dst, Vector2 origin, float angle, Color tint) {
  if (t->target) { src.y = (float)t->tex.height - src.y - src.height; src.height = -src.height; } /* canvases are stored upside down */
  DrawTexturePro(t->tex, src, dst, origin, angle, tint);
}

PG_FN(texture) {
  PgTexture *t = pg_texture(vm, a[0]);
  float x = AF(1), y = AF(2);
  DRAW();
  float w = (float)t->tex.width, h = (float)t->tex.height;
  pg_blit(t, (Rectangle){0, 0, w, h}, (Rectangle){x, y, w, h}, (Vector2){0, 0}, 0, WHITE);
  return val_nil();
}

PG_FN(texture_rect) { /* stretched into a rectangle, tinted */
  PgTexture *t = pg_texture(vm, a[0]);
  Rectangle dst = {AF(1), AF(2), AF(3), AF(4)};
  Color c = AC(5);
  DRAW();
  pg_blit(t, (Rectangle){0, 0, (float)t->tex.width, (float)t->tex.height}, dst, (Vector2){0, 0}, 0, c);
  return val_nil();
}

PG_FN(texture_part) { /* source rectangle -> destination rectangle */
  PgTexture *t = pg_texture(vm, a[0]);
  Rectangle src = {AF(1), AF(2), AF(3), AF(4)}, dst = {AF(5), AF(6), AF(7), AF(8)};
  Color c = AC(9);
  DRAW();
  pg_blit(t, src, dst, (Vector2){0, 0}, 0, c);
  return val_nil();
}

PG_FN(texture_rotated) { /* centred on x, y */
  PgTexture *t = pg_texture(vm, a[0]);
  Rectangle dst = {AF(1), AF(2), AF(3), AF(4)};
  float angle = AF(5);
  Color c = AC(6);
  DRAW();
  pg_blit(t, (Rectangle){0, 0, (float)t->tex.width, (float)t->tex.height}, dst, (Vector2){dst.width / 2, dst.height / 2}, angle, c);
  return val_nil();
}

/* ---- canvases (render targets) ------------------------------------------------ */
PG_FN(canvas_make) {
  int64_t w = AI(0), h = AI(1);
  DRAW();
  if (w < 1 || h < 1 || w > 8192 || h > 8192) { pg_fail(vm, "value", "canvas size %lldx%lld is out of range", (long long)w, (long long)h); return val_nil(); }
  RenderTexture2D rt = LoadRenderTexture((int)w, (int)h);
  if (!IsRenderTextureValid(rt)) { pg_fail(vm, "asset", "cannot create a %lldx%lld canvas", (long long)w, (long long)h); return val_nil(); }
  int64_t id;
  PgTexture *t = pg_pool_add(&textures, &id);
  t->rt = rt;
  t->tex = rt.texture;
  t->target = true;
  SetTextureFilter(t->tex, pg_view_is_pixel() ? TEXTURE_FILTER_POINT : TEXTURE_FILTER_BILINEAR);
  return val_int(id);
}

PG_FN(canvas_begin) {
  PgTexture *t = pg_texture(vm, a[0]);
  DRAW();
  if (!t->target) { pg_fail(vm, "game", "this texture is not a canvas"); return val_nil(); }
  if (D.canvas || D.camera || D.clip) { pg_fail(vm, "game", "finish the current canvas, camera or clip first"); return val_nil(); }
  if (pg_view_is_pixel()) EndTextureMode();
  BeginTextureMode(t->rt);
  D.canvas = ((Rec *)a[0].o)->fields[0].i;
  pg_target_scale(1);
  return val_nil();
}

PG_FN(canvas_end) {
  DRAW();
  if (!D.canvas) { pg_fail(vm, "game", "no canvas is active"); return val_nil(); }
  EndTextureMode();
  D.canvas = 0;
  pg_view_apply();
  return val_nil();
}

/* ---- camera, clipping, blending ------------------------------------------------ */
PG_FN(camera_begin) { /* target x, y, zoom, rotation, screen offset x, y */
  float x = AF(0), y = AF(1), zoom = AF(2), rot = AF(3), ox = AF(4), oy = AF(5);
  DRAW();
  if (D.camera) { pg_fail(vm, "game", "a camera is already active"); return val_nil(); }
  if (!(zoom > 0)) { pg_fail(vm, "value", "the camera zoom must be greater than 0"); return val_nil(); }
  float vw, vh, unused;
  pg_visible(&unused, &unused, &vw, &vh);
  rlDrawRenderBatchActive();
  rlLoadIdentity();
  Matrix m = GetCameraMatrix2D((Camera2D){{ox, oy}, {x, y}, rot, zoom});
  rlMultMatrixf(MatrixToFloat(m));
  Matrix inv = MatrixInvert(m);
  Vector2 c[4] = {{0, 0}, {vw, 0}, {0, vh}, {vw, vh}};
  for (int i = 0; i < 4; i++) {
    Vector2 p = Vector2Transform(c[i], inv);
    if (i == 0) { D.x0 = D.x1 = p.x; D.y0 = D.y1 = p.y; }
    D.x0 = fminf(D.x0, p.x); D.x1 = fmaxf(D.x1, p.x);
    D.y0 = fminf(D.y0, p.y); D.y1 = fmaxf(D.y1, p.y);
  }
  D.camera = true;
  pg_set_camera_zoom(zoom);
  return val_nil();
}

PG_FN(camera_end) {
  DRAW();
  if (!D.camera) { pg_fail(vm, "game", "no camera is active"); return val_nil(); }
  rlDrawRenderBatchActive();
  rlLoadIdentity();
  D.camera = false;
  pg_set_camera_zoom(1);
  return val_nil();
}

PG_FN(clip) { /* in screen units, not affected by the camera */
  float x = AF(0), y = AF(1), w = AF(2), h = AF(3);
  DRAW();
  rlDrawRenderBatchActive();
  if (D.canvas || pg_view_is_pixel()) BeginScissorMode((int)x, (int)y, (int)w, (int)h);
  else {
    int sx = (int)lround(pg_view.px + x * pg_view.sx), sy = (int)lround(pg_view.py + y * pg_view.sy);
    int sw = (int)lround(w * pg_view.sx), sh = (int)lround(h * pg_view.sy);
    rlEnableScissorTest();
    rlScissor(sx, GetRenderHeight() - sy - sh, sw < 0 ? 0 : sw, sh < 0 ? 0 : sh);
  }
  D.clip = true;
  return val_nil();
}

PG_FN(clip_end) { DRAW(); EndScissorMode(); D.clip = false; return val_nil(); }

PG_FN(blend) {
  const char *m = AT(0);
  DRAW();
  rlDrawRenderBatchActive();
  if (strcmp(m, "alpha") == 0) rlSetBlendMode(RL_BLEND_ALPHA);
  else if (strcmp(m, "add") == 0) rlSetBlendMode(RL_BLEND_ADDITIVE);
  else if (strcmp(m, "multiply") == 0) { /* darkens, used by 2D lights */
    rlSetBlendFactors(0x0306, 0, 0x8006); /* DST_COLOR, ZERO, ADD */
    rlSetBlendMode(RL_BLEND_CUSTOM);
  } else pg_fail(vm, "value", "unknown blend mode '%s' (use alpha, add or multiply)", m);
  return val_nil();
}

/* ---- sprites --------------------------------------------------------------------- */
/* Field order of the Sprite record in modules/Sprite.pooria. */
enum { SP_TEXTURE, SP_X, SP_Y, SP_ROTATION, SP_SCALE_X, SP_SCALE_Y, SP_ORIGIN_X, SP_ORIGIN_Y,
       SP_SX, SP_SY, SP_SW, SP_SH, SP_FLIP_X, SP_FLIP_Y, SP_TINT, SP_LAYER, SP_VISIBLE, SP_FIELDS };

static void sprite_blit(VM *vm, Rec *s) {
  const Value *f = s->fields;
  if (f[SP_VISIBLE].tag == VAL_BOOL && !f[SP_VISIBLE].b) return;
  PgTexture *t = pg_texture(vm, f[SP_TEXTURE]);
  if (!t) return;
  float sw = (float)pg_as_num(f[SP_SW]), sh = (float)pg_as_num(f[SP_SH]);
  float kx = (float)pg_as_num(f[SP_SCALE_X]), ky = (float)pg_as_num(f[SP_SCALE_Y]);
  float w = sw * fabsf(kx), h = sh * fabsf(ky), x = (float)pg_as_num(f[SP_X]), y = (float)pg_as_num(f[SP_Y]);
  float reach = hypotf(w, h);
  if (off_screen(x - reach, y - reach, 2 * reach, 2 * reach)) return;
  Rectangle src = {(float)pg_as_num(f[SP_SX]), (float)pg_as_num(f[SP_SY]), sw, sh};
  bool fx = (f[SP_FLIP_X].tag == VAL_BOOL && f[SP_FLIP_X].b) != (kx < 0);
  bool fy = (f[SP_FLIP_Y].tag == VAL_BOOL && f[SP_FLIP_Y].b) != (ky < 0);
  if (fx) src.width = -sw;
  if (fy) src.height = -sh;
  pg_blit(t, src, (Rectangle){x, y, w, h}, (Vector2){w * (float)pg_as_num(f[SP_ORIGIN_X]), h * (float)pg_as_num(f[SP_ORIGIN_Y])},
          (float)pg_as_num(f[SP_ROTATION]), pg_color(f[SP_TINT].tag == VAL_INT ? f[SP_TINT].i : 0xffffffff));
}

PG_FN(sprite_draw) { Rec *s = pg_rec(vm, a[0], "Sprite", SP_FIELDS); DRAW(); sprite_blit(vm, s); return val_nil(); }

typedef struct { Rec *s; int64_t layer; double y; int i; } Sorted;
static int by_layer(const void *p, const void *q) {
  const Sorted *u = p, *v = q;
  if (u->layer != v->layer) return u->layer < v->layer ? -1 : 1;
  if (u->y != v->y) return u->y < v->y ? -1 : 1;
  return u->i - v->i;
}

PG_FN(sprites_draw) { /* sorted by layer and, when asked, by the bottom edge */
  List *l = pg_list(vm, a, 0);
  bool y_sort = AB(1);
  DRAW();
  Sorted *v = por_alloc((size_t)(l->len ? l->len : 1) * sizeof *v);
  int n = 0;
  for (int i = 0; i < l->len; i++) {
    Rec *s = pg_rec(vm, l->items[i], "Sprite", SP_FIELDS);
    if (!s) break;
    const Value *f = s->fields;
    double foot = pg_as_num(f[SP_Y]) + pg_as_num(f[SP_SH]) * fabs(pg_as_num(f[SP_SCALE_Y])) * (1 - pg_as_num(f[SP_ORIGIN_Y]));
    v[n++] = (Sorted){s, f[SP_LAYER].tag == VAL_INT ? f[SP_LAYER].i : 0, y_sort ? foot : 0, i};
  }
  qsort(v, (size_t)n, sizeof *v, by_layer);
  for (int i = 0; i < n && !vm->has_error; i++) sprite_blit(vm, v[i].s);
  free(v);
  return val_nil();
}

const NativeEntry pg_draw_natives[] = {
    {"rgb", rgb, 3}, {"rgba", rgba, 4}, {"hsv", hsv, 3}, {"fade", fade, 2}, {"mix", mix, 3},
    {"color_part", color_part, 2}, {"clear", clear, 1}, {"rect", rect, 5}, {"rect_lines", rect_lines, 6},
    {"rect_round", rect_round, 6}, {"rect_round_lines", rect_round_lines, 7},
    {"rect_rotated", rect_rotated, 6}, {"rect_gradient", rect_gradient, 6}, {"circle", circle, 4},
    {"circle_lines", circle_lines, 5}, {"ellipse", ellipse, 5}, {"arc", arc, 7}, {"line", line, 6},
    {"triangle", triangle, 7}, {"polygon", polygon, 2}, {"polyline", polyline, 3},
    {"texture_load", texture_load, 1}, {"texture_pixels", texture_pixels, 2}, {"texture_art", texture_art, 3},
    {"texture_width", texture_width, 1}, {"texture_height", texture_height, 1},
    {"texture_unload", texture_unload, 1}, {"texture_smooth", texture_smooth, 2},
    {"texture_repeat", texture_repeat, 2}, {"texture", texture, 3}, {"texture_rect", texture_rect, 6},
    {"texture_part", texture_part, 10}, {"texture_rotated", texture_rotated, 7},
    {"canvas_make", canvas_make, 2}, {"canvas_begin", canvas_begin, 1}, {"canvas_end", canvas_end, 0},
    {"camera_begin", camera_begin, 6}, {"camera_end", camera_end, 0}, {"clip", clip, 4},
    {"clip_end", clip_end, 0}, {"blend", blend, 1}, {"sprite_draw", sprite_draw, 1},
    {"sprites_draw", sprites_draw, 2}, {0, 0, 0}};

/* Core services: argument checks, handles, the native registry, asset files,
 * logging, random numbers and garbage-collector statistics. */
#include "pg.h"

#include <errno.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#if defined(__ANDROID__)
#include <android/asset_manager.h>
#include <android/log.h>
#include <android_native_app_glue.h>
struct android_app *GetAndroidApp(void);
#endif

/* ---- errors and arguments ----------------------------------------------- */
void pg_fail(VM *vm, const char *kind, const char *fmt, ...) {
  if (vm->has_error) return;
  char msg[1024];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(msg, sizeof msg, fmt, ap);
  va_end(ap);
  vm_raise_msg(vm, kind, "%s", msg);
}

double pg_num(VM *vm, Value *a, int i) {
  if (a[i].tag == VAL_NUM) return a[i].n;
  if (a[i].tag == VAL_INT) return (double)a[i].i;
  pg_fail(vm, "type", "argument %d must be a Num", i + 1);
  return 0.0;
}

int64_t pg_int(VM *vm, Value *a, int i) {
  if (a[i].tag == VAL_INT) return a[i].i;
  pg_fail(vm, "type", "argument %d must be an Int", i + 1);
  return 0;
}

bool pg_bool(VM *vm, Value *a, int i) {
  if (a[i].tag == VAL_BOOL) return a[i].b != 0;
  pg_fail(vm, "type", "argument %d must be a Bool", i + 1);
  return false;
}

const char *pg_text(VM *vm, Value *a, int i) {
  if (is_obj(a[i], OBJ_STR)) return ((Str *)a[i].o)->bytes;
  pg_fail(vm, "type", "argument %d must be a Text", i + 1);
  return "";
}

List *pg_list(VM *vm, Value *a, int i) {
  if (is_obj(a[i], OBJ_LIST)) return (List *)a[i].o;
  pg_fail(vm, "type", "argument %d must be a List", i + 1);
  return NULL;
}

Rec *pg_rec(VM *vm, Value v, const char *type, int nfields) {
  if (is_obj(v, OBJ_REC)) {
    Rec *r = (Rec *)v.o;
    const RecordDef *def = &vm->im->records[r->rec_idx];
    if (def->nfields == nfields && strcmp(def->name, type) == 0) return r;
  }
  pg_fail(vm, "type", "expected a %s record", type);
  return NULL;
}

/* ---- handles ------------------------------------------------------------ */
#define SLOT_BITS 24
#define SLOT_MASK ((1 << SLOT_BITS) - 1)
static PgPool *pools;

void *pg_pool_add(PgPool *p, int64_t *id) {
  if (!p->listed) { p->listed = true; p->next = pools; pools = p; }
  int s = 0;
  if (p->live == p->cap) {
    s = p->cap;
    int cap = p->cap ? p->cap * 2 : 16;
    p->slots = por_realloc(p->slots, (size_t)cap * sizeof *p->slots);
    memset(p->slots + p->cap, 0, (size_t)(cap - p->cap) * sizeof *p->slots);
    p->cap = cap;
  } else {
    while (p->slots[s].item) s++;
  }
  p->slots[s].item = por_calloc(1, p->item_size);
  p->slots[s].gen = (p->slots[s].gen + 1) & 0x7fffffff;
  p->live++;
  *id = pg_pool_id_at(p, s);
  return p->slots[s].item;
}

int64_t pg_pool_id_at(PgPool *p, int s) {
  return ((int64_t)p->slots[s].gen << SLOT_BITS) | (int64_t)(s + 1);
}

void *pg_pool_at(PgPool *p, int s) { return s >= 0 && s < p->cap ? p->slots[s].item : NULL; }

void *pg_pool_try(PgPool *p, int64_t id) {
  int64_t s = (id & SLOT_MASK) - 1;
  if (id <= 0 || s < 0 || s >= p->cap || !p->slots[s].item) return NULL;
  return (int64_t)p->slots[s].gen == id >> SLOT_BITS ? p->slots[s].item : NULL;
}

void *pg_pool_get(VM *vm, PgPool *p, int64_t id) {
  void *item = pg_pool_try(p, id);
  if (!item && !vm->has_error)
    pg_fail(vm, "handle", id > 0 ? "this %s was already unloaded" : "this %s was never created", p->what);
  return item;
}

void pg_pool_remove(PgPool *p, int64_t id) {
  void *item = pg_pool_try(p, id);
  if (!item) return;
  p->slots[(id & SLOT_MASK) - 1].item = NULL;
  p->live--;
  if (p->destroy) p->destroy(item);
  free(item);
}

void pg_pool_clear(PgPool *p) {
  for (int s = 0; s < p->cap; s++)
    if (p->slots[s].item) pg_pool_remove(p, pg_pool_id_at(p, s));
}

/* ---- registry ----------------------------------------------------------- */
/* The POORIA VM resolves `native` declarations with native_find(). The
 * unmodified upstream natives.c is compiled with that function renamed to
 * por_core_native_find (see CMakeLists.txt), which leaves the name free for
 * this definition: game natives first, then the standard library. */
const NativeEntry *por_core_native_find(const char *name);

static const NativeEntry *const tables[] = {
    pg_core_natives, pg_game_natives, pg_input_natives,
    pg_draw_natives, pg_text_natives, pg_audio_natives, pg_physics_natives, NULL};

const NativeEntry *native_find(const char *name) {
  for (int t = 0; tables[t]; t++)
    for (const NativeEntry *e = tables[t]; e->name; e++)
      if (strcmp(e->name, name) == 0) return e;
  return por_core_native_find(name);
}

/* ---- logging ------------------------------------------------------------ */
static PgLogLevel log_level = PG_INFO;
void pg_log_set_level(PgLogLevel level) { log_level = level; }

void pg_log(PgLogLevel level, const char *fmt, ...) {
  if (level < log_level) return;
  static const char *const names[] = {"debug", "info", "warning", "error"};
  char msg[2048];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(msg, sizeof msg, fmt, ap);
  va_end(ap);
#if defined(__ANDROID__)
  static const int prio[] = {ANDROID_LOG_DEBUG, ANDROID_LOG_INFO, ANDROID_LOG_WARN, ANDROID_LOG_ERROR};
  __android_log_write(prio[level], "pooria-game", msg);
#else
  fprintf(stderr, "[%s] %s\n", names[level], msg);
  fflush(stderr);
#endif
  (void)names;
}

/* ---- options ------------------------------------------------------------ */
PgOptions pg_options;

void pg_options_from_env(void) {
  const char *v;
  if ((v = getenv("POORIA_GAME_HIDDEN")) && *v && strcmp(v, "0") != 0) pg_options.hidden = true;
  if ((v = getenv("POORIA_GAME_FRAMES")) && atoi(v) > 0) pg_options.frames = atoi(v);
  if ((v = getenv("POORIA_GAME_FIXED_DT")) && atof(v) > 0) pg_options.fixed_dt = atof(v);
  if ((v = getenv("POORIA_GAME_SCREENSHOT")) && *v) pg_options.screenshot = v;
  if ((v = getenv("POORIA_GAME_INPUT")) && *v) pg_options.input = v;
}

/* ---- files -------------------------------------------------------------- */
/* Pack layout (little endian): "PGPK", u32 version, u32 count, u32 index size,
 * then per file u16 name length, name, u64 offset from the pack start,
 * u64 size, u32 crc32; then the file contents. */
typedef struct { char *name; uint64_t off, size; uint32_t crc; } PackEntry;
static struct {
#if defined(__ANDROID__)
  AAsset *asset;
#endif
  FILE *f;
  int64_t base;
  PackEntry *entries;
  int count;
  char *root;
} files;

static uint32_t crc32_of(const unsigned char *p, size_t n) {
  uint32_t c = 0xffffffffu;
  while (n--) {
    c ^= *p++;
    for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xedb88320u & (0u - (c & 1)));
  }
  return ~c;
}

static bool pack_read(int64_t off, void *dst, size_t n) {
#if defined(__ANDROID__)
  if (files.asset)
    return AAsset_seek64(files.asset, files.base + off, SEEK_SET) >= 0 &&
           AAsset_read(files.asset, dst, n) == (int)n;
#endif
#if defined(_WIN32)
  if (!files.f || _fseeki64(files.f, files.base + off, SEEK_SET) != 0) return false;
#else
  if (!files.f || fseeko(files.f, (off_t)(files.base + off), SEEK_SET) != 0) return false;
#endif
  return fread(dst, 1, n, files.f) == n;
}

static uint64_t le(const unsigned char *p, int n) {
  uint64_t v = 0;
  while (n--) v = (v << 8) | p[n];
  return v;
}

static void pack_close(void) {
#if defined(__ANDROID__)
  if (files.asset) AAsset_close(files.asset);
  files.asset = NULL;
#endif
  if (files.f) fclose(files.f);
  files.f = NULL;
  for (int i = 0; i < files.count; i++) free(files.entries[i].name);
  free(files.entries);
  files.entries = NULL;
  files.count = 0;
}

bool pg_files_mount_pack(const char *path, int64_t offset) {
  pack_close();
#if defined(__ANDROID__)
  files.asset = AAssetManager_open(GetAndroidApp()->activity->assetManager, path, AASSET_MODE_RANDOM);
  if (!files.asset) return false;
#else
  files.f = fopen(path, "rb");
  if (!files.f) return false;
#endif
  files.base = offset;
  unsigned char head[16];
  if (!pack_read(0, head, sizeof head) || memcmp(head, "PGPK", 4) != 0 || le(head + 4, 4) != 1) {
    pack_close();
    return false;
  }
  uint32_t count = (uint32_t)le(head + 8, 4), size = (uint32_t)le(head + 12, 4);
  if (count > 200000 || size > 64u << 20) { pack_close(); return false; }
  unsigned char *index = por_alloc(size ? size : 1);
  bool ok = pack_read(16, index, size);
  files.entries = por_calloc(count ? count : 1, sizeof *files.entries);
  size_t at = 0;
  for (uint32_t i = 0; ok && i < count; i++) {
    size_t len = at + 2 <= size ? (size_t)le(index + at, 2) : size;
    if (at + 2 + len + 20 > size) { ok = false; break; }
    PackEntry *e = &files.entries[files.count++];
    e->name = por_strndup((const char *)index + at + 2, len);
    e->off = le(index + at + 2 + len, 8);
    e->size = le(index + at + 10 + len, 8);
    e->crc = (uint32_t)le(index + at + 18 + len, 4);
    at += 22 + len;
  }
  free(index);
  if (!ok) pack_close();
  return ok;
}

void pg_files_set_root(const char *dir) {
  free(files.root);
  files.root = dir ? por_strdup(dir) : NULL;
}

void pg_files_close(void) {
  pack_close();
  pg_files_set_root(NULL);
}

/* "./a//b/../c" -> "a/c"; false when the path leaves the root. */
static bool clean_path(const char *in, char *out, size_t cap) {
  size_t n = 0;
  while (*in) {
    size_t len = strcspn(in, "/\\");
    if (len == 2 && in[0] == '.' && in[1] == '.') {
      if (n == 0) return false;
      while (n > 0 && out[n - 1] != '/') n--;
      if (n > 0) n--;
    } else if (len > 0 && !(len == 1 && in[0] == '.')) {
      if (n + len + 2 > cap) return false;
      if (n) out[n++] = '/';
      memcpy(out + n, in, len);
      n += len;
    }
    in += len;
    if (*in) in++;
  }
  out[n] = '\0';
  return n > 0;
}

static const PackEntry *pack_find(const char *path) {
  char clean[1024], with_dir[1100];
  if (!files.count || !clean_path(path, clean, sizeof clean)) return NULL;
  snprintf(with_dir, sizeof with_dir, "assets/%s", clean);
  for (int i = 0; i < files.count; i++)
    if (strcmp(files.entries[i].name, clean) == 0 || strcmp(files.entries[i].name, with_dir) == 0)
      return &files.entries[i];
  return NULL;
}

/* Opens <root>/assets/<path>, then <root>/<path>, then <path> itself. */
static FILE *dev_open(const char *path) {
  char full[4096];
  bool absolute = path[0] == '/' || path[0] == '\\' || (path[0] && path[1] == ':');
  if (files.root && !absolute) {
    static const char *const dirs[] = {"assets/", ""};
    for (int i = 0; i < 2; i++) {
      snprintf(full, sizeof full, "%s/%s%s", files.root, dirs[i], path);
      FILE *f = fopen(full, "rb");
      if (f) return f;
    }
  }
  return fopen(path, "rb");
}

unsigned char *pg_file_load(const char *path, int *size) {
  *size = 0;
  const PackEntry *e = pack_find(path);
  if (e) {
    if (e->size > INT32_MAX) return NULL;
    unsigned char *d = por_alloc((size_t)e->size + 1);
    if (!pack_read((int64_t)e->off, d, (size_t)e->size) || crc32_of(d, (size_t)e->size) != e->crc) {
      pg_log(PG_ERROR, "the game data is damaged: %s", e->name);
      free(d);
      return NULL;
    }
    d[e->size] = 0;
    *size = (int)e->size;
    return d;
  }
  FILE *f = dev_open(path);
  if (!f) return NULL;
  unsigned char *d = NULL;
  size_t n = 0, cap = 0;
  for (;;) {
    if (n + 65536 > cap) { cap = cap ? cap * 2 : 131072; d = por_realloc(d, cap + 1); }
    size_t got = fread(d + n, 1, 65536, f);
    n += got;
    if (got == 0 || n > INT32_MAX - 131072) break;
  }
  bool ok = !ferror(f) && n <= INT32_MAX - 131072;
  fclose(f);
  if (!ok) { free(d); return NULL; }
  d[n] = 0;
  *size = (int)n;
  return d;
}

bool pg_file_exists(const char *path) {
  if (pack_find(path)) return true;
  FILE *f = dev_open(path);
  if (!f) return false;
  int c = fgetc(f); /* opening a directory succeeds on POSIX, reading does not */
  bool ok = c != EOF || !ferror(f);
  fclose(f);
  return ok;
}

PG_FN(asset_exists) { return val_bool(pg_file_exists(AT(0))); }

PG_FN(asset_text) {
  int n = 0;
  unsigned char *d = pg_file_load(AT(0), &n);
  PG_CHECK();
  if (!d) { pg_fail(vm, "asset", "cannot read '%s'", AT(0)); return val_nil(); }
  Value v = val_obj(str_new(vm, (const char *)d, n));
  free(d);
  return v;
}

/* ---- random numbers (xoshiro256**) --------------------------------------- */
static uint64_t rng[4];

static uint64_t splitmix(uint64_t *x) {
  uint64_t z = (*x += 0x9e3779b97f4a7c15u);
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9u;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebu;
  return z ^ (z >> 31);
}

static void rng_seed(uint64_t s) { for (int i = 0; i < 4; i++) rng[i] = splitmix(&s); }

static uint64_t rng_next(void) {
  if (!(rng[0] | rng[1] | rng[2] | rng[3])) rng_seed((uint64_t)time(NULL) * 1000003u ^ (uintptr_t)&rng);
  uint64_t r = rng[1] * 5;
  r = ((r << 7) | (r >> 57)) * 9;
  uint64_t t = rng[1] << 17;
  rng[2] ^= rng[0]; rng[3] ^= rng[1]; rng[1] ^= rng[2]; rng[0] ^= rng[3];
  rng[2] ^= t;
  rng[3] = (rng[3] << 45) | (rng[3] >> 19);
  return r;
}

double pg_random(void) { return (double)(rng_next() >> 11) * 0x1.0p-53; }

PG_FN(random_seed) { rng_seed((uint64_t)AI(0)); return val_nil(); }
PG_FN(random_num) { double lo = AN(0), hi = AN(1); return val_num(lo + (hi - lo) * pg_random()); }

PG_FN(random_int) {
  int64_t lo = AI(0), hi = AI(1);
  PG_CHECK();
  if (hi < lo) { pg_fail(vm, "value", "Random.between: %lld is less than %lld", (long long)hi, (long long)lo); return val_nil(); }
  uint64_t span = (uint64_t)hi - (uint64_t)lo + 1;
  if (span == 0) return val_int((int64_t)rng_next());
  uint64_t limit = UINT64_MAX - UINT64_MAX % span, r;
  do r = rng_next(); while (r >= limit);
  return val_int((int64_t)((uint64_t)lo + r % span));
}

/* ---- log, memory --------------------------------------------------------- */
PG_FN(log_write) {
  int64_t level = AI(0);
  const char *msg = AT(1);
  PG_CHECK();
  pg_log(level < PG_DEBUG ? PG_DEBUG : level > PG_ERROR ? PG_ERROR : (PgLogLevel)level, "%s", msg);
  return val_nil();
}

PG_FN(log_level_set) {
  int64_t level = AI(0);
  PG_CHECK();
  pg_log_set_level(level < PG_DEBUG ? PG_DEBUG : level > PG_SILENT ? PG_SILENT : (PgLogLevel)level);
  return val_nil();
}

PG_FN(memory_bytes) { return val_int((int64_t)vm->bytes_alloc); }
PG_FN(memory_collect) { gc_collect(vm); return val_int((int64_t)vm->bytes_alloc); }

PG_FN(resource_count) {
  const char *what = AT(0);
  PG_CHECK();
  int64_t n = 0;
  for (PgPool *p = pools; p; p = p->next)
    if (!*what || strcmp(p->what, what) == 0) n += p->live;
  return val_int(n);
}

PG_FN(platform_name) {
#if defined(__ANDROID__)
  return pg_text_value(vm, "android");
#elif defined(__EMSCRIPTEN__)
  return pg_text_value(vm, "web");
#elif defined(_WIN32)
  return pg_text_value(vm, "windows");
#elif defined(__APPLE__)
  return pg_text_value(vm, "macos");
#else
  return pg_text_value(vm, "linux");
#endif
}

PG_FN(framework_version) { return pg_text_value(vm, PG_VERSION); }

const NativeEntry pg_core_natives[] = {
    {"asset_exists", asset_exists, 1},   {"asset_text", asset_text, 1},
    {"random_seed", random_seed, 1},     {"random_num", random_num, 2},
    {"random_int", random_int, 2},       {"log_write", log_write, 2},
    {"log_level_set", log_level_set, 1}, {"memory_bytes", memory_bytes, 0},
    {"memory_collect", memory_collect, 0}, {"resource_count", resource_count, 1},
    {"platform_name", platform_name, 0}, {"framework_version", framework_version, 0},
    {0, 0, 0}};

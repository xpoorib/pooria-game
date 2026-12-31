#ifndef PG_H
#define PG_H
/* POORIA Game runtime - internal interface shared by the native modules.
 *
 * Natives have the signature of the unmodified POORIA VM:
 *     Value fn(VM *vm, Value *args, int argc)
 * Calls made through a Func value are not type-checked by the compiler, so
 * every argument is validated here before it is used. */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* The VM and raylib both have a type named Image; the VM one becomes PorImage. */
#define Image PorImage
#include "vm.h"
#undef Image

#ifndef PG_VERSION
#define PG_VERSION "0.0.0"
#endif

/* ---- defining natives --------------------------------------------------- */
#define PG_FN(name) static Value name(VM *vm, Value *a, int argc)
#define AN(i) pg_num(vm, a, i)          /* Num (or Int) as double */
#define AF(i) ((float)pg_num(vm, a, i)) /* Num (or Int) as float  */
#define AI(i) pg_int(vm, a, i)          /* Int */
#define AB(i) pg_bool(vm, a, i)         /* Bool */
#define AT(i) pg_text(vm, a, i)         /* Text, never NULL */
#define PG_CHECK() do { if (vm->has_error) return val_nil(); } while (0)

double pg_num(VM *vm, Value *a, int i);
int64_t pg_int(VM *vm, Value *a, int i);
bool pg_bool(VM *vm, Value *a, int i);
const char *pg_text(VM *vm, Value *a, int i);
List *pg_list(VM *vm, Value *a, int i);                       /* NULL on error */
Rec *pg_rec(VM *vm, Value v, const char *type, int nfields);  /* NULL on error */

/* Raise a catchable POORIA Error. The first error of a native call wins. */
void pg_fail(VM *vm, const char *kind, const char *fmt, ...)
#if defined(__GNUC__)
    __attribute__((format(printf, 3, 4)))
#endif
    ;

/* Keep a fresh object alive while a native allocates more objects. */
static inline void pg_root(VM *vm, void *obj) { vm->tmp_roots[vm->n_tmp_roots++] = val_obj(obj); }
static inline void pg_unroot(VM *vm, int n) { vm->n_tmp_roots -= n; }
static inline Value pg_text_value(VM *vm, const char *s) { return val_obj(str_new(vm, s, (int)strlen(s))); }
static inline bool pg_is_num(Value v) { return v.tag == VAL_NUM || v.tag == VAL_INT; }
static inline double pg_as_num(Value v) { return v.tag == VAL_NUM ? v.n : v.tag == VAL_INT ? (double)v.i : 0.0; }

/* ---- handles ------------------------------------------------------------ */
/* Native resources are Int handles inside POORIA records. A handle holds a
 * slot and a generation, so using an unloaded resource raises an error
 * instead of touching freed memory. */
typedef struct PgPool {
  const char *what;            /* used in messages: "texture" */
  size_t item_size;
  void (*destroy)(void *item); /* releases native resources, not the item */
  struct { void *item; uint32_t gen; } *slots;
  int cap, live;
  bool listed;
  struct PgPool *next;
} PgPool;

#define PG_POOL(var, name, type, destroy_fn) \
  static PgPool var = {.what = name, .item_size = sizeof(type), .destroy = destroy_fn}

void *pg_pool_add(PgPool *p, int64_t *id); /* zeroed item */
void *pg_pool_get(VM *vm, PgPool *p, int64_t id); /* NULL + error when stale */
void *pg_pool_try(PgPool *p, int64_t id);         /* NULL when stale */
void pg_pool_remove(PgPool *p, int64_t id);
void *pg_pool_at(PgPool *p, int slot);            /* iteration: NULL for empty slots */
int64_t pg_pool_id_at(PgPool *p, int slot);
void pg_pool_clear(PgPool *p);

/* ---- registry ----------------------------------------------------------- */
extern const NativeEntry pg_core_natives[], pg_game_natives[], pg_input_natives[],
    pg_draw_natives[], pg_text_natives[], pg_audio_natives[], pg_physics_natives[];

/* ---- files -------------------------------------------------------------- */
/* Assets come from the game pack of an exported game, or from the project
 * directory while developing. */
bool pg_files_mount_pack(const char *path, int64_t offset);
void pg_files_set_root(const char *project_dir);
unsigned char *pg_file_load(const char *path, int *size); /* malloc'd or NULL */
bool pg_file_exists(const char *path);
void pg_files_close(void);

/* ---- logging ------------------------------------------------------------ */
typedef enum { PG_DEBUG, PG_INFO, PG_WARN, PG_ERROR, PG_SILENT } PgLogLevel;
void pg_log(PgLogLevel level, const char *fmt, ...)
#if defined(__GNUC__)
    __attribute__((format(printf, 2, 3)))
#endif
    ;
void pg_log_set_level(PgLogLevel level);

/* ---- run options (command line or environment) -------------------------- */
typedef struct {
  bool hidden;            /* create the window invisible */
  int frames;             /* stop after this many frames; 0 = run normally */
  double fixed_dt;        /* constant frame delta; 0 = measured */
  const char *screenshot; /* saved from the last frame of a limited run */
  const char *input;      /* scripted input, see docs/testing.md */
} PgOptions;
extern PgOptions pg_options;
void pg_options_from_env(void);

/* ---- window and view (pg_game.c) ---------------------------------------- */
typedef struct {
  double w, h;           /* logical size the game draws in */
  int px, py, pw, ph;    /* where it lands in the framebuffer, top-left origin */
  double sx, sy;         /* framebuffer pixels per logical unit */
} PgView;
extern PgView pg_view;
bool pg_window_open(void);
bool pg_need_window(VM *vm); /* raises when no window is open */
void pg_view_apply(void);    /* restore the logical 2D projection */
bool pg_view_is_pixel(void);
int64_t pg_frame_index(void);
double pg_draw_scale(void);  /* framebuffer pixels per drawing unit right now */
void pg_set_camera_zoom(double zoom);
void pg_target_scale(double s); /* 0 = default framebuffer */

/* ---- per-frame hooks and shutdown ---------------------------------------- */
void pg_input_init(void);
void pg_input_update(double dt);
void pg_audio_update(double dt);
void pg_draw_frame_end(void);
void pg_draw_shutdown(void);
void pg_text_shutdown(void);
void pg_audio_shutdown(void);
void pg_physics_shutdown(void);
void pg_game_shutdown(void);

double pg_random(void); /* uniform in [0, 1) */
const char *pg_platform_name(void); /* "windows", "linux", "macos", "android" or "web" */

#endif

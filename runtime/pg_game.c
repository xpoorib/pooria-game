/* Window, logical screen scaling, the frame loop and timing. */
#include "pg.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "raylib.h"
#include "rlgl.h"

#if defined(__EMSCRIPTEN__)
#include <emscripten.h>
/* Hand control back to the browser until it is ready for the next frame. */
EM_ASYNC_JS(void, web_next_frame, (void), {
  await new Promise((done) => {
    if (document.hidden) setTimeout(done, 100); else requestAnimationFrame(done);
  });
});
#endif

typedef enum { SCALE_FIT, SCALE_PIXEL, SCALE_STRETCH, SCALE_EXPAND, SCALE_NONE } ScaleMode;
static const char *const scale_names[] = {"fit", "pixel", "stretch", "expand", "none"};
enum { OPEN_RESIZABLE = 1, OPEN_FULLSCREEN = 2, OPEN_VSYNC = 4, OPEN_ANTIALIAS = 8, OPEN_HIGHDPI = 16 };

PgView pg_view;
static struct {
  bool open, quit, in_frame, vsync, canvas_ready;
  ScaleMode scale;
  double base_w, base_h;
  RenderTexture2D canvas; /* "pixel" scaling draws here first */
  double frame_start, last, dt, time_scale, time, max_dt, fps;
  double camera_zoom, target_scale;
  int64_t frame;
  int limit;
} G;

bool pg_window_open(void) { return G.open; }
bool pg_view_is_pixel(void) { return G.scale == SCALE_PIXEL; }
int64_t pg_frame_index(void) { return G.frame; }
void pg_set_camera_zoom(double zoom) { G.camera_zoom = zoom; }
void pg_target_scale(double s) { G.target_scale = s; }

double pg_draw_scale(void) {
  double s = G.target_scale > 0 ? G.target_scale : G.scale == SCALE_PIXEL ? 1.0 : fmin(pg_view.sx, pg_view.sy);
  return s * G.camera_zoom;
}

bool pg_need_window(VM *vm) {
  if (!G.open) pg_fail(vm, "game", "no window is open: call Game.open(title, width, height) first");
  return G.open;
}

/* ---- logical view ------------------------------------------------------- */
static void view_update(void) {
  int fw = GetRenderWidth(), fh = GetRenderHeight();
  if (fw < 1) fw = 1;
  if (fh < 1) fh = 1;
  PgView *v = &pg_view;
  v->w = G.base_w;
  v->h = G.base_h;
  double s = fmin(fw / G.base_w, fh / G.base_h);
  switch (G.scale) {
    case SCALE_STRETCH: v->sx = fw / v->w; v->sy = fh / v->h; break;
    case SCALE_EXPAND: v->sx = v->sy = s; v->w = fw / s; v->h = fh / s; break;
    case SCALE_NONE: v->sx = v->sy = 1; v->w = fw; v->h = fh; break;
    case SCALE_PIXEL: v->sx = v->sy = s >= 1 ? floor(s) : s; break;
    default: v->sx = v->sy = s;
  }
  v->pw = (int)lround(v->w * v->sx);
  v->ph = (int)lround(v->h * v->sy);
  v->px = (fw - v->pw) / 2;
  v->py = (fh - v->ph) / 2;
}

void pg_view_apply(void) {
  G.target_scale = 0;
  if (!G.in_frame) return;
  if (G.scale == SCALE_PIXEL) { BeginTextureMode(G.canvas); return; }
  rlDrawRenderBatchActive();
  rlViewport(pg_view.px, GetRenderHeight() - pg_view.py - pg_view.ph, pg_view.pw, pg_view.ph);
  rlMatrixMode(RL_PROJECTION);
  rlLoadIdentity();
  rlOrtho(0, pg_view.w, pg_view.h, 0, 0, 1);
  rlMatrixMode(RL_MODELVIEW);
  rlLoadIdentity();
}

static bool set_scaling(VM *vm, const char *name) {
  for (int i = 0; i < 5; i++)
    if (strcmp(name, scale_names[i]) == 0) { G.scale = (ScaleMode)i; return true; }
  pg_fail(vm, "value", "unknown scaling '%s' (use fit, pixel, stretch, expand or none)", name);
  return false;
}

/* ---- opening and closing ------------------------------------------------- */
static void raylib_log(int level, const char *fmt, va_list ap) {
  char msg[1024];
  vsnprintf(msg, sizeof msg, fmt, ap);
  pg_log(level >= LOG_ERROR ? PG_ERROR : level == LOG_WARNING ? PG_WARN : PG_DEBUG, "%s", msg);
}

static unsigned char *raylib_load(const char *path, int *size) { return pg_file_load(path, size); }

static char *raylib_load_text(const char *path) {
  int n;
  return (char *)pg_file_load(path, &n);
}

PG_FN(game_open) {
  const char *title = AT(0);
  double w = AN(1), h = AN(2);
  int64_t flags = AI(3);
  const char *scaling = AT(4);
  PG_CHECK();
  if (G.open) { pg_fail(vm, "game", "the window is already open"); return val_nil(); }
  if (!(w >= 16 && h >= 16 && w <= 16384 && h <= 16384)) {
    pg_fail(vm, "value", "window size %gx%g is out of range", w, h);
    return val_nil();
  }
  if (!set_scaling(vm, scaling)) return val_nil();
  SetTraceLogCallback(raylib_log);
  SetLoadFileDataCallback(raylib_load);
  SetLoadFileTextCallback(raylib_load_text);
  unsigned int cf = 0;
  if (flags & OPEN_RESIZABLE) cf |= FLAG_WINDOW_RESIZABLE;
  if (flags & OPEN_VSYNC) cf |= FLAG_VSYNC_HINT;
  if (flags & OPEN_ANTIALIAS) cf |= FLAG_MSAA_4X_HINT;
  if (flags & OPEN_HIGHDPI) cf |= FLAG_WINDOW_HIGHDPI;
  if (pg_options.hidden) cf |= FLAG_WINDOW_HIDDEN;
  SetConfigFlags(cf);
#if defined(__ANDROID__)
  InitWindow(0, 0, title); /* the whole display; the logical view does the scaling */
#else
  InitWindow((int)w, (int)h, title);
#endif
  if (!IsWindowReady()) {
    pg_fail(vm, "game", "cannot open a window: no display or no OpenGL driver (try 'pooria-game doctor')");
    return val_nil();
  }
  G.open = true;
  G.quit = G.in_frame = false;
  G.vsync = (flags & OPEN_VSYNC) != 0;
  G.base_w = w;
  G.base_h = h;
  G.frame = 0;
  G.time = 0;
  G.dt = 0;
  G.fps = 60;
  G.camera_zoom = 1;
  if (G.time_scale == 0) G.time_scale = 1;
  if (G.max_dt == 0) G.max_dt = 0.1;
  SetExitKey(0); /* games decide what Escape does */
  if ((flags & OPEN_FULLSCREEN) && !pg_options.hidden) ToggleBorderlessWindowed();
  view_update();
  pg_input_init();
  G.last = G.frame_start = GetTime();
  return val_nil();
}

void pg_game_shutdown(void) {
  pg_physics_shutdown();
  if (!G.open) return;
  if (G.in_frame) { G.in_frame = false; EndDrawing(); }
  pg_audio_shutdown();
  pg_text_shutdown();
  pg_draw_shutdown();
  if (G.canvas_ready) UnloadRenderTexture(G.canvas);
  G.canvas_ready = false;
  CloseWindow();
  G.open = false;
}

PG_FN(game_close) { pg_game_shutdown(); return val_nil(); }

/* ---- the frame ----------------------------------------------------------- */
PG_FN(frame_poll) {
  if (!pg_need_window(vm)) return val_nil();
  if (G.in_frame) { pg_fail(vm, "game", "the previous frame was not finished: call Game.end_frame()"); return val_nil(); }
#if !defined(__EMSCRIPTEN__) /* raylib sleeps in WindowShouldClose() on the web */
  if (WindowShouldClose()) G.quit = true;
#endif
  if (pg_options.frames > 0 && G.frame >= pg_options.frames) G.quit = true;
  if (G.quit) return val_bool(false);
  PollInputEvents();
  view_update();
  double now = GetTime(), real = now - G.last;
  G.last = G.frame_start = now;
  if (G.frame == 0) real = 1.0 / 60.0;
  if (real > 0) G.fps += (1.0 / fmax(real, 1e-4) - G.fps) * 0.1;
  if (pg_options.fixed_dt > 0) real = pg_options.fixed_dt;
  if (real > G.max_dt) real = G.max_dt; /* no huge steps after a pause */
  G.dt = real * G.time_scale;
  G.time += G.dt;
  pg_input_update(real);
  pg_audio_update(real);
  return val_bool(true);
}

PG_FN(frame_begin) {
  if (!pg_need_window(vm)) return val_nil();
  if (G.in_frame) { pg_fail(vm, "game", "Game.begin_frame() was called twice"); return val_nil(); }
  BeginDrawing();
  G.in_frame = true;
  G.camera_zoom = 1;
  rlSetBlendMode(RL_BLEND_ALPHA);
  if (G.scale == SCALE_PIXEL) {
    int w = (int)pg_view.w, h = (int)pg_view.h;
    if (!G.canvas_ready || G.canvas.texture.width != w || G.canvas.texture.height != h) {
      if (G.canvas_ready) UnloadRenderTexture(G.canvas);
      G.canvas = LoadRenderTexture(w, h);
      SetTextureFilter(G.canvas.texture, TEXTURE_FILTER_POINT);
      G.canvas_ready = true;
    }
  }
  ClearBackground(BLACK); /* letterbox bars */
  pg_view_apply();
  return val_nil();
}

static void save_screenshot(const char *path) {
  rlDrawRenderBatchActive();
  Image img = LoadImageFromScreen();
  if (!ExportImage(img, path)) pg_log(PG_ERROR, "cannot write the screenshot '%s'", path);
  UnloadImage(img);
}

PG_FN(frame_end) {
  if (!pg_need_window(vm)) return val_nil();
  if (!G.in_frame) { pg_fail(vm, "game", "Game.end_frame() without Game.begin_frame()"); return val_nil(); }
  pg_draw_frame_end();
  if (G.scale == SCALE_PIXEL) {
    EndTextureMode();
    Rectangle src = {0, 0, (float)G.canvas.texture.width, -(float)G.canvas.texture.height};
    Rectangle dst = {(float)pg_view.px, (float)pg_view.py, (float)pg_view.pw, (float)pg_view.ph};
    rlSetBlendMode(RL_BLEND_CUSTOM); /* copy, ignoring the canvas alpha */
    rlSetBlendFactors(1, 0, 0x8006); /* GL_ONE, GL_ZERO, GL_FUNC_ADD */
    DrawTexturePro(G.canvas.texture, src, dst, (Vector2){0, 0}, 0, WHITE);
    rlSetBlendMode(RL_BLEND_ALPHA);
  }
  EndDrawing();
  G.in_frame = false;
  G.frame++;
  if (pg_options.screenshot && pg_options.frames > 0 && G.frame == pg_options.frames)
    save_screenshot(pg_options.screenshot);
  SwapScreenBuffer();
#if defined(__EMSCRIPTEN__)
  web_next_frame();
#else
  if (!(pg_options.frames > 0 && pg_options.fixed_dt > 0)) {
    int hz = G.limit > 0 ? G.limit : G.vsync ? GetMonitorRefreshRate(GetCurrentMonitor()) : 0;
    if (hz <= 0 && G.vsync) hz = 60;
    if (hz > 0) { /* the driver may ignore vsync; never spin at full speed */
      double target = 1.0 / hz, spent = GetTime() - G.frame_start;
      if (spent < target * (G.vsync && G.limit <= 0 ? 0.9 : 1.0)) WaitTime(target - spent);
    }
  }
#endif
  return val_nil();
}

PG_FN(quit) { G.quit = true; return val_nil(); }
PG_FN(is_open) { return val_bool(G.open); }
PG_FN(delta) { return val_num(G.dt); }
PG_FN(time_now) { return val_num(G.time); }
PG_FN(fps_now) { return val_num(G.fps); }
PG_FN(frame_count) { return val_int(G.frame); }
PG_FN(frame_work) { return val_num(G.open ? (GetTime() - G.frame_start) * 1000.0 : 0.0); }

PG_FN(time_scale) {
  double s = AN(0);
  PG_CHECK();
  if (!(s >= 0 && s <= 100)) { pg_fail(vm, "value", "time scale %g is out of range", s); return val_nil(); }
  G.time_scale = s;
  return val_nil();
}

PG_FN(max_delta) {
  double s = AN(0);
  PG_CHECK();
  if (!(s > 0)) { pg_fail(vm, "value", "the maximum delta must be positive"); return val_nil(); }
  G.max_dt = s;
  return val_nil();
}

PG_FN(fps_limit) { int64_t n = AI(0); PG_CHECK(); G.limit = n < 0 ? 0 : n > 1000 ? 1000 : (int)n; return val_nil(); }

/* ---- window -------------------------------------------------------------- */
#define NEED() do { PG_CHECK(); if (!pg_need_window(vm)) return val_nil(); } while (0)
PG_FN(window_width) { return val_num(pg_view.w); }
PG_FN(window_height) { return val_num(pg_view.h); }
PG_FN(window_scale) { return val_num(pg_view.sx); }
PG_FN(window_pixel_width) { NEED(); return val_int(GetRenderWidth()); }
PG_FN(window_pixel_height) { NEED(); return val_int(GetRenderHeight()); }
PG_FN(window_title) { const char *t = AT(0); NEED(); SetWindowTitle(t); return val_nil(); }
PG_FN(window_focused) { NEED(); return val_bool(IsWindowFocused()); }
PG_FN(window_resized) { NEED(); return val_bool(IsWindowResized()); }
PG_FN(window_refresh_rate) { NEED(); return val_int(GetMonitorRefreshRate(GetCurrentMonitor())); }

PG_FN(window_resize) {
  int64_t w = AI(0), h = AI(1);
  NEED();
  if (w < 16 || h < 16 || w > 16384 || h > 16384) { pg_fail(vm, "value", "window size %lldx%lld is out of range", (long long)w, (long long)h); return val_nil(); }
  SetWindowSize((int)w, (int)h);
  return val_nil();
}

PG_FN(window_logical_size) { /* change the size the game draws in */
  double w = AN(0), h = AN(1);
  NEED();
  if (!(w >= 16 && h >= 16 && w <= 16384 && h <= 16384)) { pg_fail(vm, "value", "logical size %gx%g is out of range", w, h); return val_nil(); }
  if (G.in_frame) { pg_fail(vm, "game", "change the logical size outside of drawing"); return val_nil(); }
  G.base_w = w;
  G.base_h = h;
  view_update();
  return val_nil();
}

PG_FN(window_scaling) {
  const char *s = AT(0);
  PG_CHECK();
  if (G.in_frame) { pg_fail(vm, "game", "change the scaling outside of drawing"); return val_nil(); }
  if (set_scaling(vm, s) && G.open) view_update();
  return val_nil();
}

PG_FN(window_fullscreen) {
  bool on = AB(0);
  NEED();
  if (on != IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE)) ToggleBorderlessWindowed();
  return val_nil();
}

PG_FN(window_is_fullscreen) { NEED(); return val_bool(IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE)); }

PG_FN(window_cursor) { bool on = AB(0); NEED(); if (on) ShowCursor(); else HideCursor(); return val_nil(); }
PG_FN(window_capture_mouse) { bool on = AB(0); NEED(); if (on) DisableCursor(); else EnableCursor(); return val_nil(); }

PG_FN(window_icon) {
  const char *path = AT(0);
  NEED();
  Image img = LoadImage(path);
  if (!IsImageValid(img)) { pg_fail(vm, "asset", "cannot load the icon '%s'", path); return val_nil(); }
  ImageFormat(&img, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
  SetWindowIcon(img);
  UnloadImage(img);
  return val_nil();
}

PG_FN(clipboard) { NEED(); const char *s = GetClipboardText(); return pg_text_value(vm, s ? s : ""); }
PG_FN(clipboard_set) { const char *s = AT(0); NEED(); SetClipboardText(s); return val_nil(); }

PG_FN(window_screenshot) {
  const char *path = AT(0);
  NEED();
  save_screenshot(path);
  if (G.in_frame) pg_view_apply();
  return val_nil();
}

/* Reads one framebuffer pixel in logical coordinates; used by automated tests. */
PG_FN(window_pixel) {
  double x = AN(0), y = AN(1);
  NEED();
  rlDrawRenderBatchActive();
  Image img = G.scale == SCALE_PIXEL && G.in_frame ? LoadImageFromTexture(G.canvas.texture) : LoadImageFromScreen();
  double fx = x, fy = y;
  if (G.scale == SCALE_PIXEL && G.in_frame) fy = img.height - 1 - y;
  else { fx = pg_view.px + (x + 0.5) * pg_view.sx; fy = pg_view.py + (y + 0.5) * pg_view.sy; }
  Color c = fx >= 0 && fy >= 0 && fx < img.width && fy < img.height ? GetImageColor(img, (int)fx, (int)fy) : BLANK;
  UnloadImage(img);
  return val_int(((int64_t)c.r << 24) | (c.g << 16) | (c.b << 8) | c.a);
}

const NativeEntry pg_game_natives[] = {
    {"game_open", game_open, 5}, {"game_close", game_close, 0}, {"frame_poll", frame_poll, 0},
    {"frame_begin", frame_begin, 0}, {"frame_end", frame_end, 0}, {"quit", quit, 0},
    {"is_open", is_open, 0}, {"delta", delta, 0}, {"time_now", time_now, 0}, {"fps_now", fps_now, 0},
    {"frame_count", frame_count, 0}, {"frame_work", frame_work, 0}, {"time_scale", time_scale, 1},
    {"max_delta", max_delta, 1}, {"fps_limit", fps_limit, 1},
    {"window_width", window_width, 0}, {"window_height", window_height, 0},
    {"window_scale", window_scale, 0}, {"window_pixel_width", window_pixel_width, 0},
    {"window_pixel_height", window_pixel_height, 0}, {"window_title", window_title, 1},
    {"window_focused", window_focused, 0}, {"window_resized", window_resized, 0},
    {"window_refresh_rate", window_refresh_rate, 0}, {"window_resize", window_resize, 2},
    {"window_logical_size", window_logical_size, 2}, {"window_scaling", window_scaling, 1},
    {"window_fullscreen", window_fullscreen, 1}, {"window_is_fullscreen", window_is_fullscreen, 0},
    {"window_cursor", window_cursor, 1}, {"window_capture_mouse", window_capture_mouse, 1},
    {"window_icon", window_icon, 1}, {"clipboard", clipboard, 0}, {"clipboard_set", clipboard_set, 1},
    {"window_screenshot", window_screenshot, 1}, {"window_pixel", window_pixel, 2}, {0, 0, 0}};

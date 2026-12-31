/* Unified input. Every key, button, stick direction and touch has a name and a
 * value from 0 to 1. Actions map a game's own names to any number of them, and
 * on-screen controls feed values into the same table. */
#include "pg.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "raylib.h"

typedef enum { IN_KEY, IN_EITHER, IN_MOUSE, IN_WHEEL, IN_PAD, IN_STICK, IN_TOUCH } InputKind;
typedef struct { const char *name; InputKind kind; int code, arg; } InputName;

#define LETTER(c) {(const char[]){c, 0}, IN_KEY, c - 32, 0}
static const InputName names[] = {
    LETTER('a'), LETTER('b'), LETTER('c'), LETTER('d'), LETTER('e'), LETTER('f'), LETTER('g'),
    LETTER('h'), LETTER('i'), LETTER('j'), LETTER('k'), LETTER('l'), LETTER('m'), LETTER('n'),
    LETTER('o'), LETTER('p'), LETTER('q'), LETTER('r'), LETTER('s'), LETTER('t'), LETTER('u'),
    LETTER('v'), LETTER('w'), LETTER('x'), LETTER('y'), LETTER('z'),
    {"0", IN_KEY, KEY_ZERO, 0}, {"1", IN_KEY, KEY_ONE, 0}, {"2", IN_KEY, KEY_TWO, 0},
    {"3", IN_KEY, KEY_THREE, 0}, {"4", IN_KEY, KEY_FOUR, 0}, {"5", IN_KEY, KEY_FIVE, 0},
    {"6", IN_KEY, KEY_SIX, 0}, {"7", IN_KEY, KEY_SEVEN, 0}, {"8", IN_KEY, KEY_EIGHT, 0},
    {"9", IN_KEY, KEY_NINE, 0},
    {"up", IN_KEY, KEY_UP, 0}, {"down", IN_KEY, KEY_DOWN, 0}, {"left", IN_KEY, KEY_LEFT, 0},
    {"right", IN_KEY, KEY_RIGHT, 0}, {"space", IN_KEY, KEY_SPACE, 0}, {"enter", IN_KEY, KEY_ENTER, 0},
    {"escape", IN_KEY, KEY_ESCAPE, 0}, {"tab", IN_KEY, KEY_TAB, 0},
    {"backspace", IN_KEY, KEY_BACKSPACE, 0}, {"delete", IN_KEY, KEY_DELETE, 0},
    {"insert", IN_KEY, KEY_INSERT, 0}, {"home", IN_KEY, KEY_HOME, 0}, {"end", IN_KEY, KEY_END, 0},
    {"page_up", IN_KEY, KEY_PAGE_UP, 0}, {"page_down", IN_KEY, KEY_PAGE_DOWN, 0},
    {"f1", IN_KEY, KEY_F1, 0}, {"f2", IN_KEY, KEY_F2, 0}, {"f3", IN_KEY, KEY_F3, 0},
    {"f4", IN_KEY, KEY_F4, 0}, {"f5", IN_KEY, KEY_F5, 0}, {"f6", IN_KEY, KEY_F6, 0},
    {"f7", IN_KEY, KEY_F7, 0}, {"f8", IN_KEY, KEY_F8, 0}, {"f9", IN_KEY, KEY_F9, 0},
    {"f10", IN_KEY, KEY_F10, 0}, {"f11", IN_KEY, KEY_F11, 0}, {"f12", IN_KEY, KEY_F12, 0},
    {"left_shift", IN_KEY, KEY_LEFT_SHIFT, 0}, {"right_shift", IN_KEY, KEY_RIGHT_SHIFT, 0},
    {"left_ctrl", IN_KEY, KEY_LEFT_CONTROL, 0}, {"right_ctrl", IN_KEY, KEY_RIGHT_CONTROL, 0},
    {"left_alt", IN_KEY, KEY_LEFT_ALT, 0}, {"right_alt", IN_KEY, KEY_RIGHT_ALT, 0},
    {"shift", IN_EITHER, KEY_LEFT_SHIFT, KEY_RIGHT_SHIFT},
    {"ctrl", IN_EITHER, KEY_LEFT_CONTROL, KEY_RIGHT_CONTROL},
    {"alt", IN_EITHER, KEY_LEFT_ALT, KEY_RIGHT_ALT},
    {"comma", IN_KEY, KEY_COMMA, 0}, {"period", IN_KEY, KEY_PERIOD, 0}, {"slash", IN_KEY, KEY_SLASH, 0},
    {"backslash", IN_KEY, KEY_BACKSLASH, 0}, {"semicolon", IN_KEY, KEY_SEMICOLON, 0},
    {"quote", IN_KEY, KEY_APOSTROPHE, 0}, {"minus", IN_KEY, KEY_MINUS, 0}, {"equal", IN_KEY, KEY_EQUAL, 0},
    {"left_bracket", IN_KEY, KEY_LEFT_BRACKET, 0}, {"right_bracket", IN_KEY, KEY_RIGHT_BRACKET, 0},
    {"grave", IN_KEY, KEY_GRAVE, 0}, {"menu", IN_KEY, KEY_KB_MENU, 0},
    {"kp_0", IN_KEY, KEY_KP_0, 0}, {"kp_1", IN_KEY, KEY_KP_1, 0}, {"kp_2", IN_KEY, KEY_KP_2, 0},
    {"kp_3", IN_KEY, KEY_KP_3, 0}, {"kp_4", IN_KEY, KEY_KP_4, 0}, {"kp_5", IN_KEY, KEY_KP_5, 0},
    {"kp_6", IN_KEY, KEY_KP_6, 0}, {"kp_7", IN_KEY, KEY_KP_7, 0}, {"kp_8", IN_KEY, KEY_KP_8, 0},
    {"kp_9", IN_KEY, KEY_KP_9, 0}, {"kp_enter", IN_KEY, KEY_KP_ENTER, 0}, {"kp_add", IN_KEY, KEY_KP_ADD, 0},
    {"kp_subtract", IN_KEY, KEY_KP_SUBTRACT, 0}, {"kp_multiply", IN_KEY, KEY_KP_MULTIPLY, 0},
    {"kp_divide", IN_KEY, KEY_KP_DIVIDE, 0}, {"kp_decimal", IN_KEY, KEY_KP_DECIMAL, 0},
    {"back", IN_KEY, KEY_BACK, 0}, /* the Android back button */
    {"mouse_left", IN_MOUSE, MOUSE_BUTTON_LEFT, 0}, {"mouse_right", IN_MOUSE, MOUSE_BUTTON_RIGHT, 0},
    {"mouse_middle", IN_MOUSE, MOUSE_BUTTON_MIDDLE, 0}, {"mouse_side", IN_MOUSE, MOUSE_BUTTON_SIDE, 0},
    {"mouse_extra", IN_MOUSE, MOUSE_BUTTON_EXTRA, 0},
    {"wheel_up", IN_WHEEL, 1, 0}, {"wheel_down", IN_WHEEL, -1, 0},
    {"pad_a", IN_PAD, GAMEPAD_BUTTON_RIGHT_FACE_DOWN, 0}, {"pad_b", IN_PAD, GAMEPAD_BUTTON_RIGHT_FACE_RIGHT, 0},
    {"pad_x", IN_PAD, GAMEPAD_BUTTON_RIGHT_FACE_LEFT, 0}, {"pad_y", IN_PAD, GAMEPAD_BUTTON_RIGHT_FACE_UP, 0},
    {"pad_up", IN_PAD, GAMEPAD_BUTTON_LEFT_FACE_UP, 0}, {"pad_down", IN_PAD, GAMEPAD_BUTTON_LEFT_FACE_DOWN, 0},
    {"pad_left", IN_PAD, GAMEPAD_BUTTON_LEFT_FACE_LEFT, 0}, {"pad_right", IN_PAD, GAMEPAD_BUTTON_LEFT_FACE_RIGHT, 0},
    {"pad_lb", IN_PAD, GAMEPAD_BUTTON_LEFT_TRIGGER_1, 0}, {"pad_rb", IN_PAD, GAMEPAD_BUTTON_RIGHT_TRIGGER_1, 0},
    {"pad_lt", IN_STICK, GAMEPAD_AXIS_LEFT_TRIGGER, 2}, {"pad_rt", IN_STICK, GAMEPAD_AXIS_RIGHT_TRIGGER, 2},
    {"pad_select", IN_PAD, GAMEPAD_BUTTON_MIDDLE_LEFT, 0}, {"pad_start", IN_PAD, GAMEPAD_BUTTON_MIDDLE_RIGHT, 0},
    {"pad_guide", IN_PAD, GAMEPAD_BUTTON_MIDDLE, 0},
    {"pad_ls", IN_PAD, GAMEPAD_BUTTON_LEFT_THUMB, 0}, {"pad_rs", IN_PAD, GAMEPAD_BUTTON_RIGHT_THUMB, 0},
    {"stick_left", IN_STICK, GAMEPAD_AXIS_LEFT_X, -1}, {"stick_right", IN_STICK, GAMEPAD_AXIS_LEFT_X, 1},
    {"stick_up", IN_STICK, GAMEPAD_AXIS_LEFT_Y, -1}, {"stick_down", IN_STICK, GAMEPAD_AXIS_LEFT_Y, 1},
    {"rstick_left", IN_STICK, GAMEPAD_AXIS_RIGHT_X, -1}, {"rstick_right", IN_STICK, GAMEPAD_AXIS_RIGHT_X, 1},
    {"rstick_up", IN_STICK, GAMEPAD_AXIS_RIGHT_Y, -1}, {"rstick_down", IN_STICK, GAMEPAD_AXIS_RIGHT_Y, 1},
    {"touch", IN_TOUCH, 0, 0}};
enum { N_NAMES = (int)(sizeof names / sizeof *names), N_PADS = 4, MAX_BINDINGS = 12, N_TOUCH = 10 };

typedef struct { char *name; int n, ids[MAX_BINDINGS]; } Action;
typedef struct { int64_t frame; int kind, id; float x, y; } Scripted; /* kind: 0 value, 1 mouse, 2 touch, 3 lift */

static struct {
  /* [0] merges all devices, [1..4] hold a single game pad */
  float cur[N_PADS + 1][N_NAMES], prev[N_PADS + 1][N_NAMES];
  float virt[N_NAMES], sim[N_NAMES];
  Action *actions;
  int n_actions, cap_actions;
  float deadzone;
  float mx, my, mdx, mdy, wheel;
  bool sim_mouse;
  struct { bool on; float x, y; } sim_touch[N_TOUCH];
  struct { int id; float x, y; } touch[N_TOUCH];
  int n_touch;
  char typed[128];
  Scripted *script;
  int n_script;
  int last;
} S;

/* ---- names --------------------------------------------------------------- */
/* Open addressing: physical inputs store index+1, actions store -(index+1). */
static struct { const char *key; int val; } table[1024];

static uint32_t hash_of(const char *s) {
  uint32_t h = 2166136261u;
  while (*s) h = (h ^ (unsigned char)*s++) * 16777619u;
  return h;
}

static int lookup(const char *s) {
  for (uint32_t i = hash_of(s);; i++) {
    i &= 1023;
    if (!table[i].key) return 0;
    if (strcmp(table[i].key, s) == 0) return table[i].val;
  }
}

static void insert(const char *key, int val) {
  uint32_t i = hash_of(key) & 1023;
  while (table[i].key && strcmp(table[i].key, key) != 0) i = (i + 1) & 1023;
  table[i].key = key;
  table[i].val = val;
}

static bool table_ready;

static void rebuild_table(void) {
  memset(table, 0, sizeof table);
  for (int i = 0; i < N_NAMES; i++) insert(names[i].name, i + 1);
  for (int i = 0; i < S.n_actions; i++) insert(S.actions[i].name, -(i + 1)); /* actions win */
  table_ready = true;
}

static int need_name(VM *vm, const char *s) {
  if (vm->has_error) return 0;
  if (!table_ready) rebuild_table();
  int v = lookup(s);
  if (!v) pg_fail(vm, "input", "unknown input '%s': bind it with Input.bind(\"%s\", \"space\") or use a name from docs/input.md", s, s);
  return v;
}

static int physical(VM *vm, const char *s) {
  if (vm->has_error) return -1;
  for (int i = 0; i < N_NAMES; i++)
    if (strcmp(names[i].name, s) == 0) return i;
  pg_fail(vm, "input", "'%s' is not the name of a key, button or stick direction", s);
  return -1;
}

static float value_of(int code, const float *v) {
  if (code > 0) return v[code - 1];
  float m = 0;
  if (code < 0) {
    const Action *x = &S.actions[-code - 1];
    for (int i = 0; i < x->n; i++) m = fmaxf(m, v[x->ids[i]]);
  }
  return m;
}

/* ---- per-frame update ---------------------------------------------------- */
static float axis_value(int pad, const InputName *n) {
  float v = GetGamepadAxisMovement(pad, n->code);
  if (n->arg == 2) return fmaxf(0, (v + 1) * 0.5f); /* triggers rest at -1 */
  v *= (float)n->arg;
  return v <= S.deadzone ? 0 : fminf(1, (v - S.deadzone) / (1 - S.deadzone));
}

static void to_logical(Vector2 p, float *x, float *y) {
  double kx = (double)GetRenderWidth() / fmax(1, GetScreenWidth());
  double ky = (double)GetRenderHeight() / fmax(1, GetScreenHeight());
  *x = (float)((p.x * kx - pg_view.px) / pg_view.sx);
  *y = (float)((p.y * ky - pg_view.py) / pg_view.sy);
}

static void parse_script(const char *s) {
  /* "10:right:1,40:right:0,50:mouse:100:80,60:touch:0:20:30,70:lift:0" */
  while (s && *s) {
    char item[96], *part[5] = {0};
    size_t len = strcspn(s, ",");
    if (len < sizeof item) {
      memcpy(item, s, len);
      item[len] = 0;
      int n = 0;
      for (char *p = item; p && n < 5;) {
        part[n++] = p;
        p = strchr(p, ':');
        if (p) *p++ = 0;
      }
      Scripted e = {.frame = atoll(part[0]), .kind = -1};
      if (n == 4 && strcmp(part[1], "mouse") == 0) { e.kind = 1; e.x = (float)atof(part[2]); e.y = (float)atof(part[3]); }
      else if (n == 5 && strcmp(part[1], "touch") == 0) { e.kind = 2; e.id = atoi(part[2]); e.x = (float)atof(part[3]); e.y = (float)atof(part[4]); }
      else if (n == 3 && strcmp(part[1], "lift") == 0) { e.kind = 3; e.id = atoi(part[2]); }
      else if (n == 3)
        for (int i = 0; i < N_NAMES; i++)
          if (strcmp(names[i].name, part[1]) == 0) { e.kind = 0; e.id = i; e.x = (float)atof(part[2]); }
      if (e.kind < 0 || ((e.kind == 2 || e.kind == 3) && (e.id < 0 || e.id >= N_TOUCH))) {
        pg_log(PG_WARN, "ignoring scripted input '%.*s'", (int)len, s);
      } else {
        S.script = por_realloc(S.script, (size_t)(S.n_script + 1) * sizeof *S.script);
        S.script[S.n_script++] = e;
      }
    }
    s += len;
    if (*s) s++;
  }
}

void pg_input_init(void) {
  if (S.deadzone == 0) S.deadzone = 0.2f;
  S.last = -1;
  rebuild_table();
  if (pg_options.input && !S.n_script) parse_script(pg_options.input);
}

static void play_script(void) {
  for (int i = 0; i < S.n_script; i++) {
    const Scripted *e = &S.script[i];
    if (e->frame != pg_frame_index()) continue;
    if (e->kind == 0) S.sim[e->id] = e->x;
    else if (e->kind == 1) { S.sim_mouse = true; S.mdx = e->x - S.mx; S.mdy = e->y - S.my; S.mx = e->x; S.my = e->y; }
    else if (e->kind == 2) { S.sim_touch[e->id].on = true; S.sim_touch[e->id].x = e->x; S.sim_touch[e->id].y = e->y; }
    else S.sim_touch[e->id].on = false;
  }
}

void pg_input_update(double dt) {
  (void)dt;
  memcpy(S.prev, S.cur, sizeof S.cur);
  S.wheel = GetMouseWheelMove();

  if (S.sim_mouse) S.mdx = S.mdy = 0;
  else {
    to_logical(GetMousePosition(), &S.mx, &S.my);
    Vector2 d = GetMouseDelta();
    S.mdx = (float)(d.x / pg_view.sx);
    S.mdy = (float)(d.y / pg_view.sy);
  }
  play_script();

  S.n_touch = 0;
  int n = GetTouchPointCount();
  for (int i = 0; i < n && S.n_touch < N_TOUCH; i++) {
    S.touch[S.n_touch].id = GetTouchPointId(i);
    to_logical(GetTouchPosition(i), &S.touch[S.n_touch].x, &S.touch[S.n_touch].y);
    S.n_touch++;
  }
  for (int i = 0; i < N_TOUCH && S.n_touch < N_TOUCH; i++)
    if (S.sim_touch[i].on) {
      S.touch[S.n_touch].id = i;
      S.touch[S.n_touch].x = S.sim_touch[i].x;
      S.touch[S.n_touch++].y = S.sim_touch[i].y;
    }

  /* keys tapped and released between two frames still count once */
  bool tapped[512] = {false};
  for (int k; (k = GetKeyPressed()) > 0;) if (k < 512) tapped[k] = true;
  bool pad_on[N_PADS];
  for (int p = 0; p < N_PADS; p++) pad_on[p] = IsGamepadAvailable(p);

  for (int i = 0; i < N_NAMES; i++) {
    const InputName *q = &names[i];
    float v = 0;
    switch (q->kind) {
      case IN_KEY: v = IsKeyDown(q->code) || tapped[q->code]; break;
      case IN_EITHER: v = IsKeyDown(q->code) || IsKeyDown(q->arg) || tapped[q->code] || tapped[q->arg]; break;
      case IN_MOUSE: v = IsMouseButtonDown(q->code); break;
      case IN_WHEEL: v = S.wheel * (float)q->code > 0; break;
      case IN_TOUCH: v = S.n_touch > 0; break;
      case IN_PAD: case IN_STICK:
        for (int p = 0; p < N_PADS; p++) {
          float pv = !pad_on[p] ? 0 : q->kind == IN_PAD ? IsGamepadButtonDown(p, q->code) : axis_value(p, q);
          S.cur[p + 1][i] = pv;
          v = fmaxf(v, pv);
        }
        break;
    }
    v = fmaxf(v, fmaxf(S.virt[i], S.sim[i]));
    if (v >= 0.5f && S.prev[0][i] < 0.5f) S.last = i;
    S.cur[0][i] = v;
  }

  /* the left mouse button acts as one finger on devices without a touch screen */
  if (S.n_touch == 0 && S.cur[0][lookup("mouse_left") - 1] >= 0.5f) {
    S.touch[0].id = 0;
    S.touch[0].x = S.mx;
    S.touch[0].y = S.my;
    S.n_touch = 1;
    S.cur[0][lookup("touch") - 1] = 1;
  }

  size_t len = 0;
  for (int c; (c = GetCharPressed()) > 0;) {
    int size = 0;
    const char *u = CodepointToUTF8(c, &size);
    if (len + (size_t)size < sizeof S.typed) { memcpy(S.typed + len, u, (size_t)size); len += (size_t)size; }
  }
  S.typed[len] = 0;
}

/* ---- natives ------------------------------------------------------------- */
PG_FN(down) { int c = need_name(vm, AT(0)); PG_CHECK(); return val_bool(value_of(c, S.cur[0]) >= 0.5f); }
PG_FN(pressed) { int c = need_name(vm, AT(0)); PG_CHECK(); return val_bool(value_of(c, S.cur[0]) >= 0.5f && value_of(c, S.prev[0]) < 0.5f); }
PG_FN(released) { int c = need_name(vm, AT(0)); PG_CHECK(); return val_bool(value_of(c, S.cur[0]) < 0.5f && value_of(c, S.prev[0]) >= 0.5f); }
PG_FN(value) { int c = need_name(vm, AT(0)); PG_CHECK(); return val_num(value_of(c, S.cur[0])); }

PG_FN(axis) {
  int neg = need_name(vm, AT(0)), pos = need_name(vm, AT(1));
  PG_CHECK();
  return val_num((double)value_of(pos, S.cur[0]) - (double)value_of(neg, S.cur[0]));
}

static int pad_arg(VM *vm, Value *a, int i) {
  int64_t p = AI(i);
  if (!vm->has_error && (p < 1 || p > N_PADS)) pg_fail(vm, "input", "game pads are numbered 1 to %d", N_PADS);
  return (int)p;
}

PG_FN(pad_connected) { int p = pad_arg(vm, a, 0); PG_CHECK(); return val_bool(pg_window_open() && IsGamepadAvailable(p - 1)); }
PG_FN(pad_name) { int p = pad_arg(vm, a, 0); PG_CHECK(); return pg_text_value(vm, pg_window_open() && IsGamepadAvailable(p - 1) ? GetGamepadName(p - 1) : ""); }
PG_FN(pad_value) { int p = pad_arg(vm, a, 0), c = need_name(vm, AT(1)); PG_CHECK(); return val_num(value_of(c, S.cur[p])); }
PG_FN(pad_pressed) { int p = pad_arg(vm, a, 0), c = need_name(vm, AT(1)); PG_CHECK(); return val_bool(value_of(c, S.cur[p]) >= 0.5f && value_of(c, S.prev[p]) < 0.5f); }

PG_FN(bind) {
  const char *action = AT(0);
  int id = physical(vm, AT(1));
  PG_CHECK();
  if (!*action || strlen(action) > 64) { pg_fail(vm, "input", "an action needs a short name"); return val_nil(); }
  Action *x = NULL;
  for (int i = 0; i < S.n_actions; i++)
    if (strcmp(S.actions[i].name, action) == 0) x = &S.actions[i];
  if (!x) {
    if (S.n_actions >= 256) { pg_fail(vm, "input", "too many actions"); return val_nil(); }
    if (S.n_actions == S.cap_actions) {
      S.cap_actions = S.cap_actions ? S.cap_actions * 2 : 16;
      S.actions = por_realloc(S.actions, (size_t)S.cap_actions * sizeof *S.actions);
    }
    x = &S.actions[S.n_actions++];
    x->name = por_strdup(action);
    x->n = 0;
  }
  for (int i = 0; i < x->n; i++) if (x->ids[i] == id) return val_nil();
  if (x->n == MAX_BINDINGS) { pg_fail(vm, "input", "'%s' already has %d bindings", action, MAX_BINDINGS); return val_nil(); }
  x->ids[x->n++] = id;
  rebuild_table();
  return val_nil();
}

PG_FN(unbind) {
  const char *action = AT(0);
  PG_CHECK();
  for (int i = 0; i < S.n_actions; i++)
    if (strcmp(S.actions[i].name, action) == 0) S.actions[i].n = 0;
  return val_nil();
}

PG_FN(bindings) {
  int c = need_name(vm, AT(0));
  PG_CHECK();
  List *l = list_new(vm, 4);
  pg_root(vm, l);
  if (c > 0) list_push_value(vm, l, pg_text_value(vm, names[c - 1].name));
  else
    for (int i = 0; i < S.actions[-c - 1].n; i++)
      list_push_value(vm, l, pg_text_value(vm, names[S.actions[-c - 1].ids[i]].name));
  pg_unroot(vm, 1);
  return val_obj(l);
}

PG_FN(is_bound) { const char *s = AT(0); PG_CHECK(); return val_bool(lookup(s) < 0); }
PG_FN(last_pressed) { const char *s = S.last >= 0 ? names[S.last].name : ""; S.last = -1; return pg_text_value(vm, s); }
PG_FN(typed) { return pg_text_value(vm, S.typed); }

PG_FN(repeated) {
  int i = physical(vm, AT(0));
  PG_CHECK();
  bool r = S.cur[0][i] >= 0.5f && S.prev[0][i] < 0.5f;
  if (names[i].kind == IN_KEY && pg_window_open()) r = r || IsKeyPressedRepeat(names[i].code);
  return val_bool(r);
}

PG_FN(deadzone) {
  float d = AF(0);
  PG_CHECK();
  S.deadzone = d < 0.01f ? 0.01f : d > 0.9f ? 0.9f : d;
  return val_nil();
}

PG_FN(mouse_x) { return val_num(S.mx); }
PG_FN(mouse_y) { return val_num(S.my); }
PG_FN(mouse_dx) { return val_num(S.mdx); }
PG_FN(mouse_dy) { return val_num(S.mdy); }
PG_FN(wheel) { return val_num(S.wheel); }
PG_FN(touch_count) { return val_int(S.n_touch); }

static int touch_arg(VM *vm, Value *a) {
  int64_t i = AI(0);
  if (!vm->has_error && (i < 0 || i >= S.n_touch)) pg_fail(vm, "input", "touch %lld does not exist (%d active)", (long long)i, S.n_touch);
  return (int)i;
}
PG_FN(touch_x) { int i = touch_arg(vm, a); PG_CHECK(); return val_num(S.touch[i].x); }
PG_FN(touch_y) { int i = touch_arg(vm, a); PG_CHECK(); return val_num(S.touch[i].y); }
PG_FN(touch_id) { int i = touch_arg(vm, a); PG_CHECK(); return val_int(S.touch[i].id); }

/* On-screen controls: visible to the game in the same frame. */
PG_FN(virtual_set) {
  int i = physical(vm, AT(0));
  float v = AF(1);
  PG_CHECK();
  v = v < 0 ? 0 : v > 1 ? 1 : v;
  if (v < S.virt[i] && S.cur[0][i] <= S.virt[i]) S.cur[0][i] = fmaxf(v, S.sim[i]);
  S.virt[i] = v;
  S.cur[0][i] = fmaxf(S.cur[0][i], v);
  return val_nil();
}

/* Simulated input for automated tests; takes effect in the next frame. */
PG_FN(simulate) { int i = physical(vm, AT(0)); float v = AF(1); PG_CHECK(); S.sim[i] = v < 0 ? 0 : v > 1 ? 1 : v; return val_nil(); }
PG_FN(simulate_mouse) { float x = AF(0), y = AF(1); PG_CHECK(); S.sim_mouse = true; S.mx = x; S.my = y; return val_nil(); }

PG_FN(simulate_touch) {
  int64_t id = AI(0);
  float x = AF(1), y = AF(2);
  bool on = AB(3);
  PG_CHECK();
  if (id < 0 || id >= N_TOUCH) { pg_fail(vm, "input", "touch ids go from 0 to %d", N_TOUCH - 1); return val_nil(); }
  S.sim_touch[id].on = on;
  S.sim_touch[id].x = x;
  S.sim_touch[id].y = y;
  return val_nil();
}

const NativeEntry pg_input_natives[] = {
    {"down", down, 1}, {"pressed", pressed, 1}, {"released", released, 1}, {"value", value, 1},
    {"axis", axis, 2}, {"pad_connected", pad_connected, 1}, {"pad_name", pad_name, 1},
    {"pad_value", pad_value, 2}, {"pad_pressed", pad_pressed, 2}, {"bind", bind, 2},
    {"unbind", unbind, 1}, {"bindings", bindings, 1}, {"is_bound", is_bound, 1},
    {"last_pressed", last_pressed, 0}, {"typed", typed, 0}, {"repeated", repeated, 1},
    {"deadzone", deadzone, 1}, {"mouse_x", mouse_x, 0}, {"mouse_y", mouse_y, 0},
    {"mouse_dx", mouse_dx, 0}, {"mouse_dy", mouse_dy, 0}, {"wheel", wheel, 0},
    {"touch_count", touch_count, 0}, {"touch_x", touch_x, 1}, {"touch_y", touch_y, 1},
    {"touch_id", touch_id, 1}, {"virtual_set", virtual_set, 2}, {"simulate", simulate, 2},
    {"simulate_mouse", simulate_mouse, 2}, {"simulate_touch", simulate_touch, 4}, {0, 0, 0}};

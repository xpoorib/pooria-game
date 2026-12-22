/* Sound effects, generated tones and streamed music with separate volumes. */
#include "pg.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "raylib.h"

enum { VOICES = 8 };
typedef struct {
  Sound voice[VOICES]; /* [0] owns the samples, the others are aliases */
  float level[VOICES]; /* requested volume before mixing */
  int n;
  uint64_t started[VOICES];
  float volume;
} PgSound;

typedef struct {
  Music m;
  unsigned char *data; /* the stream reads from here */
  bool ready, playing;
  float volume, gain, target, speed; /* gain moves to target while fading */
  bool stop_after_fade;
} PgMusic;

static void sound_free(void *item) {
  PgSound *s = item;
  for (int i = 1; i < s->n; i++) UnloadSoundAlias(s->voice[i]);
  if (s->n) UnloadSound(s->voice[0]);
}
static void music_free(void *item) {
  PgMusic *m = item;
  if (m->ready) UnloadMusicStream(m->m);
  free(m->data);
}
PG_POOL(sounds, "sound", PgSound, sound_free);
PG_POOL(musics, "music", PgMusic, music_free);

static struct {
  bool tried;
  float master, sfx, music;
  double lx, ly, lz, rx, rz, range; /* listener position, right vector, hearing range */
  uint64_t clock;
} A = {.master = 1, .sfx = 1, .music = 1, .rx = 1, .range = 800};

/* The device opens on first use. Without one, games keep running silently. */
static bool ready(void) {
  if (!A.tried) {
    A.tried = true;
    InitAudioDevice();
    if (IsAudioDeviceReady()) SetMasterVolume(A.master);
    else pg_log(PG_WARN, "no audio device: the game runs without sound");
  }
  return IsAudioDeviceReady();
}

void pg_audio_shutdown(void) {
  pg_pool_clear(&sounds);
  pg_pool_clear(&musics);
  if (IsAudioDeviceReady()) CloseAudioDevice();
  A.tried = false;
}

static void music_level(PgMusic *m) { if (m->ready) SetMusicVolume(m->m, m->volume * m->gain * A.music); }

void pg_audio_update(double dt) {
  for (int i = 0; i < musics.cap; i++) {
    PgMusic *m = pg_pool_at(&musics, i);
    if (!m || !m->ready || !m->playing) continue;
    if (m->gain != m->target) {
      float step = m->speed * (float)dt;
      m->gain = m->gain < m->target ? fminf(m->target, m->gain + step) : fmaxf(m->target, m->gain - step);
      music_level(m);
      if (m->gain == m->target && m->stop_after_fade) { StopMusicStream(m->m); m->playing = m->stop_after_fade = false; continue; }
    }
    UpdateMusicStream(m->m);
    if (!m->m.looping && !IsMusicStreamPlaying(m->m)) m->playing = false;
  }
}

/* ---- sounds ------------------------------------------------------------------- */
static Value sound_add(VM *vm, Wave wave, const char *what) {
  int64_t id;
  if (!IsWaveValid(wave)) { pg_fail(vm, "asset", "cannot load the sound '%s': missing file or unsupported format", what); return val_nil(); }
  PgSound *s = pg_pool_add(&sounds, &id);
  s->volume = 1;
  if (ready()) {
    s->voice[0] = LoadSoundFromWave(wave);
    s->n = IsSoundValid(s->voice[0]) ? 1 : 0;
  }
  UnloadWave(wave);
  return val_int(id);
}

PG_FN(sound_load) { const char *p = AT(0); PG_CHECK(); if (!pg_need_window(vm)) return val_nil(); return sound_add(vm, LoadWave(p), p); }

PG_FN(sound_tone) { /* shape, start and end frequency in Hz, seconds */
  const char *shape = AT(0);
  double f0 = AN(1), f1 = AN(2), len = AN(3);
  PG_CHECK();
  if (!pg_need_window(vm)) return val_nil();
  static const char *const shapes[] = {"square", "sine", "triangle", "saw", "noise"};
  int k = 0;
  while (k < 5 && strcmp(shape, shapes[k]) != 0) k++;
  if (k == 5) { pg_fail(vm, "value", "unknown wave '%s' (use square, sine, triangle, saw or noise)", shape); return val_nil(); }
  if (!(len > 0 && len <= 30) || !(f0 >= 0 && f1 >= 0 && f0 <= 20000 && f1 <= 20000)) { pg_fail(vm, "value", "tones last up to 30 seconds and use 0 to 20000 Hz"); return val_nil(); }
  const int rate = 44100;
  int n = (int)(len * rate), attack = rate / 200;
  short *d = MemAlloc((unsigned int)n * 2);
  double phase = 0, hold = 0;
  uint32_t noise = 0x1234567;
  for (int i = 0; i < n; i++) {
    double t = (double)i / n, f = f0 + (f1 - f0) * t, v;
    double before = floor(phase * 2);
    phase += f / rate;
    double p = phase - floor(phase);
    if (floor(phase * 2) != before) { noise ^= noise << 13; noise ^= noise >> 17; noise ^= noise << 5; hold = (noise & 0xffff) / 32768.0 - 1; }
    switch (k) {
      case 0: v = p < 0.5 ? 0.6 : -0.6; break;
      case 1: v = sin(2 * PI * p); break;
      case 2: v = 4 * fabs(p - 0.5) - 1; break;
      case 3: v = (2 * p - 1) * 0.6; break;
      default: v = hold * 0.8;
    }
    double env = fmin(1, (double)i / attack) * (1 - t) * (1 - t * 0.3);
    d[i] = (short)(v * env * 28000);
  }
  return sound_add(vm, (Wave){(unsigned int)n, (unsigned int)rate, 16, 1, d}, "tone");
}

static PgSound *sound_arg(VM *vm, Value v) {
  Rec *r = pg_rec(vm, v, "Sound", 1);
  return r ? pg_pool_get(vm, &sounds, r->fields[0].tag == VAL_INT ? r->fields[0].i : 0) : NULL;
}

static void play(PgSound *s, double volume, double pitch, double pan) {
  if (!s->n || !ready()) return;
  int v = -1;
  for (int i = 0; i < s->n && v < 0; i++) if (!IsSoundPlaying(s->voice[i])) v = i;
  if (v < 0 && s->n < VOICES) {
    s->voice[s->n] = LoadSoundAlias(s->voice[0]);
    v = s->n++;
  }
  if (v < 0) { /* all voices busy: replace the oldest */
    v = 0;
    for (int i = 1; i < s->n; i++) if (s->started[i] < s->started[v]) v = i;
  }
  s->started[v] = ++A.clock;
  s->level[v] = (float)fmin(4, fmax(0, volume));
  SetSoundVolume(s->voice[v], s->level[v] * s->volume * A.sfx);
  SetSoundPitch(s->voice[v], (float)fmin(16, fmax(0.05, pitch)));
  SetSoundPan(s->voice[v], (float)fmin(1, fmax(-1, pan)));
  PlaySound(s->voice[v]);
}

PG_FN(sound_play) { PgSound *s = sound_arg(vm, a[0]); PG_CHECK(); play(s, 1, 1, 0); return val_nil(); }
PG_FN(sound_play_with) { PgSound *s = sound_arg(vm, a[0]); double v = AN(1), p = AN(2), pan = AN(3); PG_CHECK(); play(s, v, p, pan); return val_nil(); }

PG_FN(sound_play_at) {
  PgSound *s = sound_arg(vm, a[0]);
  double x = AN(1) - A.lx, y = AN(2) - A.ly, z = AN(3) - A.lz, v = AN(4);
  PG_CHECK();
  double d = sqrt(x * x + y * y + z * z), near = fmax(0, 1 - d / A.range);
  if (near > 0) play(s, v * near * near, 1, d > 0 ? (x * A.rx + z * A.rz) / d * fmin(1, 2 * d / A.range) : 0);
  return val_nil();
}

PG_FN(sound_stop) { PgSound *s = sound_arg(vm, a[0]); PG_CHECK(); for (int i = 0; i < s->n; i++) StopSound(s->voice[i]); return val_nil(); }

PG_FN(sound_is_playing) {
  PgSound *s = sound_arg(vm, a[0]);
  PG_CHECK();
  for (int i = 0; i < s->n; i++) if (IsSoundPlaying(s->voice[i])) return val_bool(true);
  return val_bool(false);
}

static void sound_levels(PgSound *s) { for (int i = 0; i < s->n; i++) SetSoundVolume(s->voice[i], s->level[i] * s->volume * A.sfx); }
PG_FN(sound_volume) { PgSound *s = sound_arg(vm, a[0]); double v = AN(1); PG_CHECK(); s->volume = (float)fmin(4, fmax(0, v)); sound_levels(s); return val_nil(); }

PG_FN(sound_unload) { Rec *r = pg_rec(vm, a[0], "Sound", 1); PG_CHECK(); if (r->fields[0].tag == VAL_INT) pg_pool_remove(&sounds, r->fields[0].i); return val_nil(); }

/* ---- music ----------------------------------------------------------------------- */
PG_FN(music_load) {
  const char *path = AT(0);
  PG_CHECK();
  if (!pg_need_window(vm)) return val_nil();
  int size = 0;
  unsigned char *data = pg_file_load(path, &size);
  if (!data) { pg_fail(vm, "asset", "cannot read the music '%s'", path); return val_nil(); }
  Music m = {0};
  bool on = ready();
  if (on) {
    m = LoadMusicStreamFromMemory(GetFileExtension(path), data, size);
    if (!IsMusicValid(m)) { free(data); pg_fail(vm, "asset", "'%s' is not a supported music file", path); return val_nil(); }
  }
  int64_t id;
  PgMusic *p = pg_pool_add(&musics, &id);
  *p = (PgMusic){.m = m, .data = data, .ready = on, .volume = 1, .gain = 1, .target = 1};
  p->m.looping = true;
  return val_int(id);
}

static PgMusic *music_arg(VM *vm, Value v) {
  Rec *r = pg_rec(vm, v, "Music", 1);
  return r ? pg_pool_get(vm, &musics, r->fields[0].tag == VAL_INT ? r->fields[0].i : 0) : NULL;
}

PG_FN(music_play) {
  PgMusic *m = music_arg(vm, a[0]);
  PG_CHECK();
  m->gain = m->target = 1;
  m->stop_after_fade = false;
  m->playing = true;
  music_level(m);
  if (m->ready) PlayMusicStream(m->m);
  return val_nil();
}
PG_FN(music_stop) { PgMusic *m = music_arg(vm, a[0]); PG_CHECK(); m->playing = false; if (m->ready) StopMusicStream(m->m); return val_nil(); }
PG_FN(music_pause) { PgMusic *m = music_arg(vm, a[0]); PG_CHECK(); m->playing = false; if (m->ready) PauseMusicStream(m->m); return val_nil(); }
PG_FN(music_resume) { PgMusic *m = music_arg(vm, a[0]); PG_CHECK(); m->playing = true; if (m->ready) ResumeMusicStream(m->m); return val_nil(); }
PG_FN(music_is_playing) { PgMusic *m = music_arg(vm, a[0]); PG_CHECK(); return val_bool(m->playing); }
PG_FN(music_volume) { PgMusic *m = music_arg(vm, a[0]); double v = AN(1); PG_CHECK(); m->volume = (float)fmin(4, fmax(0, v)); music_level(m); return val_nil(); }
PG_FN(music_pitch) { PgMusic *m = music_arg(vm, a[0]); double v = AN(1); PG_CHECK(); if (m->ready) SetMusicPitch(m->m, (float)fmin(16, fmax(0.05, v))); return val_nil(); }
PG_FN(music_loop) { PgMusic *m = music_arg(vm, a[0]); bool on = AB(1); PG_CHECK(); m->m.looping = on; return val_nil(); }
PG_FN(music_seek) { PgMusic *m = music_arg(vm, a[0]); double t = AN(1); PG_CHECK(); if (m->ready) SeekMusicStream(m->m, (float)fmax(0, t)); return val_nil(); }
PG_FN(music_length) { PgMusic *m = music_arg(vm, a[0]); PG_CHECK(); return val_num(m->ready ? GetMusicTimeLength(m->m) : 0); }
PG_FN(music_position) { PgMusic *m = music_arg(vm, a[0]); PG_CHECK(); return val_num(m->ready ? GetMusicTimePlayed(m->m) : 0); }

PG_FN(music_fade) { /* target gain 0..1 over seconds; stops when it reaches 0 */
  PgMusic *m = music_arg(vm, a[0]);
  double to = AN(1), seconds = AN(2);
  PG_CHECK();
  m->target = (float)fmin(1, fmax(0, to));
  m->speed = seconds > 0 ? (float)(fabs(m->target - m->gain) / seconds) : 1e9f;
  m->stop_after_fade = m->target == 0;
  return val_nil();
}
PG_FN(music_unload) { Rec *r = pg_rec(vm, a[0], "Music", 1); PG_CHECK(); if (r->fields[0].tag == VAL_INT) pg_pool_remove(&musics, r->fields[0].i); return val_nil(); }

/* ---- mixer ------------------------------------------------------------------------- */
PG_FN(audio_available) { return val_bool(pg_window_open() && ready()); }

PG_FN(audio_volume) {
  const char *bus = AT(0);
  float v = AF(1);
  PG_CHECK();
  v = fminf(1, fmaxf(0, v));
  if (strcmp(bus, "master") == 0) { A.master = v; if (IsAudioDeviceReady()) SetMasterVolume(v); }
  else if (strcmp(bus, "sound") == 0) { A.sfx = v; for (int i = 0; i < sounds.cap; i++) if (pg_pool_at(&sounds, i)) sound_levels(pg_pool_at(&sounds, i)); }
  else if (strcmp(bus, "music") == 0) { A.music = v; for (int i = 0; i < musics.cap; i++) if (pg_pool_at(&musics, i)) music_level(pg_pool_at(&musics, i)); }
  else pg_fail(vm, "value", "unknown volume '%s' (use master, sound or music)", bus);
  return val_nil();
}

PG_FN(audio_volume_of) {
  const char *bus = AT(0);
  PG_CHECK();
  return val_num(strcmp(bus, "sound") == 0 ? A.sfx : strcmp(bus, "music") == 0 ? A.music : A.master);
}

PG_FN(audio_listener) { /* position, facing angle in degrees (0 = towards -z), range */
  double x = AN(0), y = AN(1), z = AN(2), angle = AN(3) * DEG2RAD, range = AN(4);
  PG_CHECK();
  if (!(range > 0)) { pg_fail(vm, "value", "the hearing range must be positive"); return val_nil(); }
  A.lx = x; A.ly = y; A.lz = z;
  A.rx = cos(angle); A.rz = sin(angle);
  A.range = range;
  return val_nil();
}

const NativeEntry pg_audio_natives[] = {
    {"sound_load", sound_load, 1}, {"sound_tone", sound_tone, 4}, {"sound_play", sound_play, 1},
    {"sound_play_with", sound_play_with, 4}, {"sound_play_at", sound_play_at, 5}, {"sound_stop", sound_stop, 1},
    {"sound_is_playing", sound_is_playing, 1}, {"sound_volume", sound_volume, 2}, {"sound_unload", sound_unload, 1},
    {"music_load", music_load, 1}, {"music_play", music_play, 1}, {"music_stop", music_stop, 1},
    {"music_pause", music_pause, 1}, {"music_resume", music_resume, 1}, {"music_is_playing", music_is_playing, 1},
    {"music_volume", music_volume, 2}, {"music_pitch", music_pitch, 2}, {"music_loop", music_loop, 2},
    {"music_seek", music_seek, 2}, {"music_length", music_length, 1}, {"music_position", music_position, 1},
    {"music_fade", music_fade, 3}, {"music_unload", music_unload, 1}, {"audio_available", audio_available, 0},
    {"audio_volume", audio_volume, 2}, {"audio_volume_of", audio_volume_of, 1},
    {"audio_listener", audio_listener, 5}, {0, 0, 0}};

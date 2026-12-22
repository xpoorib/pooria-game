#ifndef PG_GFX_H
#define PG_GFX_H
/* Graphics helpers shared by the drawing modules (needs raylib). */
#include "pg.h"
#include "raylib.h"

typedef struct {
  Texture2D tex;
  RenderTexture2D rt; /* when target is set */
  bool target;
} PgTexture;

Color pg_color(int64_t rgba);
PgTexture *pg_texture(VM *vm, Value record); /* NULL + error when stale */
void pg_blit(const PgTexture *t, Rectangle src, Rectangle dst, Vector2 origin, float angle, Color tint);
void pg_visible(float *x0, float *y0, float *x1, float *y1);
#endif

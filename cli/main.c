/* pooria-game: command line entry point. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "fs.h"
#include "pg.h"

int por_cli_main(int argc, char **argv);

#ifndef PG_GRAPHICS_NAME
#define PG_GRAPHICS_NAME "unknown"
#endif

/* `pooria-game doctor`: the window-open error points here, so keep it real.
 * Prints build facts that have no window/display dependency; a failing
 * window is diagnosed when a game actually tries to open one. */
static int doctor(void) {
  printf("pooria-game %s\n", PG_VERSION);
  printf("  platform:        %s\n", pg_platform_name());
  printf("  graphics:        %s\n", PG_GRAPHICS_NAME);
#ifdef PG_NULL_WINDOW_BUILD
  printf("  window backend:  EGL null window (headless rendering)\n");
#else
  printf("  window backend:  native (GLFW)\n");
#endif
  printf("  physics:         Box2D (2D), single-threaded deterministic steps\n");
  printf("\nTry:  pooria-game run examples/pong/main.pooria\n");
  printf("      pooria-game run tests/runtime_test.pooria   (needs a display or Xvfb)\n");
  printf("Environment: POORIA_GAME_FRAMES, POORIA_GAME_FIXED_DT, POORIA_GAME_HIDDEN,\n");
  printf("             POORIA_GAME_SCREENSHOT, POORIA_GAME_INPUT (see docs/testing.md)\n");
  if (pg_options.frames > 0) printf("  note: POORIA_GAME_FRAMES=%d is set; games quit after that many frames\n", pg_options.frames);
  if (pg_options.fixed_dt > 0) printf("  note: POORIA_GAME_FIXED_DT=%g is set; frame delta is forced\n", pg_options.fixed_dt);
  return 0;
}

int main(int argc, char **argv) {
  pg_options_from_env();
  if (argc >= 2 && strcmp(argv[1], "doctor") == 0) return doctor();
  if (argc >= 3 && strcmp(argv[1], "run") == 0) {
    char *dir = fs_dirname(argv[2]);
    pg_files_set_root(dir);
    free(dir);
  }
  int rc = por_cli_main(argc, argv);
  pg_game_shutdown();
  pg_files_close();
  return rc;
}

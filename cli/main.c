/* pooria-game: command line entry point. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "fs.h"
#include "pg.h"

int por_cli_main(int argc, char **argv);

int main(int argc, char **argv) {
  pg_options_from_env();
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

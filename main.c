#include "clipsorter.h"
#include "utils.h"

void check_for_updates(const char *current_version);

#define NAME "clipsorter"
#define VERSION "v1.0.1"

int main(int argc, char **argv) {
  printf("%s %s by sebii16\n\n", NAME, VERSION);

  if (create_default_config() < 0)
    return 1;

  config_t cfg = load_config();

  if (cfg.flags & FLAG_USE_CONHOST)
    relaunch_with_conhost(argc, argv);

  if (cfg.flags & FLAG_CHECK_FOR_UPDATES)
    check_for_updates(VERSION);

  start_sorting(&cfg);

  return 0;
}

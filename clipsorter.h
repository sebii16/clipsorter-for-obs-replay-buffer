#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

extern bool allow_colors;
#define COLOR_RED L"\033[31m"
#define COLOR_RESET L"\033[0m"
#define CONFIG_FILE ".\\clipsorter.ini"

typedef struct {
  char clip_folder[MAX_PATH];
  uint8_t flags;
} config_t;

#define FLAG_USE_CONHOST (1 << 0)
#define FLAG_CHECK_FOR_UPDATES (1 << 1)

int create_default_config(void);
config_t load_config(void);
void start_sorting(config_t *config);
void relaunch_with_conhost(int argc, char **argv);

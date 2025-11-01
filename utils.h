#pragma once
#include <stdbool.h>
#include <windows.h>
#include <stdint.h>

#define ITEM_TYPE_DIR 1
#define ITEM_TYPE_FILE 2

#define COLOR_RED L"\033[31m"
#define COLOR_RESET L"\033[0m"

extern bool allow_colors;

bool item_exists(const char *path, uint8_t type);
bool item_exists_w(const wchar_t *path, uint8_t type);
bool create_dir(wchar_t *path);
#define A2W(astr, wbuf) MultiByteToWideChar(CP_UTF8, 0, (astr), -1, (wbuf), _countof(wbuf))
#define W2A(wstr, abuf) WideCharToMultiByte(CP_UTF8, 0, (wstr), -1, (abuf), sizeof(abuf), NULL, NULL)
void print_error(const wchar_t *msg, ...);

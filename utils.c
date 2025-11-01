#include "utils.h"
#include <stdarg.h>
#include <stdio.h>

bool item_exists(const char *path, uint8_t type) {
  DWORD attr = GetFileAttributesA(path);
  if (type == ITEM_TYPE_DIR)
    return (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY));
  else if (type == ITEM_TYPE_FILE)
    return (attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_DIRECTORY));

  return false;
}

bool item_exists_w(const wchar_t *path, uint8_t type) {
  DWORD attr = GetFileAttributesW(path);
  if (type == ITEM_TYPE_DIR)
    return (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY));
  else if (type == ITEM_TYPE_FILE)
    return (attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_DIRECTORY));

  return false;
}

bool create_dir(wchar_t *path) {
  if (!CreateDirectoryW(path, NULL)) {
    DWORD err = GetLastError();
    if (err != 183) {
      return false;
    }
  }

  return true;
}

void print_error(const wchar_t *msg, ...) {
  va_list ap;
  va_start(ap, msg);

  fwprintf(stderr, L"%lserror%ls: ", allow_colors ? COLOR_RED : L"", allow_colors ? COLOR_RESET : L"");

  vfwprintf(stderr, msg, ap);

  fputwc(L'\n', stderr);

  va_end(ap);
}

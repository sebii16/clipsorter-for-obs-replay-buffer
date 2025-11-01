#include "utils.h"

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
#define _CRT_SECURE_NO_WARNINGS
#include "clipsorter.h"

#include <stdlib.h>
#include <Psapi.h>
#include <shellapi.h>
#include <ShlObj.h>

#ifndef _countof
#define _countof(arr) (sizeof(arr) / sizeof((arr)[0]))
#endif

#ifndef _TRUNCATE
#define _TRUNCATE ((size_t)-1)
#endif

static uint16_t move_delay = 300;
bool allow_colors = true;

static inline bool GetPrivateProfileBoolW(const wchar_t *section, const wchar_t *key, bool default_val, const wchar_t *config) {
  wchar_t buf[6];
  GetPrivateProfileStringW(section, key, default_val ? L"true" : L"false", buf, _countof(buf), config);

  if (_wcsicmp(buf, L"true") == 0 || wcscmp(buf, L"1") == 0)
    return true;

  if (_wcsicmp(buf, L"false") == 0 || wcscmp(buf, L"0") == 0)
    return false;

  return default_val;
}

static inline bool file_exists(const wchar_t *path) {
  DWORD attr = GetFileAttributesW(path);
  return (attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_DIRECTORY));
}

static inline bool dir_exists(const wchar_t *path) {
  DWORD attr = GetFileAttributesW(path);
  return (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY));
}

static wchar_t *get_clip_folder(void) {
  wchar_t obs_path[MAX_PATH];
  wchar_t user_ini[MAX_PATH];
  wchar_t profile[64];
  wchar_t basic_ini[MAX_PATH];
  wchar_t *rec_path = malloc(MAX_PATH * sizeof(wchar_t));
  if (!rec_path)
    return NULL;

  if (FAILED(SHGetFolderPathW(NULL, CSIDL_APPDATA, NULL, 0, obs_path))) {
    free(rec_path);
    return NULL;
  }

  wcsncat(obs_path, L"\\obs-studio", _countof(obs_path) - wcslen(obs_path) - 1);
  swprintf_s(user_ini, _countof(user_ini), L"%ls\\user.ini", obs_path);

  GetPrivateProfileStringW(L"BASIC", L"Profile", NULL, profile, _countof(profile), user_ini);
  if (!*profile) {
    free(rec_path);
    return NULL;
  }

  swprintf_s(basic_ini, _countof(basic_ini), L"%ls\\basic\\profiles\\%ls\\basic.ini", obs_path, profile);

  GetPrivateProfileStringW(L"AdvOut", L"RecFilePath", NULL, rec_path, MAX_PATH, basic_ini);

  for (size_t i = 0; i < wcslen(rec_path); ++i) {
    if (rec_path[i] == '/')
      rec_path[i] = '\\';
  }

  return rec_path;
}

int create_default_config(void) {
  if (file_exists(CONFIG_FILE))
    return 0;

  FILE *fp = _wfopen(CONFIG_FILE, L"w");
  if (!fp) {
    return -1;
  }

  wchar_t *clip_folder = get_clip_folder();

  if (fwprintf(fp, L"[Config]\nclip_folder=%ls\nuse_conhost=false\ncheck_for_updates=true", clip_folder ? clip_folder : L"") < 0) {
    PRINT_ERROR("Creating config file failed");
    return -1;
  }

  fclose(fp);

  if (!clip_folder) {
    PRINT_ERROR("Clip folder detection failed. Please set it manually in %ls. Exiting...", CONFIG_FILE);
    Sleep(2000);
    return -1;
  }

  free(clip_folder);

  wprintf(L"Default config using OBS's output path has been created. You can change all settings in %ls\n\n", CONFIG_FILE);

  return 1;
}

config_t load_config(void) {
  config_t cfg = {0};

  if (GetPrivateProfileBoolW(L"Config", L"use_conhost", false, CONFIG_FILE))
    cfg.flags |= FLAG_USE_CONHOST;
  if (GetPrivateProfileBoolW(L"Config", L"check_for_updates", true, CONFIG_FILE))
    cfg.flags |= FLAG_CHECK_FOR_UPDATES;
  GetPrivateProfileStringW(L"Config", L"clip_folder", NULL, cfg.clip_folder, _countof(cfg.clip_folder), CONFIG_FILE);

  return cfg;
}

static inline bool create_dir(wchar_t *path) {
  if (!CreateDirectoryW(path, NULL)) {
    DWORD err = GetLastError();
    if (err != 183) {
      return false;
    }
  }

  return true;
}

static int get_current_game(wchar_t *buf, DWORD buf_len) {
  if (!buf || buf_len == 0)
    return 0;

  HWND hwnd = GetForegroundWindow();
  if (!hwnd)
    goto error;

  DWORD pid = 0;
  GetWindowThreadProcessId(hwnd, &pid);
  if (!pid) {
    goto error;
  }

  HANDLE hProc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
  if (!hProc) {
    goto error;
  }

  wchar_t path[MAX_PATH];
  DWORD path_len = MAX_PATH;
  if (!QueryFullProcessImageNameW(hProc, 0, path, &path_len)) {
    CloseHandle(hProc);
    goto error;
  }
  CloseHandle(hProc);

  wchar_t *exe = wcsrchr(path, '\\');
  if (exe)
    exe++;
  else
    exe = path;

// helper macro
#define MATCH_NAME(s1, s2, name)      \
  if (_wcsicmp((s1), (L##s2)) == 0) { \
    game_name = L##name;              \
  }

  const wchar_t *game_name = NULL;

  switch (towupper(exe[0])) {
  case L'A':
    MATCH_NAME(exe, "ACU.exe", "Assassins Creed Unity");
    break;
  case L'F':
    MATCH_NAME(exe, "FortniteClient-Win64-Shipping.exe", "Fortnite");
    MATCH_NAME(exe, "FortniteClient-Win64-Shipping_EAC_EOS.exe", "Fortnite");
    MATCH_NAME(exe, "FortniteLauncher.exe", "Fortnite");
    MATCH_NAME(exe, "FC26_Trial.exe", "FC26");
    break;
  case L'G':
    MATCH_NAME(exe, "GTA5_Enhanced.exe", "GTA5");
    MATCH_NAME(exe, "GTAV.exe", "GTA5");
    break;
  case L'V':
    MATCH_NAME(exe, "VALORANT-Win64-Shipping.exe", "Valorant");
    break;
  }

#undef MATCH_NAME

  wchar_t *ext = wcsrchr(exe, L'.');
  if (ext && _wcsicmp(ext, L".exe") == 0)
    *ext = L'\0';

  if (!game_name) {
    game_name = exe;
  }

  size_t final_len = wcslen(game_name);
  if (final_len >= buf_len)
    final_len = buf_len - 1;
  memcpy(buf, game_name, final_len * sizeof(wchar_t));
  buf[final_len] = L'\0';
  return 1;

error:
  PRINT_ERROR("Failed getting game name");
  const wchar_t *fallback = L"unknown";
  size_t len_fallback = wcslen(fallback);
  if (len_fallback >= buf_len)
    len_fallback = buf_len - 1;
  memcpy(buf, fallback, len_fallback * sizeof(wchar_t));
  buf[len_fallback] = L'\0';
  return 0;
}

void start_sorting(config_t *config) {
  HANDLE hDir = CreateFileW(config->clip_folder,
                            FILE_LIST_DIRECTORY,
                            FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                            NULL,
                            OPEN_EXISTING,
                            FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OVERLAPPED,
                            NULL);

  if (hDir == INVALID_HANDLE_VALUE) {
    PRINT_ERROR("Failed to open %ls", config->clip_folder);
    Sleep(2000);
    return;
  }

  BYTE buffer[4096];
  DWORD bytes_returned;
  OVERLAPPED ovl = {0};
  ovl.hEvent = CreateEventW(NULL, FALSE, FALSE, NULL);
  if (!ovl.hEvent) {
    PRINT_ERROR("Critical error occurred");
    return;
  }

  wprintf(L"Watching %ls...\n\n", config->clip_folder);

  bool first_fail = true;

  while (1) {
    if (!ReadDirectoryChangesW(hDir, buffer, sizeof(buffer), FALSE, FILE_NOTIFY_CHANGE_FILE_NAME, &bytes_returned, &ovl, NULL)) {
      PRINT_ERROR("ReadDirectoryChangesW failed: %lu", GetLastError());
      Sleep(2000);
      break;
    }

    DWORD wait = WaitForSingleObject(ovl.hEvent, INFINITE);
    if (wait != WAIT_OBJECT_0) {
      PRINT_ERROR("WaitForSingleObject failed: %lu", GetLastError());
      Sleep(2000);
      break;
    }

    FILE_NOTIFY_INFORMATION *fni = (FILE_NOTIFY_INFORMATION *)buffer;
    while (1) {
      first_fail = true;
      if (fni->Action == FILE_ACTION_ADDED) {
        fni->FileName[fni->FileNameLength / sizeof(WCHAR)] = L'\0';
        wchar_t game[64];
        wchar_t dest[MAX_PATH];
        wchar_t src[MAX_PATH];

        get_current_game(game, _countof(game));

        swprintf_s(dest, MAX_PATH, L"%ls\\%ls\\", config->clip_folder, game);
        swprintf_s(src, MAX_PATH, L"%ls\\%ls", config->clip_folder, fni->FileName);

        if (!dir_exists(dest)) {
          if (!create_dir(dest)) {
            PRINT_ERROR("Failed creating %ls", dest);
          }
        }

        memcpy(dest + wcslen(dest), fni->FileName, (wcslen(fni->FileName) + 1) * sizeof(wchar_t));

      retry:
        Sleep(move_delay);

        if (MoveFileW(src, dest)) {
          wprintf(L"New clip: %ls\n", dest);
        } else {
          if (first_fail) {
            move_delay += 100;
            first_fail = false;
          }
          goto retry;
        }
      }

      if (fni->NextEntryOffset == 0)
        break;
      fni = (FILE_NOTIFY_INFORMATION *)((BYTE *)fni + fni->NextEntryOffset);
    }
  }

  CloseHandle(hDir);
  CloseHandle(ovl.hEvent);
}

void relaunch_with_conhost(int argc, char **argv) {
  for (int i = 1; i < argc; ++i) {
    if (strcmp(argv[i], "--ch") == 0) {
      allow_colors = false;
      return;
    }
  }

  const char *flag = "--ch";

  char argv_joined[512];

  char *p = argv_joined;

  for (int i = 0; i < argc; ++i) {
    size_t n = strlen(argv[i]);
    if ((p - argv_joined) + n + 2 >= sizeof(argv_joined))
      break;
    memcpy(p, argv[i], n);
    p += n;
    *p++ = ' ';
  }

  strncpy(p, flag, sizeof(argv_joined) - (p - argv_joined) - 1);
  argv_joined[sizeof(argv_joined) - 1] = '\0';

  printf("Relaunching: %s\n", argv_joined);
  fflush(stdout);

  ShellExecuteA(NULL, "open", "conhost.exe", argv_joined, NULL, SW_SHOWNORMAL);
  exit(0);
}

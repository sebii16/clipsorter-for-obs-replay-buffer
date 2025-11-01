#include <windows.h>
#include <winhttp.h>
#include <string>
#include <stdio.h>

static std::string http_get(const std::wstring &host, const std::wstring &path) {
    std::string result;
    HINTERNET hSession = WinHttpOpen(L"clipsorter-updater/1.0",
                                     WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                     WINHTTP_NO_PROXY_NAME,
                                     WINHTTP_NO_PROXY_BYPASS, 0);
    if (!hSession) return {};

    HINTERNET hConnect = WinHttpConnect(hSession, host.c_str(),
                                        INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (!hConnect) {
        WinHttpCloseHandle(hSession);
        return {};
    }

    HINTERNET hRequest = WinHttpOpenRequest(hConnect, L"GET", path.c_str(),
                                            NULL, WINHTTP_NO_REFERER,
                                            WINHTTP_DEFAULT_ACCEPT_TYPES,
                                            WINHTTP_FLAG_SECURE);

    BOOL ok = WinHttpSendRequest(hRequest, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
                                 WINHTTP_NO_REQUEST_DATA, 0, 0, 0);
    if (ok) ok = WinHttpReceiveResponse(hRequest, NULL);

    if (ok) {
        DWORD dwSize = 0, dwDownloaded = 0;
        char buffer[4096];
        do {
            dwSize = 0;
            if (!WinHttpQueryDataAvailable(hRequest, &dwSize))
                break;
            if (!WinHttpReadData(hRequest, buffer, dwSize, &dwDownloaded))
                break;
            result.append(buffer, dwDownloaded);
        } while (dwSize > 0);
    }

    WinHttpCloseHandle(hRequest);
    WinHttpCloseHandle(hConnect);
    WinHttpCloseHandle(hSession);
    return result;
}

static std::string extract_tag_name(const std::string &json) {
    size_t pos = json.find("\"tag_name\"");
    if (pos == std::string::npos) return {};
    size_t start = json.find('"', pos + 10);
    size_t end = json.find('"', start + 1);
    if (start == std::string::npos || end == std::string::npos) return {};
    return json.substr(start + 1, end - start - 1);
}

extern "C" void check_for_updates(const char *current_version) {
  printf("Checking for updates...\n");
    std::string json = http_get(L"api.github.com",
        L"/repos/sebii16/clipsorter-for-obs-replay-buffer/releases/latest");

    if (json.empty()) return;

    std::string latest = extract_tag_name(json);

    if (!latest.empty() && latest != current_version) {
      printf("Update available here: https://github.com/sebii16/clipsorter-for-obs-replay-buffer/releases/tag/%s\n\n", latest.c_str());
      return;
    }

    puts("No updates available\n");
}


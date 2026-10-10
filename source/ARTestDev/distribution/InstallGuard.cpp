#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <msi.h>
#include <msiquery.h>
#include <cwchar>

namespace {
UINT reject(MSIHANDLE session, const wchar_t* message) {
    const MSIHANDLE record = MsiCreateRecord(0);
    if (record) {
        MsiRecordSetStringW(record, 0, message);
        MsiProcessMessage(session, INSTALLMESSAGE_ERROR, record);
        MsiCloseHandle(record);
    }
    return ERROR_INSTALL_FAILURE;
}
}

// Immediate, read-only custom action. Windows Installer owns all mutations/rollback.
extern "C" __declspec(dllexport) UINT __stdcall CheckDestination(MSIHANDLE session) {
    wchar_t path[32768]{};
    DWORD size = ARRAYSIZE(path);
    if (MsiGetPropertyW(session, L"SDKROOT", path, &size) != ERROR_SUCCESS || size < 4 ||
        path[1] != L':' || path[2] != L'\\')
        return reject(session, L"Choose an absolute local drive and folder for the SDK.");
    for (DWORD i = 3; i <= size; ++i) {
        if (path[i] != L'\\' && path[i] != 0) continue;
        const wchar_t saved = path[i]; path[i] = 0;
        const DWORD attributes = GetFileAttributesW(path);
        path[i] = saved;
        if (attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_REPARSE_POINT))
            return reject(session, L"The SDK destination must not contain reparse points. Choose another folder.");
    }
    wchar_t installed[64]{}; DWORD installedSize = ARRAYSIZE(installed);
    MsiGetPropertyW(session, L"Installed", installed, &installedSize);
    if (installedSize) return ERROR_SUCCESS;
    if (size + 2 >= ARRAYSIZE(path)) return reject(session, L"SDK destination is too long.");
    if (path[size - 1] != L'\\') path[size++] = L'\\';
    path[size++] = L'*'; path[size] = 0;
    WIN32_FIND_DATAW entry{};
    const HANDLE find = FindFirstFileW(path, &entry);
    if (find == INVALID_HANDLE_VALUE) {
        const DWORD error = GetLastError();
        return error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND ? ERROR_SUCCESS :
            reject(session, L"Cannot inspect the SDK destination. Choose an accessible folder.");
    }
    bool occupied = false;
    do {
        if (wcscmp(entry.cFileName, L".") && wcscmp(entry.cFileName, L"..")) { occupied = true; break; }
    } while (FindNextFileW(find, &entry));
    FindClose(find);
    return occupied ? reject(session, L"The SDK folder is not empty. Preserve existing files and choose a new destination.") : ERROR_SUCCESS;
}

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <fstream>
#include <filesystem>
#include <string>
int wmain(int argc, wchar_t **argv) {
    if (argc != 4) return 2;
    if (std::wstring(argv[1]) == L"environment") {
        wchar_t value[64]{};
        GetEnvironmentVariableW(L"MSBUILD_TELEMETRY_OPTOUT", value, 64);
        if (std::wstring(value) != argv[2]) return 5;
        return GetEnvironmentVariableW(L"ARTESTDEV_ENV_PROBE", value, 64) && std::wstring(value) == argv[3] ? 0 : 6;
    }
    if (std::wstring(argv[1]) == L"child") {
        Sleep(3000);
        std::ofstream(std::filesystem::path(argv[3])) << "late writer";
        return 0;
    }
    std::wstring command = L"\"" + std::wstring(argv[2]) + L"\" child unused \"" + argv[3] + L"\"";
    STARTUPINFOW startup{}; startup.cb = sizeof(startup); PROCESS_INFORMATION child{};
    if (!CreateProcessW(argv[2], command.data(), nullptr, nullptr, FALSE, DETACHED_PROCESS, nullptr, nullptr, &startup, &child)) return 3;
    CloseHandle(child.hThread); CloseHandle(child.hProcess);
    if (std::wstring(argv[1]) == L"mixed") {
        const auto other = std::filesystem::path(argv[2]).parent_path() / L"foreign" / L"vctip.exe";
        command = L"\"" + other.wstring() + L"\" child unused \"" + argv[3] + L"\"";
        if (!CreateProcessW(other.c_str(), command.data(), nullptr, nullptr, FALSE, DETACHED_PROCESS, nullptr, nullptr, &startup, &child)) return 4;
        CloseHandle(child.hThread); CloseHandle(child.hProcess);
    }
    return std::wstring(argv[1]) == L"failed-root" ? 17 : 0;
}

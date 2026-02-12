#include <windows.h>
#include <tlhelp32.h>

#include <algorithm>
#include <cctype>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

    constexpr int kHotkeyId = 1;
    constexpr wchar_t kTargetProcess[] = L"GTA5.exe";
    constexpr wchar_t kMutexName[] = L"Global\\GTA5FastKillerSingleton";

    struct HotkeySpec {
        UINT modifiers = MOD_CONTROL | MOD_ALT;
        UINT vk = 'K';
        std::string display = "CTRL+ALT+K";
    };

    std::string to_upper(std::string value) {
        std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
            return static_cast<char>(std::toupper(c));
            });
        return value;
    }

    bool parse_vk(const std::string& token, UINT& out_vk) {
        if (token.size() == 1 && std::isalnum(static_cast<unsigned char>(token[0]))) {
            out_vk = static_cast<UINT>(std::toupper(static_cast<unsigned char>(token[0])));
            return true;
        }

        if (token.size() >= 2 && token[0] == 'F') {
            int fn = std::stoi(token.substr(1));
            if (fn >= 1 && fn <= 24) {
                out_vk = VK_F1 + (fn - 1);
                return true;
            }
        }

        return false;
    }

    bool parse_hotkey(const std::string& raw, HotkeySpec& out) {
        std::stringstream ss(raw);
        std::string part;
        UINT modifiers = 0;
        UINT vk = 0;

        while (std::getline(ss, part, '+')) {
            part = to_upper(part);
            if (part == "CTRL" || part == "CONTROL") {
                modifiers |= MOD_CONTROL;
                continue;
            }
            if (part == "ALT") {
                modifiers |= MOD_ALT;
                continue;
            }
            if (part == "SHIFT") {
                modifiers |= MOD_SHIFT;
                continue;
            }

            UINT parsed_vk = 0;
            if (!parse_vk(part, parsed_vk)) {
                return false;
            }
            if (vk != 0) {
                return false;
            }
            vk = parsed_vk;
        }

        if (modifiers == 0 || vk == 0) {
            return false;
        }

        out.modifiers = modifiers;
        out.vk = vk;
        out.display = to_upper(raw);
        return true;
    }

    bool kill_gta5_processes() {
        HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snapshot == INVALID_HANDLE_VALUE) {
            return false;
        }

        PROCESSENTRY32W entry{};
        entry.dwSize = sizeof(PROCESSENTRY32W);

        bool killed_any = false;
        if (Process32FirstW(snapshot, &entry)) {
            do {
                if (_wcsicmp(entry.szExeFile, kTargetProcess) != 0) {
                    continue;
                }

                HANDLE process = OpenProcess(PROCESS_TERMINATE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, entry.th32ProcessID);
                if (!process) {
                    continue;
                }

                if (TerminateProcess(process, 1) != FALSE) {
                    killed_any = true;
                }
                CloseHandle(process);
            } while (Process32NextW(snapshot, &entry));
        }

        CloseHandle(snapshot);
        return killed_any;
    }

    void show_usage() {
        std::cout << "GTA5 Fast Killer (background mode)\n"
            << "Usage:\n"
            << "  gta5_fast_killer.exe [--hotkey=CTRL+ALT+K] [--kill-now]\n\n"
            << "Examples:\n"
            << "  gta5_fast_killer.exe\n"
            << "  gta5_fast_killer.exe --hotkey=CTRL+SHIFT+F10\n"
            << "  gta5_fast_killer.exe --kill-now\n";
    }

}  // namespace

int main(int argc, char* argv[]) {
    HotkeySpec hotkey;
    bool kill_now = false;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "-h" || arg == "--help") {
            show_usage();
            return 0;
        }
        if (arg == "--kill-now") {
            kill_now = true;
            continue;
        }
        if (arg.rfind("--hotkey=", 0) == 0) {
            std::string spec = arg.substr(std::string("--hotkey=").size());
            if (!parse_hotkey(spec, hotkey)) {
                std::cerr << "Invalid hotkey format: " << spec << "\n";
                std::cerr << "Expected: MOD+MOD+KEY (example: CTRL+ALT+K).\n";
                return 1;
            }
            continue;
        }

        std::cerr << "Unknown argument: " << arg << "\n";
        show_usage();
        return 1;
    }

    if (kill_now) {
        bool killed = kill_gta5_processes();
        std::cout << (killed ? "GTA5.exe terminated.\n" : "GTA5.exe is not running or access denied.\n");
        return 0;
    }

    HANDLE single_instance = CreateMutexW(nullptr, FALSE, kMutexName);
    if (!single_instance || GetLastError() == ERROR_ALREADY_EXISTS) {
        std::cerr << "Already running in background.\n";
        if (single_instance) {
            CloseHandle(single_instance);
        }
        return 1;
    }

    if (!RegisterHotKey(nullptr, kHotkeyId, hotkey.modifiers, hotkey.vk)) {
        std::cerr << "Failed to register hotkey: " << hotkey.display << "\n";
        std::cerr << "Try another bind (it may already be used by another app).\n";
        CloseHandle(single_instance);
        return 1;
    }

    std::cout << "Running in background. Hotkey: " << hotkey.display << "\n";
    std::cout << "Press Ctrl+C in this console or terminate process to stop.\n";

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (msg.message == WM_HOTKEY && msg.wParam == kHotkeyId) {
            kill_gta5_processes();
        }
    }

    UnregisterHotKey(nullptr, kHotkeyId);
    CloseHandle(single_instance);
    return 0;
}
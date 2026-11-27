#include <windows.h>
#include <iostream>
#include <string_view>

bool send_key(WORD key, bool up, bool scan) {
    INPUT input{};
    input.type = INPUT_KEYBOARD;
    if (scan) {
        input.ki.wScan = static_cast<WORD>(MapVirtualKeyW(key, MAPVK_VK_TO_VSC));
        if (!input.ki.wScan) return false;
        input.ki.dwFlags = KEYEVENTF_SCANCODE;
    } else {
        input.ki.wVk = key;
    }
    if (up) input.ki.dwFlags |= KEYEVENTF_KEYUP;
    return SendInput(1, &input, sizeof(input)) == 1;
}

int main(int argc, char** argv) {
    if (argc < 2 || argc > 4 || std::string_view(argv[1]) != "--toggle") {
        std::cout << "Usage: discord-poc --toggle [--scan] [--default]\n"
                     "Configure Discord Toggle Deafen as Ctrl+Shift+F10.\n"
                     "Warning: toggles the existing state, including unmuting.\n";
        return 1;
    }
    bool scan = false, use_default = false;
    for (int i = 2; i < argc; ++i) {
        const std::string_view arg(argv[i]);
        if (arg == "--scan") scan = true;
        else if (arg == "--default") use_default = true;
        else { std::cerr << "Unknown option: " << arg << '\n'; return 1; }
    }
    std::cout << "Toggling in 5 seconds. Release all keys first." << std::endl;
    Sleep(5000);
    const WORD keys[] = {VK_LCONTROL, VK_LSHIFT, static_cast<WORD>(use_default ? 'D' : VK_F10)};
    for (WORD key : keys) {
        if (GetAsyncKeyState(key) & 0x8000) {
            std::cerr << "A shortcut key is already held. Aborting.\n";
            return 1;
        }
    }
    int pressed = 0;
    for (WORD key : keys) {
        if (!send_key(key, false, scan)) break;
        ++pressed;
        Sleep(100);
    }
    bool ok = pressed == 3;
    while (pressed > 0) {
        --pressed;
        if (!send_key(keys[pressed], true, scan)) ok = false;
        Sleep(100);
    }
    std::cout << (ok ? "Input sent. Verify Discord manually." : "Input failed.")
              << " Mode: " << (scan ? "scan code" : "virtual key") << '\n';
    return ok ? 0 : 1;
}

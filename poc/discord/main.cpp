#include <windows.h>
#include <iostream>
#include <string_view>

int main(int argc, char** argv) {
    if (argc != 2 || std::string_view(argv[1]) != "--toggle") {
        std::cout << "Usage: discord-poc --toggle\n"
                     "Configure Discord Toggle Deafen as Ctrl+Shift+F10 first.\n"
                     "Warning: toggles the existing state, including unmuting.\n";
        return 1;
    }
    std::cout << "Toggling in 5 seconds. Switch to Rocket League now." << std::endl;
    Sleep(5000);
    INPUT inputs[6]{};
    const WORD keys[] = {VK_CONTROL, VK_SHIFT, VK_F10, VK_F10, VK_SHIFT, VK_CONTROL};
    for (int i = 0; i < 6; ++i) {
        inputs[i].type = INPUT_KEYBOARD;
        inputs[i].ki.wVk = keys[i];
        if (i >= 3) inputs[i].ki.dwFlags = KEYEVENTF_KEYUP;
    }
    const auto sent = SendInput(6, inputs, sizeof(INPUT));
    std::cout << "Injected " << sent << "/6 events. Verify Discord manually.\n";
    return sent == 6 ? 0 : 1;
}

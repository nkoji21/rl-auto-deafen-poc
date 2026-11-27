#include <windows.h>
#include <UIAutomation.h>
#include <wrl/client.h>
#include <iostream>
#include <string>
#include <algorithm>
#include <cwctype>
using Microsoft::WRL::ComPtr;

std::string utf8(const std::wstring& s) {
    if (s.empty()) return {};
    int n = WideCharToMultiByte(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0, nullptr, nullptr);
    if (n <= 0) return "[conversion failed]";
    std::string out(n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), out.data(), n, nullptr, nullptr);
    return out;
}

std::wstring name_of(IUIAutomationElement* e) {
    BSTR value = nullptr;
    e->get_CurrentName(&value);
    std::wstring s = value ? value : L"";
    SysFreeString(value);
    return s;
}
void dump(IUIAutomationElement* e, IUIAutomationTreeWalker* walker, int depth, int& budget) {
    if (!e || depth > 100 || budget-- <= 0) return;
    CONTROLTYPEID type = 0;
    e->get_CurrentControlType(&type);
    auto name = name_of(e);
    auto lower = name;
    std::transform(lower.begin(), lower.end(), lower.begin(), [](wchar_t ch) { return static_cast<wchar_t>(std::towlower(ch)); });
    if (type == UIA_ButtonControlTypeId || type == UIA_CheckBoxControlTypeId ||
        type == UIA_MenuItemControlTypeId || lower.find(L"mute") != std::wstring::npos ||
        lower.find(L"deafen") != std::wstring::npos || lower.find(L"settings") != std::wstring::npos ||
        name.find(L"\u30df\u30e5\u30fc\u30c8") != std::wstring::npos || name.find(L"\u8a2d\u5b9a") != std::wstring::npos) {
        ComPtr<IUIAutomationTogglePattern> toggle;
        ComPtr<IUIAutomationInvokePattern> invoke;
        e->GetCurrentPatternAs(UIA_TogglePatternId, IID_PPV_ARGS(toggle.GetAddressOf()));
        e->GetCurrentPatternAs(UIA_InvokePatternId, IID_PPV_ARGS(invoke.GetAddressOf()));
        std::cout << std::string(depth, ' ') << utf8(name) << " type=" << type
                   << " invoke=" << bool(invoke) << " toggle=" << bool(toggle);
        if (toggle) {
            ToggleState state{};
            if (SUCCEEDED(toggle->get_CurrentToggleState(&state))) std::cout << " state=" << state;
        }
        std::cout << '\n';
    }
    ComPtr<IUIAutomationElement> child;
    walker->GetFirstChildElement(e, child.GetAddressOf());
    while (child && budget > 0) {
        dump(child.Get(), walker, depth+1, budget);
        ComPtr<IUIAutomationElement> next;
        walker->GetNextSiblingElement(child.Get(), next.GetAddressOf());
        child = next;
    }
}
int run() {
    ComPtr<IUIAutomation> uia;
    if (FAILED(CoCreateInstance(CLSID_CUIAutomation, nullptr, CLSCTX_INPROC_SERVER,
                                IID_PPV_ARGS(uia.GetAddressOf())))) return 1;
    ComPtr<IUIAutomationElement> root;
    ComPtr<IUIAutomationTreeWalker> walker;
    if (FAILED(uia->GetRootElement(root.GetAddressOf())) ||
        FAILED(uia->get_RawViewWalker(walker.GetAddressOf()))) return 1;
    ComPtr<IUIAutomationElement> window;
    walker->GetFirstChildElement(root.Get(), window.GetAddressOf());
    bool found = false;
    while (window) {
        auto name = name_of(window.Get());
        if (name.find(L"Discord") != std::wstring::npos) {
            found = true;
            std::cout << "Window: " << utf8(name) << '\n';
            int budget = 20000;
            dump(window.Get(), walker.Get(), 0, budget);
            std::cout << "Visited: " << 20000 - budget << " elements (limit 20000)\n";
        }
        ComPtr<IUIAutomationElement> next;
        walker->GetNextSiblingElement(window.Get(), next.GetAddressOf());
        window = next;
    }
    if (!found) std::cout << "No Discord window title found.\n";
    return found ? 0 : 2;
}
int main() {
    SetConsoleOutputCP(CP_UTF8);
    std::cout << "UIA diagnostic v3\n";
    if (FAILED(CoInitializeEx(nullptr, COINIT_MULTITHREADED))) return 1;
    int result = run();
    CoUninitialize();
    return result;
}

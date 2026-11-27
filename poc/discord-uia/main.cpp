#include <windows.h>
#include <UIAutomation.h>
#include <wrl/client.h>
#include <iostream>
#include <string>
using Microsoft::WRL::ComPtr;

std::wstring name_of(IUIAutomationElement* e) {
    BSTR value = nullptr;
    e->get_CurrentName(&value);
    std::wstring s = value ? value : L"";
    SysFreeString(value);
    return s;
}
void dump(IUIAutomationElement* e, IUIAutomationTreeWalker* walker, int depth, int& budget) {
    if (!e || depth > 35 || budget-- <= 0) return;
    CONTROLTYPEID type = 0;
    e->get_CurrentControlType(&type);
    if (type == UIA_ButtonControlTypeId || type == UIA_CheckBoxControlTypeId ||
        type == UIA_MenuItemControlTypeId) {
        ComPtr<IUIAutomationTogglePattern> toggle;
        ComPtr<IUIAutomationInvokePattern> invoke;
        e->GetCurrentPatternAs(UIA_TogglePatternId, IID_PPV_ARGS(toggle.GetAddressOf()));
        e->GetCurrentPatternAs(UIA_InvokePatternId, IID_PPV_ARGS(invoke.GetAddressOf()));
        std::wcout << std::wstring(depth, L' ') << name_of(e)
                   << L" invoke=" << bool(invoke) << L" toggle=" << bool(toggle);
        if (toggle) {
            ToggleState state{};
            if (SUCCEEDED(toggle->get_CurrentToggleState(&state))) std::wcout << L" state=" << state;
        }
        std::wcout << L'\n';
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
        FAILED(uia->get_ControlViewWalker(walker.GetAddressOf()))) return 1;
    ComPtr<IUIAutomationElement> window;
    walker->GetFirstChildElement(root.Get(), window.GetAddressOf());
    bool found = false;
    while (window) {
        auto name = name_of(window.Get());
        if (name.find(L"Discord") != std::wstring::npos) {
            found = true;
            std::wcout << L"Window: " << name << L'\n';
            int budget = 4000;
            dump(window.Get(), walker.Get(), 0, budget);
        }
        ComPtr<IUIAutomationElement> next;
        walker->GetNextSiblingElement(window.Get(), next.GetAddressOf());
        window = next;
    }
    if (!found) std::wcout << L"No Discord window title found.\n";
    return found ? 0 : 2;
}
int main() {
    if (FAILED(CoInitializeEx(nullptr, COINIT_MULTITHREADED))) return 1;
    int result = run();
    CoUninitialize();
    return result;
}

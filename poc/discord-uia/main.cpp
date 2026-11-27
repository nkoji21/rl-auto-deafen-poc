#include <windows.h>
#include <UIAutomation.h>
#include <wrl/client.h>
#include <iostream>
#include <string>
#include <string_view>
using Microsoft::WRL::ComPtr;

bool is_discord(IUIAutomationElement* e) {
    int pid = 0;
    if (FAILED(e->get_CurrentProcessId(&pid))) return false;
    HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!process) return false;
    wchar_t path[32768]{};
    DWORD size = 32768;
    bool ok = QueryFullProcessImageNameW(process, 0, path, &size);
    CloseHandle(process);
    if (!ok) return false;
    std::wstring p(path, size);
    return _wcsicmp(p.substr(p.find_last_of(L"\\/") + 1).c_str(), L"Discord.exe") == 0;
}
int run(std::string_view action) {
    ComPtr<IUIAutomation> uia;
    if (FAILED(CoCreateInstance(CLSID_CUIAutomation, nullptr, CLSCTX_INPROC_SERVER,
                                IID_PPV_ARGS(uia.GetAddressOf())))) return 1;
    ComPtr<IUIAutomationElement> root;
    ComPtr<IUIAutomationTreeWalker> walker;
    if (FAILED(uia->GetRootElement(root.GetAddressOf())) ||
        FAILED(uia->get_RawViewWalker(walker.GetAddressOf()))) return 1;
    VARIANT name{};
    name.vt = VT_BSTR;
    name.bstrVal = SysAllocString(L"Deafen");
    ComPtr<IUIAutomationCondition> condition;
    HRESULT hr = uia->CreatePropertyCondition(UIA_NamePropertyId, name, condition.GetAddressOf());
    VariantClear(&name);
    if (FAILED(hr)) return 1;
    ComPtr<IUIAutomationElement> window;
    walker->GetFirstChildElement(root.Get(), window.GetAddressOf());
    ComPtr<IUIAutomationTogglePattern> target;
    int count = 0;
    while (window) {
        if (is_discord(window.Get())) {
            ComPtr<IUIAutomationElementArray> matches;
            if (SUCCEEDED(window->FindAll(TreeScope_Descendants, condition.Get(), matches.GetAddressOf())) && matches) {
                int length = 0;
                matches->get_Length(&length);
                for (int i = 0; i < length; ++i) {
                    ComPtr<IUIAutomationElement> e;
                    matches->GetElement(i, e.GetAddressOf());
                    if (!e) continue;
                    ComPtr<IUIAutomationTogglePattern> t;
                    if (SUCCEEDED(e->GetCurrentPatternAs(UIA_TogglePatternId, IID_PPV_ARGS(t.GetAddressOf()))) && t) {
                        target = t;
                        ++count;
                    }
                }
            }
        }
        ComPtr<IUIAutomationElement> next;
        walker->GetNextSiblingElement(window.Get(), next.GetAddressOf());
        window = next;
    }
    if (count != 1) {
        std::cerr << "Expected one Deafen toggle, found " << count << ". No changes made.\n";
        return 2;
    }
    ToggleState state{};
    if (FAILED(target->get_CurrentToggleState(&state)) || state == ToggleState_Indeterminate) return 3;
    std::cout << "Before: " << (state == ToggleState_On ? "deafened" : "undeafened") << std::endl;
    if (action == "--status") return 0;
    bool desired = action == "--deafen";
    if ((state == ToggleState_On) == desired) {
        std::cout << "Already in desired state. No changes made.\n";
        return 0;
    }
    if (FAILED(target->Toggle())) {
        std::cerr << "Toggle failed.\n";
        return 4;
    }
    for (int i = 0; i < 20; ++i) {
        Sleep(100);
        if (SUCCEEDED(target->get_CurrentToggleState(&state)) && state == (desired ? ToggleState_On : ToggleState_Off)) {
            std::cout << "After: " << (desired ? "deafened" : "undeafened") << '\n';
            return 0;
        }
    }
    std::cerr << "Toggle requested, but desired state not verified.\n";
    return 5;
}
int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "Usage: discord-uia-poc --status | --deafen | --undeafen\n";
        return 1;
    }
    std::string_view action(argv[1]);
    if (action != "--status" && action != "--deafen" && action != "--undeafen") return 1;
    if (FAILED(CoInitializeEx(nullptr, COINIT_MULTITHREADED))) return 1;
    int result = run(action);
    CoUninitialize();
    return result;
}

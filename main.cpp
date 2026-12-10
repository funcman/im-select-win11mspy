
#define UNICODE

#include <UIAutomation.h>
#include <WinUser.h>
#include <Windows.h>
#include <comdef.h>
#include <comip.h>

#include <algorithm>
#include <cctype>
#include <iostream>
#include <locale>
#include <regex>
#include <string>
#include <vector>

using namespace std;

typedef _com_ptr_t<_com_IIID<IUIAutomation, &__uuidof(IUIAutomation)>>
    IUIAutomationPtr;
typedef _com_ptr_t<_com_IIID<IUIAutomationElement,
                             &__uuidof(IUIAutomationElement)>>
    IUIAutomationElementPtr;
typedef _com_ptr_t<_com_IIID<IUIAutomationCondition,
                             &__uuidof(IUIAutomationCondition)>>
    IUIAutomationConditionPtr;
typedef _com_ptr_t<_com_IIID<IUIAutomationElementArray,
                             &__uuidof(IUIAutomationElementArray)>>
    IUIAutomationElementArrayPtr;
typedef _com_ptr_t<_com_IIID<IUIAutomationInvokePattern,
                             &__uuidof(IUIAutomationInvokePattern)>>
    IUIAutomationInvokePatternPtr;

struct CliOptions {
    wstring mode;
    wstring switch_keys;
    wstring taskbar_name;
    wstring ime_capture_re;
    wregex ime_capture;
};

struct ImeButton {
    wstring current_mode;
    IUIAutomationElementPtr pElement;
};

wstring GetElementName(IUIAutomationElementPtr pElement) {
    _bstr_t name;
    pElement->get_CurrentName(name.GetAddress());
    if (name.length() > 0) {
        return wstring((const wchar_t*)name);
    } else {
        return L"";
    }
}

vector<wstring> SplitString(const wstring& str, const wstring& delim) {
    vector<string> result;
    wregex re(delim);
    wsregex_token_iterator first{str.begin(), str.end(), re, -1}, last;
    return {first, last};
}

SHORT VkFromText(const wstring& text) {
    if (text == L"shift") {
        return VK_SHIFT;
    }
    if (text == L"ctrl") {
        return VK_CONTROL;
    }
    if (text == L"alt") {
        return VK_MENU;
    }
    if (text == L"win") {
        return VK_LWIN;
    }
    if (text == L"space") {
        return VK_SPACE;
    }
    return 0;
}

vector<INPUT> GetInputFromString(wstring str) {
    vector<INPUT> result;
    transform(str.begin(), str.end(), str.begin(), ::tolower);
    auto keys = SplitString(str, L"\\+");
    transform(keys.begin(), keys.end(), back_insert_iterator(result),
              [](const wstring& key) {
                  INPUT input = {0};
                  input.type = INPUT_KEYBOARD;
                  input.ki.wVk = VkFromText(key);
                  return input;
              });
    transform(keys.rbegin(), keys.rend(), back_insert_iterator(result),
              [](const wstring& key) {
                  INPUT input = {0};
                  input.type = INPUT_KEYBOARD;
                  input.ki.wVk = VkFromText(key);
                  input.ki.dwFlags = KEYEVENTF_KEYUP;
                  return input;
              });
    return result;
}

ImeButton GetImeButton(const CliOptions& options) {
    IUIAutomationPtr pAutomation;
    IUIAutomationElementPtr pDesktop;
    IUIAutomationElementPtr pTaskBar;
    IUIAutomationConditionPtr pCondition;

    auto hr = pAutomation.CreateInstance(CLSID_CUIAutomation);

    pAutomation->GetRootElement(&pDesktop);

    pAutomation->CreatePropertyCondition(
        UIA_NamePropertyId, _variant_t(options.taskbar_name.c_str()),
        &pCondition);

    hr = pDesktop->FindFirst(TreeScope_Children, pCondition, &pTaskBar);

    pAutomation->CreatePropertyCondition(
        UIA_ControlTypePropertyId, _variant_t(UIA_ButtonControlTypeId),
        &pCondition);

    IUIAutomationElementArrayPtr arrButtons;
    pTaskBar->FindAll(TreeScope_Descendants, pCondition, &arrButtons);

    int length = 0;
    arrButtons->get_Length(&length);
    for (int i = 0; i < length; i++) {
        IUIAutomationElementPtr pButton;
        arrButtons->GetElement(i, &pButton);
        auto name = GetElementName(pButton);

        wsmatch match;
        if (regex_search(name, match, options.ime_capture)) {
            return {match[1], pButton};
        }
    }
    return {L"", nullptr};
}

CliOptions ChineseOptions() {
    CliOptions options;
    options.taskbar_name = L"任务栏";
    options.ime_capture_re =
        L"(?:托盘输入指示器|任务栏输入指示)\\s+(\\w+)";
    options.switch_keys = L"shift";
    return options;
}

CliOptions ParseOptions(int argc, wchar_t* argv[]) {
    CliOptions options = ChineseOptions();
    if (argc > 1) {
        options.mode = argv[1];
    }
    if (options.ime_capture_re.length() > 0) {
        options.ime_capture = wregex(options.ime_capture_re);
    }
    return options;
}

int wmain(int argc, wchar_t* argv[]) {
    std::ios::sync_with_stdio(false);
    std::locale::global(std::locale(""));

    auto options = ParseOptions(argc, argv);
    if (!options.mode.empty()) {
        if (options.mode == L"ZH") {
            options.mode = L"中文模式";
        } else {
            options.mode = L"英文模式";
        }
    }

    CoInitialize(NULL);

    ImeButton ime_button;

    try {
        ime_button = GetImeButton(options);
    } catch (_com_error& e) {
        wcerr << L"Error: " << e.ErrorMessage() << endl;
        return 1;
    }

    if (!ime_button.pElement) {
        wcerr << L"Error: Could not find IME button. Make sure the taskbar name and IME capture regex are correct." << endl;
        return 1;
    }

    if (options.mode.empty()) {
        if (ime_button.current_mode == L"中文模式") {
            wcout << L"ZH" << endl;
        } else {
            wcout << L"NON-ZH" << endl;
        }
    } else {
        if (options.mode != ime_button.current_mode) {
            auto input = GetInputFromString(options.switch_keys);
            SendInput((UINT)input.size(), input.data(), sizeof(input[0]));
        }
    }

    CoUninitialize();
    return 0;
}

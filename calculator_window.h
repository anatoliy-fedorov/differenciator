#pragma once
#include <iterator>
#include "calculator.h"

namespace calculator {

constexpr int edit_id = 100;
constexpr int first_key = 200;
constexpr int equals_id = first_key + 19;
constexpr int zero_id = equals_id + 1;
constexpr int decimal_id = zero_id + 1;
constexpr const wchar_t* keys[] = {
    L"C", L"(", L")", L"⌫",
    L"ln", L"^", L"/", L"*",
    L"7", L"8", L"9", L"-",
    L"4", L"5", L"6", L"+",
    L"1", L"2", L"3", L"=",
    L"0", L"."
};

LRESULT CALLBACK window_proc(HWND window, UINT message, WPARAM w, LPARAM l) {
    static HWND edit, result;
    static HFONT font;
    switch (message) {
        case WM_CREATE: {
            font = CreateFontW(-22, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                               DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
            auto control = [&](const wchar_t* type, const wchar_t* label, DWORD style,
                               int id, int x, int y, int width, int height) {
                HWND child = CreateWindowW(type, label, WS_CHILD | WS_VISIBLE | style,
                    x, y, width, height, window, reinterpret_cast<HMENU>((INT_PTR)id),
                    GetModuleHandleW(nullptr), nullptr);
                SendMessageW(child, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
                return child;
            };
            edit = control(L"EDIT", L"", WS_BORDER | ES_RIGHT | ES_AUTOHSCROLL,
                           edit_id, 16, 16, 314, 36);
            SendMessageW(edit, EM_SETLIMITTEXT, input_limit, 0);
            result = control(L"STATIC", L"", SS_RIGHT, 0, 16, 62, 314, 32);
            for (int i = 0; i < (int)std::size(keys); ++i) {
                int id = first_key + i;
                bool equals = id == equals_id;
                int column = id == decimal_id ? 2 : i % 4;
                control(L"BUTTON", keys[i], equals ? BS_DEFPUSHBUTTON : BS_PUSHBUTTON,
                        id, 16 + 80 * column, 102 + 58 * (i / 4),
                        id == zero_id ? 154 : 74, equals ? 110 : 52);
            }
            return 0;
        }
        case WM_SETFOCUS:
            SetFocus(edit);
            return 0;
        case WM_COMMAND: {
            int id = LOWORD(w);
            if (id == edit_id && HIWORD(w) == EN_CHANGE) SetWindowTextW(result, L"");
            if (id < first_key || id >= first_key + (int)std::size(keys)) break;
            const wchar_t* key = keys[id - first_key];
            if (id == equals_id) {
                wchar_t text[input_limit + 1] = {};
                GetWindowTextW(edit, text, input_limit + 1);
                std::string input;
                for (const wchar_t* ch = text; *ch; ++ch)
                    input += *ch < 128 ? static_cast<char>(*ch) : '?';
                double answer = 0;
                if (Parser{}.calculate(input, answer)) {
                    wchar_t output[64] = {};
                    swprintf(output, std::size(output), L"= %.15g", answer);
                    SetWindowTextW(result, output);
                } else {
                    SetWindowTextW(result, L"Ошибка выражения");
                }
            } else if (*key == L'C') {
                SetWindowTextW(edit, L"");
            } else if (*key == L'⌫') {
                SendMessageW(edit, WM_CHAR, VK_BACK, 0);
            } else {
                if (*key == L'l') key = L"ln(";
                SendMessageW(edit, EM_REPLACESEL, TRUE, reinterpret_cast<LPARAM>(key));
            }
            SetFocus(edit);
            return 0;
        }
        case WM_DESTROY:
            DeleteObject(font);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(window, message, w, l);
}

int run() {
    WNDCLASSW cls = {};
    cls.lpfnWndProc = window_proc;
    cls.hInstance = GetModuleHandleW(nullptr);
    cls.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    cls.hbrBackground = GetSysColorBrush(COLOR_BTNFACE);
    cls.lpszClassName = L"TreeCalculator";
    if (!RegisterClassW(&cls)) return EXIT_FAILURE;

    constexpr DWORD style = WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT rect = {0, 0, 346, 460};
    AdjustWindowRect(&rect, style, FALSE);
    HWND window = CreateWindowW(cls.lpszClassName, L"Калькулятор", style,
        CW_USEDEFAULT, CW_USEDEFAULT, rect.right - rect.left, rect.bottom - rect.top,
        nullptr, nullptr, cls.hInstance, nullptr);
    if (!window) return EXIT_FAILURE;
    ShowWindow(window, SW_SHOW);
    MSG msg = {};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (msg.message == WM_CHAR && (msg.wParam == VK_RETURN || msg.wParam == '=')) {
            SendMessageW(window, WM_COMMAND, equals_id, 0);
            continue;
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return 0;
}

} // namespace calculator

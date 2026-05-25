#include <windows.h>
#include <gdiplus.h>
#include <tchar.h>
#include "Authorization.h"
#include <string>
#include "StartWndProc.h"
#pragma comment(lib, "gdiplus.lib")
using namespace Gdiplus;


HWND hNick, hPass, hLevel;
HWND hBtnOK;
HWND hAuthorizationWindow = nullptr;

HWND CreateAuthorizationWindow(HWND hParent)
{
    // Регистрируем класс
    WNDCLASS wc = { 0 };
    wc.lpfnWndProc = AuthorizationWndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = _T("AuthWindowClass");
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    RegisterClass(&wc);

    // Размер и позиция окна
    RECT rect{};
    SystemParametersInfo(SPI_GETWORKAREA, 0, &rect, 0);
    int width = 450;
    int height = 300;
    int x = rect.left + (rect.right - rect.left - width) / 2;
    int y = rect.top + (rect.bottom - rect.top - height) / 2;

    // Создаем окно
    HWND hwnd = CreateWindowEx(
        WS_EX_TOOLWINDOW,
        wc.lpszClassName,
        _T("Авторизация"),
        WS_POPUP | WS_VISIBLE,
        x, y, width, height,
        NULL, NULL, hInstance, NULL);

    return hwnd;
}

// Ловим и обрабатываем события окна
LRESULT CALLBACK AuthorizationWndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_CREATE:
    {
        // Стильные поля ввода в стиле Devise
        // Создайте статичные лейблы
        CreateWindow(_T("Static"), _T("Никнейм:"), WS_CHILD | WS_VISIBLE,
            20, 20, 80, 20, hWnd, NULL, NULL, NULL);
        CreateWindow(_T("Static"), _T("Пароль:"), WS_CHILD | WS_VISIBLE,
            20, 60, 80, 20, hWnd, NULL, NULL, NULL);
        CreateWindow(_T("Static"), _T("Уровень владения:"), WS_CHILD | WS_VISIBLE,
            20, 100, 160, 20, hWnd, NULL, NULL, NULL);

        // Создаем поля ввода с мягкой рамкой и современным стилем
        hNick = CreateWindow(_T("Edit"), NULL, WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
            110, 20, 200, 20, hWnd, NULL, NULL, NULL);
        hPass = CreateWindow(_T("Edit"), NULL, WS_CHILD | WS_VISIBLE | WS_BORDER | ES_PASSWORD | ES_AUTOHSCROLL,
            110, 60, 200, 20, hWnd, NULL, NULL, NULL);
        hLevel = CreateWindow(_T("Edit"), NULL, WS_CHILD | WS_VISIBLE | WS_BORDER | ES_NUMBER | ES_AUTOHSCROLL,
            150, 100, 60, 20, hWnd, NULL, NULL, NULL);

        // Создаем кнопки современного вида
        hBtnOK = CreateWindow(_T("Button"), _T("Войти"), WS_CHILD | WS_VISIBLE,
            80, 160, 80, 30, hWnd, (HMENU)1, NULL, NULL);
        hBtnCancel = CreateWindow(_T("Button"), _T("Отмена"), WS_CHILD | WS_VISIBLE,
            220, 160, 80, 30, hWnd, (HMENU)2, NULL, NULL);
    }
    break;

    case WM_COMMAND:
        switch (LOWORD(wParam))
        {
        case 1: // Вход
        {

            if (!hStartWindow)
            {
                hStartWindow = CreateStartWindow(hWnd); // ✅ ПРАВИЛЬНО: передаём hWnd!
            }
        }
        break;

        case 2: // Отмена
            DestroyWindow(hWnd); // Просто закрывает окно
            break;
        }
        break;

    case WM_CLOSE:
        DestroyWindow(hWnd); // Закрывать окно по крестику так же

        break;

    case WM_DESTROY:
        DestroyWindow(hWnd); // Это вызов, который уже есть
        // Не вызываем PostQuitMessage
        break;

    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);

        // Фон: черный
        HBRUSH hBrushBlack = CreateSolidBrush(RGB(0, 0, 0));
        FillRect(hdc, &ps.rcPaint, hBrushBlack);
        DeleteObject(hBrushBlack);

        // Рисуем оранжевую рамку по всему периметру окна
        HPEN hPenOrange = CreatePen(PS_SOLID, 4, RGB(255, 165, 0));
        HPEN hOldPen = (HPEN)SelectObject(hdc, hPenOrange);
        // Окружность или прямоугольник с рамкой
        Rectangle(hdc, 0, 0, 450, 300);
        SelectObject(hdc, hOldPen);
        DeleteObject(hPenOrange);

        // Можно добавить стилизованный текст или декоративные элементы

        EndPaint(hWnd, &ps);
    }
    return 0;

    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}
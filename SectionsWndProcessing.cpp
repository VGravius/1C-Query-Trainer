#include <windows.h>
#include <gdiplus.h>
#include "SectionsWndProcessing.h"
#include <tchar.h>
#include <string>
#pragma comment(lib, "gdiplus.lib")
using namespace Gdiplus;

#define IDM_BACK  5
#define IDM_SETTINGS  6



// Предположительно есть глобальный hInstance


const int NUM_BARS = 5;
int g_values[NUM_BARS] = { 100, 5, 15, 10, 100 }; // пример значений
const int g_maxValue = 20; // максимум значений

// Размеры прогрессбаров
const int barWidth = 200;
const int barHeight = 20;
const int startX = 100; // x позиция прогрессбаров
const int startY = 300; // начальная y позиция для прогрессбаров

// Размеры кнопок
const int btnWidth = 225;
const int btnHeight = 50;

static int width = 0, height = 0;

HWND hButtonSettings = nullptr;
HWND hButtonBack = nullptr;

// Координаты прогрессбаров для проверки клика
RECT g_barRects[NUM_BARS];


HWND CreateSectionsWindow(HWND hParent)
{

    int screenWidth = GetSystemMetrics(SM_CXSCREEN);
    int screenHeight = GetSystemMetrics(SM_CYSCREEN);

    WNDCLASS wc;
    if (!GetClassInfo(hInstance, L"SectionsWindowClass", &wc))
    {
        ZeroMemory(&wc, sizeof(WNDCLASS));
        wc.lpfnWndProc = SectionsWndProc;
        wc.hInstance = hInstance;
        wc.lpszClassName = L"SectionsWindowClass";
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.hbrBackground = nullptr; // не используем стандартный фон
        if (!RegisterClass(&wc))
        {
            MessageBox(nullptr, L"Не удалось зарегистрировать класс окна", L"Ошибка", MB_ICONERROR);
            return nullptr;
        }
    }

    HWND hWnd = CreateWindow(
        L"SectionsWindowClass",
        L"Окно разделов",
        WS_POPUP,
        0, 0, screenWidth, screenHeight,
        hParent, nullptr, hInstance, nullptr
    );

    if (!hWnd)
        return nullptr;

    // Создаем кнопки прямо тут
    hButtonSettings = CreateWindowW(L"BUTTON", L"Настройки",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
        100, 600, btnWidth, btnHeight,
        hWnd, (HMENU)IDM_SETTINGS, hInstance, nullptr);

    hButtonBack = CreateWindowW(L"BUTTON", L"Назад",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
        100, 200, btnWidth, btnHeight,
        hWnd, (HMENU)IDM_BACK, hInstance, nullptr);

    // Создаем прогрессбары (запомнить координаты)
    for (int i = 0; i < NUM_BARS; ++i)
    {
        int y = startY + i * (barHeight + 40);
        g_barRects[i] = { startX, y, startX + barWidth, y + barHeight };
    }

    ShowWindow(hWnd, SW_SHOW);
    UpdateWindow(hWnd);

    return hWnd;
}

// Обработчик окна
// Обработчик окна без создания кнопок и баров внутри.
LRESULT CALLBACK SectionsWndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{



    switch (message)
    {
    case WM_CREATE:
        SendMessage(hWnd, WM_SIZE, 0, 0); // Инициализация позиций
        break;

    case WM_SIZE:
        width = LOWORD(lParam);
        height = HIWORD(lParam);
        // Можно вынести позиционирование кнопок сюда, если нужно
        break;

    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);
        RECT rect;
        GetClientRect(hWnd, &rect);

        // Рисование прогрессбаров
        for (int i = 0; i < NUM_BARS; ++i)
        {
            int y = startY + i * (barHeight + 40);
            // координаты прогресс-бара
            RECT barRect = { startX, y, startX + barWidth, y + barHeight };
            g_barRects[i] = barRect; // сохраняем для проверки клика

            // Рисуем рамку
            FrameRect(hdc, &barRect, (HBRUSH)(GetStockObject(BLACK_BRUSH)));

            // Заполняем прогресс
            float fillPercent = (float)g_values[i] / g_maxValue;
            int fillWidth = (int)(fillPercent * barWidth);
            RECT fillRect = { startX, y, startX + fillWidth, y + barHeight };
            HBRUSH fillBrush = CreateSolidBrush(RGB(0, 255, 0));
            FillRect(hdc, &fillRect, fillBrush);
            DeleteObject(fillBrush);

            // Надпись "Привет!"
            std::wstring greetingText = L"Привет!";
            RECT textRect = { startX, y - 25, startX + barWidth, y - 5 };
            SetTextColor(hdc, RGB(0, 0, 255));
            SetBkMode(hdc, TRANSPARENT);
            DrawTextW(hdc, greetingText.c_str(), -1, &textRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }
        EndPaint(hWnd, &ps);
    }
    break;

    case WM_DRAWITEM:
    {
        LPDRAWITEMSTRUCT pdis = (LPDRAWITEMSTRUCT)lParam;
        if (!pdis || pdis->CtlType != ODT_BUTTON) break;

        COLORREF bgColor = (pdis->itemState & ODS_SELECTED) ? RGB(255, 165, 0) : RGB(200, 100, 50);
        HBRUSH hBrush = CreateSolidBrush(bgColor);
        FillRect(pdis->hDC, &pdis->rcItem, hBrush);
        DeleteObject(hBrush);

        COLORREF textColor = RGB(0, 0, 0);
        SetTextColor(pdis->hDC, textColor);
        SetBkMode(pdis->hDC, TRANSPARENT);

        const wchar_t* text = nullptr;
        switch (pdis->CtlID)
        {
        case IDM_SETTINGS: text = L"Настройки"; break;
        case IDM_BACK: text = L"Назад"; break;
        default: text = L""; break;
        }

        RECT textRect = pdis->rcItem;
        if (pdis->itemState & ODS_SELECTED)
            OffsetRect(&textRect, 1, 1);

        DrawTextW(pdis->hDC, text, -1, &textRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
    break;

    case WM_LBUTTONDOWN:
    {
        int x = LOWORD(lParam);
        int y = HIWORD(lParam);
        // Проверяет попадание по прогрессбару
        for (int i = 0; i < NUM_BARS; ++i)
        {
            if (PtInRect(&g_barRects[i], POINT{ x, y }))
            {
                MessageBox(hWnd, L"Привет!", L"Клик по прогрессбару", MB_OK);
                break;
            }
        }
    }
    break;

    case WM_COMMAND:
        switch (LOWORD(wParam))
        {
        case IDM_BACK:
            DestroyWindow(hWnd);
            hSectionWindow = nullptr;
            break;
        case IDM_SETTINGS:
            MessageBox(hWnd, L"Кнопка 'Настройки' нажата!", L"Информация", MB_OK);
            break;
        }
        break;

    case WM_DESTROY:
        hSectionWindow = nullptr;
        break;

    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
}
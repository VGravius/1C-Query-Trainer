#include "main_frontend.h"
#include "global.h"
#include "main_backend.h"

#include <gdiplus.h>
#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "msimg32.lib")

using namespace Gdiplus;

#define IDM_START       1
#define IDM_LEVELS      2
#define IDM_STATISTICS  3
#define IDM_EXIT        5

// запуск приложения
int RunApp(HINSTANCE hInst, int nCmdShow)
{
    hInstance = hInst;

    GdiplusStartupInput gdiplusStartupInput;
    ULONG_PTR token;
    GdiplusStartup(&token, &gdiplusStartupInput, nullptr);

    backgroundImage = Image::FromFile(L"Main_Font.jpg");

    WNDCLASS wc = {};
    wc.lpfnWndProc = MainMenuWndProc;
    wc.hInstance = hInst;
    wc.lpszClassName = L"MainMenuClass";
    RegisterClass(&wc);

    HWND hWnd = CreateWindow(
        L"MainMenuClass",
        L"Моё приложение",
        WS_POPUP,
        0, 0,
        GetSystemMetrics(SM_CXSCREEN),
        GetSystemMetrics(SM_CYSCREEN),
        nullptr, nullptr, hInst, nullptr
    );

    hMainWindow = hWnd;

    ShowWindow(hWnd, nCmdShow);

    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    delete backgroundImage;
    GdiplusShutdown(token);

    return (int)msg.wParam;
}

// окно
LRESULT CALLBACK MainMenuWndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    static HWND btnStart, btnLevels, btnStats, btnExit;

    switch (message)
    {
    case WM_CREATE:
        btnStart = CreateWindow(L"BUTTON", L"Старт",
            WS_CHILD | WS_VISIBLE,
            50, 100, 200, 50,
            hWnd, (HMENU)IDM_START, hInstance, nullptr);

        btnLevels = CreateWindow(L"BUTTON", L"Уровни",
            WS_CHILD | WS_VISIBLE,
            50, 160, 200, 50,
            hWnd, (HMENU)IDM_LEVELS, hInstance, nullptr);

        btnStats = CreateWindow(L"BUTTON", L"Статистика",
            WS_CHILD | WS_VISIBLE,
            50, 220, 200, 50,
            hWnd, (HMENU)IDM_STATISTICS, hInstance, nullptr);

        btnExit = CreateWindow(L"BUTTON", L"Выход",
            WS_CHILD | WS_VISIBLE,
            50, 280, 200, 50,
            hWnd, (HMENU)IDM_EXIT, hInstance, nullptr);
        break;

    case WM_COMMAND:
        switch (LOWORD(wParam))
        {
        case IDM_START:
            StartGame();
            break;

        case IDM_LEVELS:
            OpenLevels();
            break;

        case IDM_STATISTICS:
            OpenStatistics(hWnd);
            break;

        case IDM_EXIT:
            DestroyWindow(hWnd);
            break;
        }
        break;

    case WM_DESTROY:
        PostQuitMessage(0);
        break;
    }

    return DefWindowProc(hWnd, message, wParam, lParam);
}
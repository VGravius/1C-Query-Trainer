// StatisticsWndProc.h
#pragma once
#include <windows.h>
#include "Authorization.h"
#include "DataBase.h"

namespace Gdiplus {
    class Image;
}

// Глобальные хендлы
extern HWND hStatisticWindow;
extern HINSTANCE hInstance;
//extern Gdiplus::Image* backgroundImage;  // ← extern - используем глобальную

// Функции
HWND CreateStatisticWindow(HWND hParent);
LRESULT CALLBACK StatisticWndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);
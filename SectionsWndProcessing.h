#pragma once

#include <windows.h>

namespace Gdiplus {
    class Image;
}

// √лобальные хендлы (объ€влены в main.cpp)
extern HWND hSectionWindow;         // »гровое окно
extern HINSTANCE hInstance;
extern Gdiplus::Image* backgroundImage;

HWND CreateSectionsWindow(HWND hParent);
LRESULT CALLBACK SectionsWndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);


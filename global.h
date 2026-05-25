#pragma once
#include <windows.h>
#include <gdiplus.h>

extern HINSTANCE hInstance;
extern Gdiplus::Image* backgroundImage;

extern HWND hGameWindow;
extern HWND hStatisticWindow;
extern HWND hStartWindow;
extern HWND hMainWindow;

extern HBRUSH hBrushButton;
extern HBRUSH hBrushEdit;

extern int gradientOffset;
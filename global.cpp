#include "global.h"

HINSTANCE hInstance = nullptr;
Gdiplus::Image* backgroundImage = nullptr;

HWND hGameWindow = nullptr;
HWND hStatisticWindow = nullptr;
HWND hStartWindow = nullptr;
HWND hMainWindow = nullptr;

HBRUSH hBrushButton = nullptr;
HBRUSH hBrushEdit = nullptr;

int gradientOffset = 0;
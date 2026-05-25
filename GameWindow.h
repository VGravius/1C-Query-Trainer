// GameWindow.h
#pragma once

#include <windows.h>
#include "Authorization.h"  // 👈 Здесь определена структура User
#include "StartWndProc.h"  // ← ДОБАВЬТЕ ЭТУ СТРОКУ
#include "DataBase.h"

namespace Gdiplus {
    class Image;
}

// Глобальные хендлы (объявлены в main.cpp)
extern HWND hGameWindow;         // Игровое окно
extern HINSTANCE hInstance;
extern Gdiplus::Image* backgroundImage;

// Функции
LRESULT CALLBACK GameWndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);
HWND CreateGameWindow(User* user = nullptr);  // 👈 Теперь User определен

#define WM_UPDATE_USER (WM_USER + 100)
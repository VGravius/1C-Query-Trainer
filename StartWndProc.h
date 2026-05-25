// StartWndProc.h
#pragma once
#include <windows.h>
#include "Authorization.h"
#include "DataBase.h"

namespace Gdiplus {
    class Image;
}

// Объявления переменных
extern bool block4;
extern bool block5;
extern HWND hCenterEdit;
extern HWND hCenterEdit3;
extern HBRUSH hBrushButton;
extern HBRUSH hBrushEdit;
extern HWND hStartWindow;
extern HINSTANCE hInstance;
extern Gdiplus::Image* backgroundImage;

// ID элементов управления
#define ID_TEXTBOX 101
#define ID_TEXTBOX2 102
#define ID_TEXTBOX3 103
#define ID_BUTTON_START 20
#define ID_CONSTRUCTOR_BUTTON 21

// Объявления функций
HWND CreateStartWindow(HWND hParent);
LRESULT CALLBACK StartWndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);
void UpdateTaskWindow(HWND hWndEdit);
LRESULT CALLBACK ConstructorWindowProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
void ShowConstructorWindow(HWND hParent, HWND hTargetEdit);
void MakeRoundButton1(HWND hBtn, int radius);
void UpdateStatusButton();

#define WM_UPDATE_USER_START (WM_USER + 102)



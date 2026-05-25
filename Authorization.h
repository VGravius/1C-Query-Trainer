// AuthorizationWindow.h
#pragma once

#include <windows.h>
#include "Authorization.h"  // ?? ДОБАВИТЬ ЭТУ СТРОКУ

#pragma comment(lib, "gdiplus.lib")

// Объявляем переменные
extern HWND hNick;        // поле для никнейма
extern HWND hPass;        // поле для пароля
extern HWND hLevel;       // поле для уровня
extern HWND hBtnOK;       // кнопка "Войти"
extern HWND hBtnCancel;   // кнопка "Отмена"
extern HMENU hContextMenu;
extern HWND hAuthorizationWindow; // Окно "Авторизация"
extern HINSTANCE hInstance; // переменная для инстанса приложения

// Объявляем функции
HWND CreateAuthorizationWindow(HWND hParent); // Создание окна авторизации
LRESULT CALLBACK AuthorizationWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
// ===============================
// 📌 INCLUDES
// ===============================
#include <windows.h>
#include <gdiplus.h>
#include <cmath>
#include <vector>

#include "GameWindow.h"
#include "StatisticsWndProc.h"
#include "StartWndProc.h"
#include "Authorization.h"    




#include "Database.h"
#include <iostream>
#include <dwmapi.h>

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "msimg32.lib")

using namespace Gdiplus;

// =============================== 
// 📌 DEFINES
// ===============================
#define IDM_START           1
#define IDM_LEVELS          2
#define IDM_STATISTICS      3
#define IDM_DOCUMENTATION   4
#define IDM_EXIT            5
#define IDM_NICKNAME        7
#define IDM_SOUND           8
#define IDM_CHANGE_PASSWORD  9
#define IDM_LOGOUT_CONFIRM  3001
#define IDM_LOGOUT_CANCEL   3002

// В начале файла добавьте define:
#define WM_UPDATE_STATS (WM_USER + 100)

// ===============================
// 📌 GLOBAL VARIABLES
// ===============================
HINSTANCE hInstance = nullptr;

bool isResetPasswordMode = false;

// Brushes & Pens
HBRUSH hBrushButton = nullptr;
HBRUSH hBrushEdit = nullptr;
HBRUSH hBrushBlue = nullptr;
HPEN   hPenOrange = nullptr;
User currentUser;

// Windows
HWND hMainWindow = nullptr;
HWND hGameWindow = nullptr;
HWND hStartWindow = nullptr;
HWND hStatisticWindow = nullptr;
HWND hStaticText = nullptr;

// Auth controls
HWND hAuthButton = nullptr;
HWND hBtnLogin = nullptr;
HWND hEditLogin = nullptr;
HWND hEditPassword = nullptr;
HWND hEditCode = nullptr;
HWND hBtnCancel = nullptr;
HWND hButtonStatistic = nullptr;
HWND hExitConfirm = nullptr;
HWND hExitCancel = nullptr;
HWND hLogoutConfirm = nullptr;
HWND hLogoutCancel = nullptr;

// 🔥 СМЕНА ПАРОЛЯ (новые поля)
HWND hEditNewPassword = nullptr;
HWND hEditConfirmPassword = nullptr;

// 🔥 режим смены пароля
enum AuthMode
{
    AUTH_LOGIN,
    AUTH_REGISTER,
    AUTH_CHANGE_PASSWORD
};

AuthMode authMode = AUTH_LOGIN;

bool isLoginMode = true;
bool isChangePasswordMode = false;

int selectedButton = 0;

// ===============================
// 📌 СТАТИСТИКА В ГЛАВНОМ МЕНЮ (ПЕРЕМЕЩЕНО СЮДА)
// ===============================
static HWND hStatsLabel = nullptr;  // Метка для статистики
static HFONT hStatsFont = nullptr;   // Шрифт для статистики
bool isAuthorized = false;
bool isAuthMenuVisible = false;

struct Achievement {
    int id;
    std::wstring name;
    std::wstring description;
    bool unlocked;
    int requiredValue;  // Требуемое значение (количество задач или прогресс)
    int type;           // 1 - количество задач, 2 - прогресс в разделе, 3 - эксперт
};

//static std::vector<Achievement> g_achievements = {
//    {1, L"🎯 Первый шаг", L"Выполнить первую задачу", false, 1, 1},
//    {2, L"⭐ Новичок", L"Выполнить 10 задач", false, 10, 1},
//    {3, L"🔥 Профи", L"Выполнить 50 задач", false, 50, 1},
//    {4, L"👑 Мастер", L"Выполнить 100 задач", false, 100, 1},
//    {5, L"🏆 Эксперт", L"Стать экспертом", false, 1, 3},
//    {6, L"📚 Знаток раздела 1", L"Выполнить все задачи в разделе 1", false, 0, 2},  // requiredValue не используется для type=2
//    {7, L"📚 Знаток раздела 2", L"Выполнить все задачи в разделе 2", false, 0, 2},
//    {8, L"📚 Знаток раздела 3", L"Выполнить все задачи в разделе 3", false, 0, 2},
//    {9, L"💎 Коллекционер", L"Выполнить все задачи во всех разделах", false, 400, 1},
//};

static bool achievementNotificationActive = false;
static DWORD achievementNotificationTime = 0;
static Achievement g_lastAchievement;

// ===============================
// 📌 ПРОВЕРКА ДОСТИЖЕНИЙ
// ===============================
//void CheckAchievements() {
//    if (!isAuthorized) return;
//
//    // 🔥 ОТЛАДОЧНЫЙ ВЫВОД
//    wchar_t debug[512];
//    wsprintf(debug, L"CheckAchievements: tasks=%d, expert=%d\n",
//        currentUser.completedTasks, currentUser.isExpert);
//    OutputDebugString(debug);
//
//    for (auto& ach : g_achievements) {
//        if (ach.unlocked) continue;
//
//        bool unlocked = false;
//
//        switch (ach.type) {
//        case 1: // По количеству задач
//            unlocked = (currentUser.completedTasks >= ach.requiredValue);
//            break;
//
//        case 2: // По прогрессу в разделе (100%)
//        {
//            int maxTasks = 0;
//            int completed = 0;
//
//            switch (ach.id) {
//            case 6: // Раздел 1
//                maxTasks = GetMaxTaskID(1);
//                completed = (int)GetUserCompletedTasks(currentUser.userID, 1).size();
//                unlocked = (completed >= maxTasks && maxTasks > 0);
//                break;
//            case 7: // Раздел 2
//                maxTasks = GetMaxTaskID(2);
//                completed = (int)GetUserCompletedTasks(currentUser.userID, 2).size();
//                unlocked = (completed >= maxTasks && maxTasks > 0);
//                break;
//            case 8: // Раздел 3
//                maxTasks = GetMaxTaskID(3);
//                completed = (int)GetUserCompletedTasks(currentUser.userID, 3).size();
//                unlocked = (completed >= maxTasks && maxTasks > 0);
//                break;
//            }
//            break;
//        }
//
//        case 3: // Эксперт
//            unlocked = currentUser.isExpert;
//            break;
//        }
//
//        // Дополнительная проверка для коллекционера (все разделы)
//        if (ach.id == 9) {
//            int totalCompleted = 0;
//            // 🔥 ИСПРАВЛЕНО: проверяем разделы 1-3 (или до 5, если есть)
//            for (int i = 1; i <= 3; i++) {
//                totalCompleted += (int)GetUserCompletedTasks(currentUser.userID, i).size();
//            }
//            unlocked = (totalCompleted >= ach.requiredValue);
//        }
//
//        if (unlocked && !ach.unlocked) {
//            ach.unlocked = true;
//            g_lastAchievement = ach;
//            achievementNotificationActive = true;
//            achievementNotificationTime = GetTickCount();
//
//            // 🔥 Сохраняем достижение в базу данных (если есть такая функция)
//            // SaveAchievementToDatabase(currentUser.userID, ach.id);
//
//            InvalidateRect(hMainWindow, NULL, TRUE);
//
//            // Отладочный вывод
//            wchar_t debugMsg[256];
//            wsprintf(debugMsg, L"🏆 Достижение получено: %s (ID: %d)\n", ach.name.c_str(), ach.id);
//            OutputDebugString(debugMsg);
//        }
//    }
//}

void DrawAchievementNotification(HDC hdc, RECT clientRect);  // Предварительное объявление
// ===============================
// 📌 ОБНОВЛЕНИЕ СТАТИСТИКИ В ГЛАВНОМ МЕНЮ
// ===============================
void UpdateMainMenuStats() {
    if (!hStatsLabel) {
        OutputDebugString(L"UpdateMainMenuStats: hStatsLabel = NULL\n");
        return;
    }
    if (!isAuthorized) {
        OutputDebugString(L"UpdateMainMenuStats: isAuthorized = false\n");
        return;
    }

    wchar_t statsText[256];
    swprintf_s(statsText, L"📊 Выполнено: %d | Очки: %d",
        currentUser.completedTasks, currentUser.totalScore);
    SetWindowText(hStatsLabel, statsText);

    wchar_t debug[256];
    wsprintf(debug, L"UpdateMainMenuStats: tasks=%d, score=%d\n",
        currentUser.completedTasks, currentUser.totalScore);
    OutputDebugString(debug);

    // 🔥 ПРОВЕРЯЕМ ДОСТИЖЕНИЯ
    //CheckAchievements();
}

// ===============================
// 📌 ДОСТИЖЕНИЯ (ACHIEVEMENTS)
// ==============================

// В глобальных переменных (в начале файла)
bool isExitDialogVisible = false;

// ===============================
// 📌 ПРОВЕРКА ДОСТИЖЕНИЙ
// ===============================


Gdiplus::Image* backgroundImage = nullptr;
bool isInfoMode = false;

// В глобальных переменных после других
bool isKeyboardLayoutVisible = true;
int keyboardLayoutAlpha = 255;
HKL currentKeyboardLayout = nullptr;
#define IDM_EXIT_CONFIRM  4001
#define IDM_EXIT_CANCEL   4002
bool isLogoutDialogVisible = false;

// ДОБАВИТЬ ЭТИ ПЕРЕМЕННЫЕ:  
int authMenuAlpha = 0;
int gradientOffset = 0;

int requestedAction = 0;
int visibleChars = 0;

// ===============================
// 📌 ЭКРАН ЗАГРУЗКИ (SPLASH SCREEN)
// ===============================


// Добавьте эту функцию перед ShowSplashScreen
LRESULT CALLBACK SplashWndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_CTLCOLORSTATIC:
    {
        HDC hdcStatic = (HDC)wParam;
        SetBkMode(hdcStatic, TRANSPARENT);
        SetTextColor(hdcStatic, RGB(255, 255, 255));
        return (LRESULT)GetStockObject(NULL_BRUSH); // Возвращаем NULL_BRUSH для прозрачности
    }
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
}

// Исправленная ShowSplashScreen
void ShowSplashScreen(HINSTANCE hInst) {
    int screenWidth = GetSystemMetrics(SM_CXSCREEN);
    int screenHeight = GetSystemMetrics(SM_CYSCREEN);

    int splashWidth = 500;
    int splashHeight = 350;
    int splashX = (screenWidth - splashWidth) / 2;
    int splashY = (screenHeight - splashHeight) / 2;

    // Создаем временное окно
    HWND hSplash = CreateWindowW(L"STATIC", L"",
        WS_POPUP | WS_VISIBLE,
        splashX, splashY, splashWidth, splashHeight,
        nullptr, nullptr, hInst, nullptr);

    if (!hSplash) return;

    // Устанавливаем стиль окна
    SetWindowLong(hSplash, GWL_EXSTYLE, GetWindowLong(hSplash, GWL_EXSTYLE) | WS_EX_LAYERED);
    SetLayeredWindowAttributes(hSplash, 0, 0, LWA_ALPHA);

    // Анимация появления
    for (int alpha = 0; alpha <= 255; alpha += 15) {
        SetLayeredWindowAttributes(hSplash, 0, alpha, LWA_ALPHA);
        UpdateWindow(hSplash);
        Sleep(10);
    }

    HDC hdc = GetDC(hSplash);
    RECT rect = { 0, 0, splashWidth, splashHeight };

    // Фон (темный)
    HBRUSH hBgBrush = CreateSolidBrush(RGB(30, 30, 40));
    FillRect(hdc, &rect, hBgBrush);
    DeleteObject(hBgBrush);

    // Оранжевая рамка
    HPEN hPen = CreatePen(PS_SOLID, 3, RGB(255, 165, 0));
    HPEN oldPen = (HPEN)SelectObject(hdc, hPen);
    HBRUSH hNullBrush = (HBRUSH)GetStockObject(NULL_BRUSH);
    HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, hNullBrush);
    RoundRect(hdc, 5, 5, splashWidth - 5, splashHeight - 5, 20, 20);
    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(hPen);

    // Заголовок
    HFONT hFontBig = CreateFontW(32, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, VARIABLE_PITCH, L"Segoe UI");
    HFONT oldFont = (HFONT)SelectObject(hdc, hFontBig);
    SetTextColor(hdc, RGB(255, 200, 100));
    SetBkMode(hdc, TRANSPARENT);
    RECT titleRect = { 0, 80, splashWidth, 130 };
    DrawTextW(hdc, L"📊 ИНТЕРАКТИВНЫЙ ТРЕНАЖЁР 1С", -1, &titleRect, DT_CENTER | DT_VCENTER);

    // Версия
    HFONT hFontMedium = CreateFontW(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, VARIABLE_PITCH, L"Segoe UI");
    SelectObject(hdc, hFontMedium);
    RECT versionRect = { 0, 140, splashWidth, 170 };
    DrawTextW(hdc, L"Версия 2.0", -1, &versionRect, DT_CENTER | DT_VCENTER);

    // Разработчик
    RECT devRect = { 0, splashHeight - 80, splashWidth, splashHeight - 55 };
    DrawTextW(hdc, L"© 2026, Учебный центр", -1, &devRect, DT_CENTER | DT_VCENTER);

    // Прогресс-бар
    int progressWidth = 300;
    int progressX = (splashWidth - progressWidth) / 2;
    int progressY = splashHeight - 110;
    int progressHeight = 8;

    // Фон прогресс-бара
    HBRUSH hProgressBg = CreateSolidBrush(RGB(60, 60, 70));
    RECT progressBgRect = { progressX, progressY, progressX + progressWidth, progressY + progressHeight };
    FillRect(hdc, &progressBgRect, hProgressBg);
    DeleteObject(hProgressBg);

    // 🔥 РИСУЕМ ПРОЦЕНТЫ НАПРЯМУЮ (без контрола)
    // Анимация заполнения прогресс-бара
    for (int i = 0; i <= 100; i += 2) {
        int fillWidth = (progressWidth * i) / 100;
        RECT fillRect = { progressX, progressY, progressX + fillWidth, progressY + progressHeight };

        // Заливаем оранжевым
        HBRUSH hFillBrush = CreateSolidBrush(RGB(255, 165, 0));
        FillRect(hdc, &fillRect, hFillBrush);
        DeleteObject(hFillBrush);

        // 🔥 ОЧИЩАЕМ ОБЛАСТЬ ПРОЦЕНТОВ
        RECT percentRect = { 0, progressY - 25, splashWidth, progressY };
        HBRUSH hClearBrush = CreateSolidBrush(RGB(30, 30, 40));  // цвет фона
        FillRect(hdc, &percentRect, hClearBrush);
        DeleteObject(hClearBrush);

        // Рисуем проценты
        wchar_t percentText[16];
        swprintf_s(percentText, L"%d%%", i);

        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, RGB(255, 255, 255));
        DrawTextW(hdc, percentText, -1, &percentRect, DT_CENTER | DT_VCENTER);

        UpdateWindow(hSplash);
        Sleep(20);
    }

    // Текст "Загрузка завершена"
    RECT doneRect = { 0, progressY + 20, splashWidth, progressY + 45 };
    SetTextColor(hdc, RGB(0, 255, 0));
    DrawTextW(hdc, L"✅ Загрузка завершена", -1, &doneRect, DT_CENTER | DT_VCENTER);
    UpdateWindow(hSplash);
    Sleep(500);

    // Анимация исчезновения
    for (int alpha = 255; alpha >= 0; alpha -= 20) {
        SetLayeredWindowAttributes(hSplash, 0, alpha, LWA_ALPHA);
        UpdateWindow(hSplash);
        Sleep(15);
    }

    // Очистка
    SelectObject(hdc, oldFont);
    DeleteObject(hFontBig);
    DeleteObject(hFontMedium);
    ReleaseDC(hSplash, hdc);

    DestroyWindow(hSplash);
}







// В глобальные функции
std::wstring GetCurrentKeyboardLayoutName()
{
    currentKeyboardLayout = GetKeyboardLayout(0);
    wchar_t layoutName[KL_NAMELENGTH];
    GetLocaleInfoW(MAKELCID(LOWORD(currentKeyboardLayout), SORT_DEFAULT),
        LOCALE_SENGLANGUAGE, layoutName, KL_NAMELENGTH);
    return std::wstring(layoutName);
}

// Добавьте после глобальных переменных, перед функцией GetCurrentKeyboardLayoutName()
void UpdateStatisticsButtonState()
{
    if (hButtonStatistic)
    {
        if (isAuthorized && currentUser.isExpert)
        {
            EnableWindow(hButtonStatistic, TRUE);
            InvalidateRect(hButtonStatistic, NULL, TRUE);
        }
        else
        {
            EnableWindow(hButtonStatistic, FALSE);
            InvalidateRect(hButtonStatistic, NULL, TRUE);
        }
    }
}

std::wstring GetCurrentKeyboardLayoutShort()
{
    currentKeyboardLayout = GetKeyboardLayout(0);
    switch (LOWORD(currentKeyboardLayout))
    {
    case 0x0409: return L"EN";  // Английский
    case 0x0419: return L"RU";  // Русский
    case 0x0407: return L"DE";  // Немецкий
    case 0x040C: return L"FR";  // Французский
    default: return L"??";
    }
}

LRESULT CALLBACK MainMenuWndProc(HWND, UINT, WPARAM, LPARAM);

// ===============================
// 📌 FUNCTION
// ===============================

int APIENTRY WinMain(HINSTANCE hInst, HINSTANCE hPrevInst, LPSTR lpCmdLine, int nCmdShow)
{

    INITCOMMONCONTROLSEX icex;
    icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
    icex.dwICC = ICC_LISTVIEW_CLASSES;
    InitCommonControlsEx(&icex);

    ShowSplashScreen(hInst);
    // Инициализация GDI+
    GdiplusStartupInput gdiplusStartupInput;
    ULONG_PTR gdiplusToken;
    GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, NULL);

    // 🔥 ИНИЦИАЛИЗАЦИЯ БАЗЫ ДАННЫХ
    CreateDatabase();           // Создаем таблицы
    InitializeTaskScores();     // Устанавливаем баллы
    RecalculateAllUsersStats(); // Пересчитываем статистику
    
    // Загрузка фона
    backgroundImage = Image::FromFile(L"black_k.jpg");
    if (backgroundImage->GetLastStatus() != Ok)
    {
        MessageBox(nullptr, L"Фоновое изображение не найдено.", L"Предупреждение", MB_ICONWARNING);
        delete backgroundImage;
        backgroundImage = nullptr;
    }

    // Регистрация класса главного окна
    WNDCLASS wc = {};
    wc.lpfnWndProc = MainMenuWndProc;
    wc.hInstance = hInst;
    wc.lpszClassName = L"MainMenuClass";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = nullptr;
    if (!RegisterClass(&wc))
    {
        MessageBox(nullptr, L"Не удалось зарегистрировать класс окна.", L"Ошибка", MB_ICONERROR);
        GdiplusShutdown(gdiplusToken);
        return -1;
    }
    
    

    // Получаем размеры экрана
    int screenWidth = GetSystemMetrics(SM_CXSCREEN);
    int screenHeight = GetSystemMetrics(SM_CYSCREEN);

    // Создаём окно в полноэкранном режиме
    HWND hWnd = CreateWindow(
        L"MainMenuClass",
        L"Моё приложение",
        WS_POPUP,
        0, 0, screenWidth, screenHeight,
        nullptr, nullptr, hInst, nullptr
    );

    hMainWindow = hWnd; // СОХРАНИЛИ ГЛАВНОЕ ОКНО
    if (!hWnd)
    {
        GdiplusShutdown(gdiplusToken);
        return -1;
    }
    ShowWindow(hWnd, SW_SHOW);
    UpdateWindow(hWnd);

    // Главный цикл сообщений
    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }



    // Очистка
    if (backgroundImage) delete backgroundImage;
    GdiplusShutdown(gdiplusToken);
    return (int)msg.wParam;
}

void MakeRoundButton(HWND hBtn, int radius)
{
    RECT rc;
    GetClientRect(hBtn, &rc);
    HRGN hRgn = CreateRoundRectRgn(
        0, 0,
        rc.right - rc.left,
        rc.bottom - rc.top,
        radius, radius
    );
    SetWindowRgn(hBtn, hRgn, TRUE);
}

bool IsMouseOver(HWND hWnd)
{
    POINT pt;
    GetCursorPos(&pt);
    ScreenToClient(hWnd, &pt);
    RECT rc;
    GetClientRect(hWnd, &rc);
    return PtInRect(&rc, pt);
}

RECT GetAuthMenuRect(HWND hWnd)
{
    RECT client;
    GetClientRect(hWnd, &client);
    int w = 400;
    int h = 300;
    int x = (client.right - w) / 2;
    int y = (client.bottom - h) / 2;
    return { x, y, x + w, y + h };
}

// Обработчик главного меню
LRESULT CALLBACK MainMenuWndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    static HWND hButtonPlay = nullptr;
    static HWND hButtonLevels = nullptr;
    static HWND hButtonStatistic = nullptr;
    static HWND hButtonSections = nullptr;
    static HWND hButtonExit = nullptr;
    static HWND hButtonNickname = nullptr;
    switch (message)
    {
    case WM_CREATE:
    {

        LONG style = GetWindowLong(hWnd, GWL_EXSTYLE);
        SetWindowLong(hWnd, GWL_EXSTYLE, style | WS_EX_COMPOSITED);

        int screenWidth = GetSystemMetrics(SM_CXSCREEN);
        int screenHeight = GetSystemMetrics(SM_CYSCREEN);

        hBrushButton = CreateSolidBrush(RGB(255, 165, 0));
        hBrushEdit = CreateSolidBrush(RGB(192, 192, 192));
        hBrushBlue = CreateSolidBrush(RGB(0, 120, 215));
        hPenOrange = CreatePen(PS_SOLID, 1, RGB(255, 150, 0));

        const int btnWidth = 150;
        const int btnHeight = 50;
        hButtonPlay = CreateWindowW(L"BUTTON", L"Старт", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, btnWidth, btnHeight, hWnd, (HMENU)IDM_START, hInstance, nullptr);
        hButtonLevels = CreateWindowW(L"BUTTON", L"Уровни", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, btnWidth, btnHeight, hWnd, (HMENU)IDM_LEVELS, hInstance, nullptr);
        hButtonStatistic = CreateWindowW(L"BUTTON", L"Статистика", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, btnWidth, btnHeight, hWnd, (HMENU)IDM_STATISTICS, hInstance, nullptr);
        
        // Скрываем и блокируем кнопку изначально
        EnableWindow(hButtonStatistic, FALSE);
        ShowWindow(hButtonStatistic, SW_HIDE);  // ← ДОБАВИТЬ: скрываем кнопку

       
        // Получаем ширину экрана
        screenWidth = GetSystemMetrics(SM_CXSCREEN);

        // Создаем метку для статистики (в правом верхнем углу)
        hStatsLabel = CreateWindowW(L"STATIC", L"",
            WS_CHILD | WS_VISIBLE | SS_CENTER | SS_CENTERIMAGE,
            screenWidth - 220, 55, 200, 25,  // ← динамическое позиционирование
            hWnd, nullptr, hInstance, nullptr);

        // Устанавливаем шрифт
        hStatsFont = CreateFontW(11, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, VARIABLE_PITCH, L"Segoe UI");
        SendMessage(hStatsLabel, WM_SETFONT, (WPARAM)hStatsFont, TRUE);
        
        hButtonSections = CreateWindowW(L"BUTTON", L"Разделы", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, btnWidth, btnHeight, hWnd, (HMENU)IDM_DOCUMENTATION, hInstance, nullptr);
        hButtonExit = CreateWindowW(L"BUTTON", L"Выход", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, btnWidth, btnHeight, hWnd, (HMENU)IDM_EXIT, hInstance, nullptr);
  
        hButtonNickname = CreateWindowW(L"BUTTON", L"Никнейм (ФИО)", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, btnWidth, btnHeight, hWnd, (HMENU)IDM_NICKNAME, hInstance, nullptr);
        
        hAuthButton = CreateWindowW(L"BUTTON", L"", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 200, 50, hWnd, (HMENU)1001, hInstance, nullptr);
        hEditLogin = CreateWindowW(L"EDIT", L"", WS_CHILD | ES_AUTOHSCROLL, 0, 0, 200, 25, hWnd, nullptr, hInstance, nullptr);
        hEditPassword = CreateWindowW(L"EDIT", L"", WS_CHILD | ES_PASSWORD | ES_AUTOHSCROLL, 0, 0, 200, 25, hWnd, nullptr, hInstance, nullptr);

        // 🔥 новые поля для смены пароля
        hEditNewPassword = CreateWindowW(L"EDIT", L"",
            WS_CHILD | ES_PASSWORD | ES_AUTOHSCROLL,
            0, 0, 200, 25, hWnd, nullptr, hInstance, nullptr);

        hEditConfirmPassword = CreateWindowW(L"EDIT", L"",
            WS_CHILD | ES_PASSWORD | ES_AUTOHSCROLL,
            0, 0, 200, 25, hWnd, nullptr, hInstance, nullptr);

        

        // В WM_CREATE добавьте:
        hExitConfirm = CreateWindowW(L"BUTTON", L"Выйти из приложения",
            WS_CHILD | BS_OWNERDRAW, 0, 0, 240, 35, hWnd, (HMENU)IDM_EXIT_CONFIRM, hInstance, nullptr);
        hExitCancel = CreateWindowW(L"BUTTON", L"Отменить операцию",
            WS_CHILD | BS_OWNERDRAW, 0, 0, 240, 35, hWnd, (HMENU)IDM_EXIT_CANCEL, hInstance, nullptr);

        MakeRoundButton(hExitConfirm, 15);
        MakeRoundButton(hExitCancel, 15);
        ShowWindow(hExitConfirm, SW_HIDE);
        ShowWindow(hExitCancel, SW_HIDE);
        

        // 🔥 ИСПРАВЛЕНО: используем глобальные переменные (без HWND перед ними)
        hLogoutConfirm = CreateWindowW(L"BUTTON", L"Выйти",
            WS_CHILD | BS_OWNERDRAW, 0, 0, 240, 35, hWnd, (HMENU)IDM_LOGOUT_CONFIRM, hInstance, nullptr);

        hLogoutCancel = CreateWindowW(L"BUTTON", L"Остаться",
            WS_CHILD | BS_OWNERDRAW, 0, 0, 240, 35, hWnd, (HMENU)IDM_LOGOUT_CANCEL, hInstance, nullptr);

        MakeRoundButton(hLogoutConfirm, 15);
        MakeRoundButton(hLogoutCancel, 15);
        ShowWindow(hLogoutConfirm, SW_HIDE);
        ShowWindow(hLogoutCancel, SW_HIDE);

        // скрываем
        ShowWindow(hEditNewPassword, SW_HIDE);
        ShowWindow(hEditConfirmPassword, SW_HIDE);

        hEditCode = CreateWindowW(L"EDIT", L"", WS_CHILD | ES_AUTOHSCROLL, 0, 0, 200, 25, hWnd, nullptr, hInstance, nullptr);
        hBtnLogin = CreateWindowW(L"BUTTON", L"Войти", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 120, 35, hWnd, (HMENU)2001, hInstance, nullptr);
        hBtnCancel = CreateWindowW(L"BUTTON", L"Отмена", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 120, 35, hWnd, (HMENU)2002, hInstance, nullptr);

        MakeRoundButton(hBtnLogin, 15);
        MakeRoundButton(hBtnCancel, 15);

        ShowWindow(hBtnLogin, SW_HIDE);
        ShowWindow(hBtnCancel, SW_HIDE);

        // сначала скрыты
        ShowWindow(hEditLogin, SW_HIDE);
        ShowWindow(hEditPassword, SW_HIDE);
        ShowWindow(hEditCode, SW_HIDE);

        MakeRoundButton(hAuthButton, 15);
        ShowWindow(hAuthButton, SW_HIDE);
        
        hStaticText = CreateWindowW(L"EDIT",nullptr, WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY| WS_DISABLED, 300, 150, 600, 200, hWnd, nullptr, hInstance, nullptr);
       
        SendMessage(hWnd, WM_SIZE, 0, 0); // Вызовем WM_SIZE для размещения
        SendMessage(hEditCode, EM_SETLIMITTEXT, 6, 0);
        SetTimer(hWnd, 1, 60, NULL);

        MakeRoundButton(hButtonPlay, 20);
        MakeRoundButton(hButtonLevels, 20);
        MakeRoundButton(hButtonStatistic, 20);
        MakeRoundButton(hButtonSections, 20);
        MakeRoundButton(hButtonExit, 20);
        MakeRoundButton(hButtonNickname, 10);

        SetFocus(hWnd);
    }
    break;


    case WM_CTLCOLOREDIT:
    {
        HDC hdcEdit = (HDC)wParam;
        SetTextColor(hdcEdit, RGB(0, 0, 0)); // черный текст
        SetBkColor(hdcEdit, RGB(192, 192, 192));   // серый фон
        return (INT_PTR)hBrushEdit;
    }
    case WM_SIZE:
    {
        // Указываем локальные координаты для каждой кнопки
        SetWindowPos(hButtonPlay, nullptr, 50, 150, 225, 50, SWP_NOZORDER);
        SetWindowPos(hButtonLevels, nullptr, 50, 225, 225, 50, SWP_NOZORDER);
        SetWindowPos(hButtonStatistic, nullptr, 50, 300, 225, 50, SWP_NOZORDER);
        SetWindowPos(hButtonSections, nullptr, 50, 375, 225, 50, SWP_NOZORDER);
        SetWindowPos(hButtonExit, nullptr, 50, 475, 225, 50, SWP_NOZORDER);
        SetWindowPos(hButtonNickname, nullptr, 1075, 25, 200, 25, SWP_NOZORDER);
        SetWindowPos(hAuthButton, nullptr, 50, 50, 200, 50, SWP_NOZORDER);
   }
    break;

    

    case WM_COMMAND:
    {
        int id = LOWORD(wParam);

        // 🔥 ДОБАВИТЬ ПРОВЕРКУ ДЛЯ СТАТИСТИКИ В САМОМ НАЧАЛЕ
        if (id == IDM_STATISTICS)
        {
            if (!IsWindowEnabled(hButtonStatistic))
            {
                MessageBoxW(hWnd, L"Статистика доступна только экспертам!\nОбратитесь к администратору для получения прав эксперта.",
                    L"Доступ запрещён", MB_ICONINFORMATION);
                return 0;
            }
        }

        // 🔥 ДОБАВИТЬ ЭТОТ БЛОК (перед проверкой isLogoutDialogVisible)
        if (isExitDialogVisible)
        {
            // Разрешаем только кнопки диалога выхода из приложения
            if (id != IDM_EXIT_CONFIRM && id != IDM_EXIT_CANCEL)
                return 0;
        }

        if (isLogoutDialogVisible)
        {
            // Разрешаем только кнопки диалога выхода
            if (id != IDM_LOGOUT_CONFIRM && id != IDM_LOGOUT_CANCEL)
                return 0;
        }

        // 🔒 блокируем ВСЁ, кроме кнопок авторизации
        if (isAuthMenuVisible)
        {
            // разрешаем кнопки внутри меню + настройки
            if (id != 2001 && id != 2002)
                return 0;
        }

        

        switch (id)
        {
            

            

        case 1001: // Кнопка Войти/Выйти
        {
            if (isAuthorized)
            {
                // ВЫХОД
                if (MessageBoxW(hWnd, L"Вы уверены, что хотите выйти из аккаунта?",
                    L"Подтверждение", MB_YESNO | MB_ICONQUESTION) == IDYES)
                {
                    // Закрываем все дочерние окна
                    if (hStartWindow) {
                        DestroyWindow(hStartWindow);
                        hStartWindow = nullptr;
                    }
                    if (hGameWindow) {
                        DestroyWindow(hGameWindow);
                        hGameWindow = nullptr;
                    }
                    if (hStatisticWindow) {
                        DestroyWindow(hStatisticWindow);
                        hStatisticWindow = nullptr;
                    }
                    // Сбрасываем состояние
                    isAuthorized = false;
                    currentUser = User();
                    SetWindowText(hStatsLabel, L"");

                    // Возвращаем текст кнопки
                    SetWindowText(hButtonNickname, L"Никнейм (ФИО)");

                    // Скрываем меню авторизации если открыто
                    isAuthMenuVisible = false;
                    authMenuAlpha = 0;

                    // Скрываем контролы авторизации
                    ShowWindow(hEditLogin, SW_HIDE);
                    ShowWindow(hEditPassword, SW_HIDE);
                    ShowWindow(hEditCode, SW_HIDE);
                    ShowWindow(hBtnLogin, SW_HIDE);
                    ShowWindow(hBtnCancel, SW_HIDE);

                    // Сбрасываем режим входа
                    isLoginMode = true;
                    isChangePasswordMode = false;

                    EnableWindow(hButtonStatistic, FALSE);
                    ShowWindow(hButtonStatistic, SW_HIDE);  // ← ДОБАВИТЬ ЭТУ СТРОКУ

                    InvalidateRect(hWnd, NULL, TRUE);
                }
            }
            else
            {
                // 🔥 СБРАСЫВАЕМ ВСЕ РЕЖИМЫ
                isChangePasswordMode = false;
                isLoginMode = true;

                // 🔥 СКРЫВАЕМ ВСЕ ПОЛЯ
                ShowWindow(hEditLogin, SW_HIDE);
                ShowWindow(hEditPassword, SW_HIDE);
                ShowWindow(hEditCode, SW_HIDE);
                ShowWindow(hEditNewPassword, SW_HIDE);
                ShowWindow(hEditConfirmPassword, SW_HIDE);
                ShowWindow(hBtnLogin, SW_HIDE);
                ShowWindow(hBtnCancel, SW_HIDE);

                // ВХОД - показываем меню авторизации (МГНОВЕННО)
                isAuthMenuVisible = true;
                authMenuAlpha = 255;  // ← ИЗМЕНЕНО: сразу 255 вместо 0

                // Показываем контролы для входа
                ShowWindow(hEditLogin, SW_SHOW);
                ShowWindow(hEditPassword, SW_SHOW);
                ShowWindow(hBtnLogin, SW_SHOW);
                ShowWindow(hBtnCancel, SW_SHOW);

                SetFocus(hEditLogin);
                // SetTimer(hWnd, 2, 10, NULL); // ← УДАЛЕНО: таймер больше не нужен
            }
        }
        break;

        case IDM_EXIT_CONFIRM:  // Выйти из приложения
        {
            DestroyWindow(hWnd);
            break;
        }
        
        case IDM_EXIT_CANCEL:  // Отменить
        {
            // НЕМЕДЛЕННО СКРЫВАЕМ ДИАЛОГ
            isExitDialogVisible = false;
            // НЕМЕДЛЕННО СКРЫВАЕМ КНОПКИ
            ShowWindow(hExitConfirm, SW_HIDE);
            ShowWindow(hExitCancel, SW_HIDE);

            InvalidateRect(hWnd, NULL, TRUE);
            break;
        }
        
        
        case IDM_LOGOUT_CONFIRM:  // Выйти
        {
            // НЕМЕДЛЕННО СКРЫВАЕМ ДИАЛОГ (без ожидания анимации)
            isLogoutDialogVisible = false;

            // НЕМЕДЛЕННО СКРЫВАЕМ КНОПКИ
            ShowWindow(hLogoutConfirm, SW_HIDE);
            ShowWindow(hLogoutCancel, SW_HIDE);

            // Принудительно перерисовываем
            InvalidateRect(hWnd, NULL, TRUE);

            // Закрываем все дочерние окна
            if (hStartWindow) {
                DestroyWindow(hStartWindow);
                hStartWindow = nullptr;
            }
            if (hGameWindow) {
                DestroyWindow(hGameWindow);
                hGameWindow = nullptr;
            }
            if (hStatisticWindow) {
                DestroyWindow(hStatisticWindow);
                hStatisticWindow = nullptr;
            }

            // Сбрасываем состояние
            isAuthorized = false;
            currentUser = User();

            // Возвращаем текст кнопки
            SetWindowText(hButtonNickname, L"Никнейм (ФИО)");

            EnableWindow(hButtonStatistic, FALSE);
            ShowWindow(hButtonStatistic, SW_HIDE);  // ← ДОБАВИТЬ ЭТУ СТРОКУ

            InvalidateRect(hWnd, NULL, TRUE);
        }
        break;

        case IDM_LOGOUT_CANCEL:  // Остаться
        {
            // НЕМЕДЛЕННО СКРЫВАЕМ ДИАЛОГ
            isLogoutDialogVisible = false;

            // НЕМЕДЛЕННО СКРЫВАЕМ КНОПКИ
            ShowWindow(hLogoutConfirm, SW_HIDE);
            ShowWindow(hLogoutCancel, SW_HIDE);

            // Принудительно перерисовываем
            InvalidateRect(hWnd, NULL, TRUE);
        }
        break;

      

        // 🔵 ВОЙТИ

        // 🔵 ВОЙТИ / СМЕНИТЬ ПАРОЛЬ
        case 2001:
        {

            // ========== РЕЖИМ СБРОСА ПАРОЛЯ ==========
            if (isResetPasswordMode)
            {
                wchar_t code[10], newPass[100], confirmPass[100];

                GetWindowText(hEditCode, code, 10);
                GetWindowText(hEditNewPassword, newPass, 100);
                GetWindowText(hEditConfirmPassword, confirmPass, 100);

                if (wcslen(code) == 0 || wcslen(newPass) == 0 || wcslen(confirmPass) == 0)
                {
                    MessageBoxW(hWnd, L"Заполните все поля!", L"Ошибка", MB_ICONERROR);
                    break;
                }

                int userID = _wtoi(code);

                // Проверка на 6-значный ID
                if (userID < 100000 || userID > 999999)
                {
                    MessageBoxW(hWnd, L"ID должен быть 6-значным числом (100000-999999)!",
                        L"Ошибка", MB_ICONERROR);
                    break;
                }

                // Проверка длины пароля
                if (wcslen(newPass) < 4)
                {
                    MessageBoxW(hWnd, L"Пароль должен быть не менее 4 символов!",
                        L"Ошибка", MB_ICONERROR);
                    break;
                }

                // Проверка совпадения паролей
                if (wcscmp(newPass, confirmPass) != 0)
                {
                    MessageBoxW(hWnd, L"Пароли не совпадают!", L"Ошибка", MB_ICONERROR);
                    break;
                }

                // Сбрасываем пароль
                if (ResetPassword(userID, newPass))
                {
                    MessageBoxW(hWnd, L"Пароль успешно изменен!\nТеперь войдите с новым паролем.",
                        L"Успех", MB_OK);

                    // Возвращаемся в режим входа
                    isResetPasswordMode = false;
                    isLoginMode = true;

                    // Скрываем поля сброса
                    ShowWindow(hEditNewPassword, SW_HIDE);
                    ShowWindow(hEditConfirmPassword, SW_HIDE);
                    ShowWindow(hEditCode, SW_HIDE);

                    // Показываем поля входа
                    ShowWindow(hEditLogin, SW_SHOW);
                    ShowWindow(hEditPassword, SW_SHOW);

                    // Меняем текст кнопки обратно
                    SetWindowText(hBtnLogin, L"Войти");

                    SetWindowText(hEditLogin, L"");
                    SetWindowText(hEditPassword, L"");
                    SetWindowText(hEditCode, L"");

                    SetFocus(hEditLogin);
                    InvalidateRect(hWnd, NULL, TRUE);
                }
                else
                {
                    MessageBoxW(hWnd, L"Пользователь с таким ID не найден!", L"Ошибка", MB_ICONERROR);
                }

                break;
            }

            // ========== РЕЖИМ СМЕНЫ ПАРОЛЯ ==========
            if (isChangePasswordMode)
            {
                wchar_t oldPass[100], newPass[100], confirmPass[100];

                GetWindowText(hEditPassword, oldPass, 100);
                GetWindowText(hEditNewPassword, newPass, 100);
                GetWindowText(hEditConfirmPassword, confirmPass, 100);

                // Проверка заполнения полей
                if (wcslen(oldPass) == 0 || wcslen(newPass) == 0 || wcslen(confirmPass) == 0)
                {
                    MessageBoxW(hWnd, L"Заполните все поля!", L"Ошибка", MB_ICONERROR);
                    break;
                }

                // Проверка совпадения новых паролей
                if (wcscmp(newPass, confirmPass) != 0)
                {
                    MessageBoxW(hWnd, L"Новые пароли не совпадают!", L"Ошибка", MB_ICONERROR);
                    break;
                }

                // Проверка старого пароля
                if (wcscmp(oldPass, currentUser.password.c_str()) != 0)
                {
                    MessageBoxW(hWnd, L"Неверный старый пароль!", L"Ошибка", MB_ICONERROR);
                    break;
                }

                // Смена пароля
                if (ChangePassword(currentUser.userID, oldPass, newPass))
                {
                    MessageBoxW(hWnd, L"Пароль успешно изменен!", L"Успех", MB_OK);

                    // Закрываем меню
                    isAuthMenuVisible = false;
                    isChangePasswordMode = false;
                    isLoginMode = true;

                    // Очищаем поля
                    SetWindowText(hEditPassword, L"");
                    SetWindowText(hEditNewPassword, L"");
                    SetWindowText(hEditConfirmPassword, L"");

                    // Скрываем все поля
                    ShowWindow(hEditPassword, SW_HIDE);
                    ShowWindow(hEditNewPassword, SW_HIDE);
                    ShowWindow(hEditConfirmPassword, SW_HIDE);
                    ShowWindow(hBtnLogin, SW_HIDE);
                    ShowWindow(hBtnCancel, SW_HIDE);
                    ShowWindow(hEditLogin, SW_HIDE);
                    ShowWindow(hEditCode, SW_HIDE);

                    InvalidateRect(hWnd, NULL, TRUE);
                }
                else
                {
                    MessageBoxW(hWnd, L"Ошибка смены пароля!", L"Ошибка", MB_ICONERROR);
                }

                break; // ВАЖНО: выходим после обработки смены пароля
            }

            // ========== РЕЖИМ ВХОДА / РЕГИСТРАЦИИ ==========
            wchar_t login[100], pass[100], code[10];

            GetWindowText(hEditLogin, login, 100);
            GetWindowText(hEditPassword, pass, 100);
            GetWindowText(hEditCode, code, 10);

            if (wcslen(login) == 0 || wcslen(pass) == 0)
            {
                MessageBoxW(hWnd, L"Заполните все поля!", L"Ошибка", MB_ICONWARNING);
                break;
            }
            
            // ========== РЕЖИМ ВХОДА ==========
            if (isLoginMode)
            {
                User user;
                if (LoginUserByNickname(login, pass, user))
                {
                 
                    isAuthorized = true;
                    currentUser = user;
                    UpdateMainMenuStats();
                    /*CheckAchievements();*/


                    // После успешного входа (в блоке if (LoginUserByNickname(...)))
                    if (currentUser.isExpert) {
                        // Эксперт - показываем и активируем кнопку
                        EnableWindow(hButtonStatistic, TRUE);
                        ShowWindow(hButtonStatistic, SW_SHOW);  // ← ПОКАЗЫВАЕМ кнопку
                    }
                    else {
                        // Обычный пользователь - скрываем и блокируем
                        EnableWindow(hButtonStatistic, FALSE);
                        ShowWindow(hButtonStatistic, SW_HIDE);  // ← СКРЫВАЕМ кнопку
                    }

                    // 🔥 ОТЛАДКА - проверяем, что загрузилось
                    std::wcout << L"========== ДАННЫЕ ПОЛЬЗОВАТЕЛЯ ==========\n";
                    std::wcout << L"Nickname: " << currentUser.nickname << L"\n";
                    std::wcout << L"UserID: " << currentUser.userID << L"\n";
                    std::wcout << L"CompletedOne: " << currentUser.completedTasksOne << L"\n";
                    std::wcout << L"CompletedTwo: " << currentUser.completedTasksTwo << L"\n";
                    std::wcout << L"CompletedThree: " << currentUser.completedTasksThree << L"\n";
                    std::wcout << L"CompletedFour: " << currentUser.completedTasksFour << L"\n";
                    std::wcout << L"========================================\n";

                    SetWindowText(hEditLogin, L"");
                    SetWindowText(hEditPassword, L"");
                    SetWindowText(hEditCode, L"");

                    // Обновляем текст кнопки
                    wchar_t buttonText[200];
                    swprintf_s(buttonText, L"%s (ID: %d)", user.nickname.c_str(), user.userID);
                    SetWindowText(hButtonNickname, buttonText);

                    // Скрываем меню
                    isAuthMenuVisible = false;
                    ShowWindow(hEditLogin, SW_HIDE);
                    ShowWindow(hEditPassword, SW_HIDE);
                    ShowWindow(hEditCode, SW_HIDE);
                    ShowWindow(hBtnLogin, SW_HIDE);
                    ShowWindow(hBtnCancel, SW_HIDE);

                    // 🔥 ДОБАВИТЬ: Обновляем ник в уже открытом игровом окне
                    if (hGameWindow && IsWindow(hGameWindow))
                    {
                        SendMessage(hGameWindow, WM_UPDATE_USER, 0, (LPARAM)&currentUser);
                    }


                    // 🔥 ВЫПОЛНЯЕМ СОХРАНЕННОЕ ДЕЙСТВИЕ
                    if (requestedAction == 1 && !hStartWindow)
                    {
                        hStartWindow = CreateStartWindow(nullptr);
                    }
                    else if (requestedAction == 2 && !hGameWindow)
                    {
                        hGameWindow = CreateGameWindow(&currentUser);  // 👈 ИЗМЕНИТЬ
                    }
                    else if (requestedAction == 3 && !hStatisticWindow)
                    {
                        hStatisticWindow = CreateStatisticWindow(hWnd);
                    }

                    // Сбрасываем запрошенное действие
                    requestedAction = 0;

                    // 🔥 УДАЛЯЕМ MessageBox
                    // MessageBoxW(hWnd, L"Добро пожаловать!", L"Успешный вход", MB_OK);

                    InvalidateRect(hWnd, NULL, TRUE);
                }
                else
                {
                    MessageBoxW(hWnd, L"Неверный никнейм или пароль!\n\nЕсли у вас нет аккаунта, нажмите TAB для переключения на регистрацию.",
                        L"Ошибка входа", MB_ICONERROR);
                }
            }
            else
            {
                // ========== РЕЖИМ РЕГИСТРАЦИИ ==========
                int userID = _wtoi(code);

                // Проверка на 6-значный ID
                if (userID < 100000 || userID > 999999)
                {
                    MessageBoxW(hWnd, L"ID должен быть 6-значным числом (100000-999999)!",
                        L"Ошибка регистрации", MB_ICONERROR);
                    break;
                }

                // Проверка длины пароля
                if (wcslen(pass) < 4)
                {
                    MessageBoxW(hWnd, L"Пароль должен быть не менее 4 символов!",
                        L"Ошибка регистрации", MB_ICONERROR);
                    break;
                }

                // Проверка никнейма
                if (wcslen(login) < 2)
                {
                    MessageBoxW(hWnd, L"Никнейм должен быть не менее 2 символов!",
                        L"Ошибка регистрации", MB_ICONERROR);
                    break;
                }
                
                // Регистрируем пользователя
                if (RegisterUser(userID, login, pass))
                {
                    MessageBoxW(hWnd, L"Регистрация успешна!\nТеперь войдите в систему.",
                        L"Успех", MB_OK);

                    // Переключаемся в режим входа
                    isLoginMode = true;
                    ShowWindow(hEditCode, SW_HIDE);
                    SetWindowText(hEditLogin, L"");
                    SetWindowText(hEditPassword, L"");
                    SetWindowText(hEditCode, L"");
                    SetFocus(hEditLogin);
                    InvalidateRect(hWnd, NULL, TRUE);
                }
                else
                {
                    if (UserExists(userID))
                    {
                        MessageBoxW(hWnd, L"Пользователь с таким ID уже существует!\nПопробуйте другой ID.",
                            L"Ошибка регистрации", MB_ICONERROR);
                    }
                    else if (UserExistsByNickname(login))
                    {
                        MessageBoxW(hWnd, L"Пользователь с таким никнеймом уже существует!\nВыберите другой никнейм.",
                            L"Ошибка регистрации", MB_ICONERROR);
                    }
                    else
                    {
                        MessageBoxW(hWnd, L"Ошибка регистрации. Проверьте введенные данные.",
                            L"Ошибка", MB_ICONERROR);
                    }
                }
            }
        }
        break;


        // 🔵 ОТМЕНА
// 🔵 ОТМЕНА
// 🔵 ОТМЕНА
// 🔵 ОТМЕНА
case 2002: // отмена / выйти
{
    if (isResetPasswordMode)
    {
        // 🔥 Возвращаемся в режим входа
        isResetPasswordMode = false;
        isLoginMode = true;
        requestedAction = 0;

        // Скрываем поля сброса
        ShowWindow(hEditNewPassword, SW_HIDE);
        ShowWindow(hEditConfirmPassword, SW_HIDE);
        ShowWindow(hEditCode, SW_HIDE);

        // Показываем поля входа
        ShowWindow(hEditLogin, SW_SHOW);
        ShowWindow(hEditPassword, SW_SHOW);

        // Меняем текст кнопки обратно
        SetWindowText(hBtnLogin, L"Войти");
        SetWindowText(hBtnCancel, L"Отмена");

        // Очищаем поля
        SetWindowText(hEditLogin, L"");
        SetWindowText(hEditPassword, L"");
        SetWindowText(hEditCode, L"");
        SetWindowText(hEditNewPassword, L"");
        SetWindowText(hEditConfirmPassword, L"");

        SetFocus(hEditLogin);
        InvalidateRect(hWnd, NULL, TRUE);
    }
    else if (isChangePasswordMode)
    {
        // Возвращаемся в режим входа
        isChangePasswordMode = false;
        isLoginMode = true;

        // Скрываем поля смены пароля
        ShowWindow(hEditNewPassword, SW_HIDE);
        ShowWindow(hEditConfirmPassword, SW_HIDE);

        // Показываем поля входа
        ShowWindow(hEditLogin, SW_SHOW);
        ShowWindow(hEditPassword, SW_SHOW);

        // Меняем текст кнопки
        SetWindowText(hBtnLogin, L"Войти");
        SetWindowText(hBtnCancel, L"Отмена");

        SetWindowText(hEditLogin, L"");
        SetWindowText(hEditPassword, L"");

        SetFocus(hEditLogin);
        InvalidateRect(hWnd, NULL, TRUE);
    }
    else
    {
        // Закрываем меню
        isAuthMenuVisible = false;
        authMenuAlpha = 0;

        // Скрываем все поля
        ShowWindow(hEditLogin, SW_HIDE);
        ShowWindow(hEditPassword, SW_HIDE);
        ShowWindow(hEditCode, SW_HIDE);
        ShowWindow(hEditNewPassword, SW_HIDE);
        ShowWindow(hEditConfirmPassword, SW_HIDE);
        ShowWindow(hBtnLogin, SW_HIDE);
        ShowWindow(hBtnCancel, SW_HIDE);

        KillTimer(hWnd, 2);
        InvalidateRect(hWnd, NULL, TRUE);
    }
}
break;


        case IDM_START:
        {
            if (!isAuthorized)
            {
                // Сохраняем запрошенное действие
                requestedAction = 1;

                // Открываем меню авторизации
                isAuthMenuVisible = true;
                authMenuAlpha = 255;

                // Сбрасываем режим в режим входа
                isLoginMode = true;
                isChangePasswordMode = false;

                // Скрываем поля смены пароля
                ShowWindow(hEditNewPassword, SW_HIDE);
                ShowWindow(hEditConfirmPassword, SW_HIDE);
                ShowWindow(hEditCode, SW_HIDE);

                // Показываем поля входа
                ShowWindow(hEditLogin, SW_SHOW);
                ShowWindow(hEditPassword, SW_SHOW);
                ShowWindow(hBtnLogin, SW_SHOW);
                ShowWindow(hBtnCancel, SW_SHOW);

                SetFocus(hEditLogin);

                InvalidateRect(hWnd, NULL, TRUE);
            }
            else if (!hStartWindow)
            {
                hStartWindow = CreateStartWindow(nullptr);
            }
        }
        break;

        case IDM_LEVELS:
        {
            if (!isAuthorized)
            {
                // Сохраняем запрошенное действие
                requestedAction = 2;

                // Открываем меню авторизации
                isAuthMenuVisible = true;
                authMenuAlpha = 255;

                // Сбрасываем режим в режим входа
                isLoginMode = true;
                isChangePasswordMode = false;

                // Скрываем поля смены пароля
                ShowWindow(hEditNewPassword, SW_HIDE);
                ShowWindow(hEditConfirmPassword, SW_HIDE);
                ShowWindow(hEditCode, SW_HIDE);

                // Показываем поля входа
                ShowWindow(hEditLogin, SW_SHOW);
                ShowWindow(hEditPassword, SW_SHOW);
                ShowWindow(hBtnLogin, SW_SHOW);
                ShowWindow(hBtnCancel, SW_SHOW);

                SetFocus(hEditLogin);

                InvalidateRect(hWnd, NULL, TRUE);
            }
            else
            {
                // ✅ ПРИНУДИТЕЛЬНО УНИЧТОЖАЕМ СТАРОЕ ОКНО
                if (hGameWindow && IsWindow(hGameWindow))
                {
                    DestroyWindow(hGameWindow);
                    hGameWindow = nullptr;
                }

                // ✅ ВСЕГДА СОЗДАЁМ НОВОЕ
                hGameWindow = CreateGameWindow(&currentUser);
            }
        }
        break;

        case IDM_STATISTICS:
        {
            if (!isAuthorized)
            {
                // Сохраняем запрошенное действие
                requestedAction = 3;

                // Открываем меню авторизации
                isAuthMenuVisible = true;
                authMenuAlpha = 255;

                // Сбрасываем режим в режим входа
                isLoginMode = true;
                isChangePasswordMode = false;

                // Скрываем поля смены пароля
                ShowWindow(hEditNewPassword, SW_HIDE);
                ShowWindow(hEditConfirmPassword, SW_HIDE);
                ShowWindow(hEditCode, SW_HIDE);

                // Показываем поля входа
                ShowWindow(hEditLogin, SW_SHOW);
                ShowWindow(hEditPassword, SW_SHOW);
                ShowWindow(hBtnLogin, SW_SHOW);
                ShowWindow(hBtnCancel, SW_SHOW);

                SetFocus(hEditLogin);

                InvalidateRect(hWnd, NULL, TRUE);
            }
            else if (!currentUser.isExpert)  // 🔥 ДОБАВИТЬ ПРОВЕРКУ НА ЭКСПЕРТА
            {
                MessageBoxW(hWnd, L"Статистика доступна только экспертам!\nОбратитесь к администратору для получения прав эксперта.",
                    L"Доступ запрещён", MB_ICONINFORMATION);
                break;
            }
            else if (!hStatisticWindow)
            {
                hStatisticWindow = CreateStatisticWindow(hWnd);
            }
            break;
        }
        break;;



        case IDM_NICKNAME:
        {
            if (isAuthorized)
            {
                // Открываем диалог выхода
                isLogoutDialogVisible = true;
                ShowWindow(hLogoutConfirm, SW_SHOW);  // Сразу показываем кнопки
                ShowWindow(hLogoutCancel, SW_SHOW);
                InvalidateRect(hWnd, NULL, TRUE);
                break;
            }

            // 🔥 Если уже в режиме смены пароля - игнорируем
            if (isChangePasswordMode)
                break;

            // МГНОВЕННОЕ ОТКРЫТИЕ МЕНЮ АВТОРИЗАЦИИ
            isAuthMenuVisible = true;
            authMenuAlpha = 255;  // ← ИЗМЕНЕНО: сразу 255 вместо 0

            // Сбрасываем режим в режим входа
            isLoginMode = true;
            isChangePasswordMode = false;
            selectedButton = 0; // 🔥 Сбрасываем выбор кнопки

            // 🔥 Скрываем поля смены пароля
            ShowWindow(hEditNewPassword, SW_HIDE);
            ShowWindow(hEditConfirmPassword, SW_HIDE);

            // Скрываем поле ID
            ShowWindow(hEditCode, SW_HIDE);

            // Показываем поля входа
            ShowWindow(hEditLogin, SW_SHOW);
            ShowWindow(hEditPassword, SW_SHOW);
            ShowWindow(hBtnLogin, SW_SHOW);
            ShowWindow(hBtnCancel, SW_SHOW);

            SetFocus(hEditLogin);
            // SetTimer(hWnd, 2, 10, NULL); // ← УДАЛИТЬ эту строку

            InvalidateRect(hWnd, NULL, TRUE); // ← ДОБАВИТЬ для немедленной перерисовки
        }
        break;

        case IDM_DOCUMENTATION:
            isInfoMode = !isInfoMode;

            if (isInfoMode)
            {
                SetWindowText(hButtonSections, L"Закрыть инф меню");
            }
            else
            {
                SetWindowText(hButtonSections, L"Информационное меню");
            }
            visibleChars = 0; // 🔥 ОБЯЗАТЕЛЬНО
            InvalidateRect(hWnd, NULL, TRUE);
            break;

        case IDM_EXIT:
        {
            // Открываем диалог выхода из приложения
            isExitDialogVisible = true;
            InvalidateRect(hWnd, NULL, TRUE);
            break;
        }
            }
        }
        break;

    case EN_CHANGE:
    {
        if (HIWORD(wParam) == EN_CHANGE)
        {
            if ((HWND)lParam == hEditCode)
            {
                wchar_t buffer[10];
                GetWindowText(hEditCode, buffer, 10);

                // Проверяем, что все символы - цифры
                bool allDigits = true;
                for (int i = 0; buffer[i]; i++)
                {
                    if (!iswdigit(buffer[i]))
                    {
                        allDigits = false;
                        break;
                    }
                }

                if (!allDigits && wcslen(buffer) > 0)
                {
                    // Удаляем последний нецифровой символ
                    buffer[wcslen(buffer) - 1] = L'\0';
                    SetWindowText(hEditCode, buffer);
                }

                // Ограничиваем длину 6 цифрами
                if (wcslen(buffer) > 6)
                {
                    buffer[6] = L'\0';
                    SetWindowText(hEditCode, buffer);
                }
            }
        }
    }
    break; 
    
    case WM_KEYDOWN:
    {
        if (isLogoutDialogVisible)
        {
            if (wParam == VK_ESCAPE)
            {
                // НЕМЕДЛЕННО ЗАКРЫВАЕМ
                isLogoutDialogVisible = false;

                ShowWindow(hLogoutConfirm, SW_HIDE);
                ShowWindow(hLogoutCancel, SW_HIDE);

                InvalidateRect(hWnd, NULL, TRUE);
                return 0;
            }
            else if (wParam == VK_RETURN)
            {
                // Нажимаем активную кнопку
                SendMessage(hWnd, WM_COMMAND, IDM_LOGOUT_CANCEL, 0);
                return 0;
            }
            // Блокируем все остальные клавиши
            return 0;
        }  // ← ЭТА СКОБКА БЫЛА ПРОПУЩЕНА!

        // 🔥 НАВИГАЦИЯ СТРЕЛКАМИ ДЛЯ РЕЖИМА СМЕНЫ ПАРОЛЯ
        if (isAuthMenuVisible && isChangePasswordMode)
        {
            if (wParam == VK_LEFT || wParam == VK_RIGHT)
            {
                // Переключаем выбор кнопки (0 - Смена пароля, 1 - Выйти)
                selectedButton = (selectedButton == 0) ? 1 : 0;
                InvalidateRect(hWnd, NULL, TRUE);
                return 0;
            }
            else if (wParam == VK_RETURN)
            {
                // Нажимаем выбранную кнопку
                if (selectedButton == 0)
                {
                    SendMessage(hWnd, WM_COMMAND, 2001, 0);
                }
                else if (selectedButton == 1)
                {
                    isAuthMenuVisible = false;
                    isChangePasswordMode = false;
                    authMenuAlpha = 0;

                    ShowWindow(hEditLogin, SW_HIDE);
                    ShowWindow(hEditPassword, SW_HIDE);
                    ShowWindow(hEditCode, SW_HIDE);
                    ShowWindow(hEditNewPassword, SW_HIDE);
                    ShowWindow(hEditConfirmPassword, SW_HIDE);
                    ShowWindow(hBtnLogin, SW_HIDE);
                    ShowWindow(hBtnCancel, SW_HIDE);

                    KillTimer(hWnd, 2);
                    InvalidateRect(hWnd, NULL, TRUE);
                }
                return 0;
            }
        }

        // Обычная обработка клавиш
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    break;


    case WM_LBUTTONDOWN:
    {
        HWND hClicked = ChildWindowFromPoint(hWnd, { LOWORD(lParam), HIWORD(lParam) });

        // 🔥 Если диалог выхода активен, игнорируем все клики кроме кнопок диалога
        if (isLogoutDialogVisible)
        {
            // Проверяем, не кликнули ли по кнопкам диалога
            if (hClicked != hLogoutConfirm && hClicked != hLogoutCancel)
                return 0;
        }


        if (hClicked == hStaticText)
            return 0; // игнор


        if (isAuthMenuVisible && !isChangePasswordMode && !isResetPasswordMode && !isAuthorized)
        {
            int mx = LOWORD(lParam);
            int my = HIWORD(lParam);

            RECT menuRect = GetAuthMenuRect(hWnd);
            RECT forgotRect = {
                menuRect.left + 150,
                menuRect.top + 190,
                menuRect.right - 20,
                menuRect.top + 210
            };

            // Проверяем клик по ссылке "Забыли пароль?"
            if (mx >= forgotRect.left && mx <= forgotRect.right &&
                my >= forgotRect.top && my <= forgotRect.bottom)
            {
                // Переключаемся в режим сброса пароля
                isResetPasswordMode = true;
                isAuthMenuVisible = true;
                isLoginMode = false;
                isChangePasswordMode = false;

                // 🔥 СНАЧАЛА СКРЫВАЕМ ВСЕ ПОЛЯ
                ShowWindow(hEditLogin, SW_HIDE);
                ShowWindow(hEditPassword, SW_HIDE);
                ShowWindow(hEditCode, SW_HIDE);
                ShowWindow(hEditNewPassword, SW_HIDE);
                ShowWindow(hEditConfirmPassword, SW_HIDE);

                // Показываем поля сброса пароля
                ShowWindow(hEditCode, SW_SHOW);
                ShowWindow(hEditNewPassword, SW_SHOW);
                ShowWindow(hEditConfirmPassword, SW_SHOW);

                SetWindowText(hEditCode, L"");
                SetWindowText(hEditNewPassword, L"");
                SetWindowText(hEditConfirmPassword, L"");

                // Меняем текст кнопок
                SetWindowText(hBtnLogin, L"Сбросить пароль");
                SetWindowText(hBtnCancel, L"Отмена");  // 🔥 Меняем на "Отмена"
                ShowWindow(hBtnLogin, SW_SHOW);
                ShowWindow(hBtnCancel, SW_SHOW);

                SetFocus(hEditCode);
                InvalidateRect(hWnd, NULL, TRUE);
                return 0;
            }
        }

        // 🔥 Обработка кликов по нижней панели для режима смены пароля (только)
        if (isAuthMenuVisible && isChangePasswordMode)
        {
            int mx = LOWORD(lParam);
            int my = HIWORD(lParam);

            RECT menuRect = GetAuthMenuRect(hWnd);
            RECT hintRect = {
                menuRect.left,
                menuRect.bottom - 40,
                menuRect.right,
                menuRect.bottom
            };

            // Определяем тексты
            const wchar_t* leftText = L"Смена пароля";
            const wchar_t* exitText = L"Выйти";

            SIZE szLeft, szExit, szSpace;
            HDC hdc = GetDC(hWnd);
            HFONT hFont = CreateFontW(18, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS,
                CLEARTYPE_QUALITY, VARIABLE_PITCH, L"Segoe UI");
            HFONT oldFont = (HFONT)SelectObject(hdc, hFont);

            GetTextExtentPoint32(hdc, leftText, lstrlen(leftText), &szLeft);
            GetTextExtentPoint32(hdc, exitText, lstrlen(exitText), &szExit);
            GetTextExtentPoint32(hdc, L"  ", 2, &szSpace);

            int totalWidth = szLeft.cx + szSpace.cx + szExit.cx;
            int centerX = (hintRect.left + hintRect.right) / 2;
            int x = centerX - totalWidth / 2;
            int y = hintRect.top + 10;

            // Проверяем клик по левому тексту (Смена пароля)
            RECT leftRect = { x, y, x + szLeft.cx, y + szLeft.cy };
            if (mx >= leftRect.left && mx <= leftRect.right &&
                my >= leftRect.top && my <= leftRect.bottom)
            {
                // Имитируем нажатие кнопки (Сменить пароль)
                SendMessage(hWnd, WM_COMMAND, 2001, 0);
                SelectObject(hdc, oldFont);
                DeleteObject(hFont);
                ReleaseDC(hWnd, hdc);
                return 0;
            }

            // Проверяем клик по "Выйти"
            RECT exitRect = { x + szLeft.cx + szSpace.cx, y,
                              x + szLeft.cx + szSpace.cx + szExit.cx, y + szExit.cy };
            if (mx >= exitRect.left && mx <= exitRect.right &&
                my >= exitRect.top && my <= exitRect.bottom)
            {
                // Выход из меню авторизации
                isAuthMenuVisible = false;
                isChangePasswordMode = false;
                authMenuAlpha = 0;

                ShowWindow(hEditLogin, SW_HIDE);
                ShowWindow(hEditPassword, SW_HIDE);
                ShowWindow(hEditCode, SW_HIDE);
                ShowWindow(hEditNewPassword, SW_HIDE);
                ShowWindow(hEditConfirmPassword, SW_HIDE);
                ShowWindow(hBtnLogin, SW_HIDE);
                ShowWindow(hBtnCancel, SW_HIDE);

                KillTimer(hWnd, 2);
                InvalidateRect(hWnd, NULL, TRUE);

                SelectObject(hdc, oldFont);
                DeleteObject(hFont);
                ReleaseDC(hWnd, hdc);
                return 0;
            }

            SelectObject(hdc, oldFont);
            DeleteObject(hFont);
            ReleaseDC(hWnd, hdc);
        }

    }
    break;

    
    case WM_ACTIVATE:
    {
        if (LOWORD(wParam) == WA_INACTIVE)
        {
            // Проверяем, не является ли новое окно MessageBox
            HWND hActive = GetActiveWindow();

            // если нет активного окна — тогда сбрасываем
            if (hActive == NULL)
            {
                isInfoMode = false;
                InvalidateRect(hWnd, NULL, TRUE);
            }
        }
    }
    break;

    case WM_CTLCOLORSTATIC:
    {
        HDC hdcStatic = (HDC)wParam;
        SetTextColor(hdcStatic, RGB(255, 255, 255));
        SetBkMode(hdcStatic, TRANSPARENT);
        return (INT_PTR)GetStockObject(NULL_BRUSH);
    }
    break;


    case WM_TIMER:
    {
        // 🔥 ОБНОВЛЕНИЕ ЧАСТИЦ (добавляем в начало, чтобы частицы обновлялись постоянно)
        // Обновляем частицы для всех таймеров, но лучше делать это в основном таймере
        if (wParam == 1)  // Ваш основной таймер (60 мс)
        {
            RECT clientRect;
            GetClientRect(hWnd, &clientRect);
        }

        // Обработка переключения режимов (TAB) - для режима входа/регистрации
        if (isAuthMenuVisible && !isChangePasswordMode && !isResetPasswordMode)
        {
            static bool prevTab = false;
            bool nowTab = (GetAsyncKeyState(VK_TAB) & 0x8000) != 0;

            if (nowTab && !prevTab)
            {
                isLoginMode = !isLoginMode;

                if (isLoginMode)
                {
                    ShowWindow(hEditCode, SW_HIDE);
                    SetWindowText(hEditCode, L"");
                }
                else
                {
                    ShowWindow(hEditCode, SW_SHOW);
                }

                InvalidateRect(hWnd, NULL, TRUE);
            }
            prevTab = nowTab;
        }

        static DWORD lastLayoutCheck = 0;
        DWORD now = GetTickCount();
        if (now - lastLayoutCheck > 100)
        {
            // Проверяем, изменилась ли раскладка
            HKL newLayout = GetKeyboardLayout(0);
            if (newLayout != currentKeyboardLayout)
            {
                currentKeyboardLayout = newLayout;
                InvalidateRect(hWnd, NULL, TRUE);
            }
            lastLayoutCheck = now;
        }

        // 🔥 Обработка Enter для кнопки "Сбросить пароль" в режиме сброса пароля
        if (isAuthMenuVisible && isResetPasswordMode)
        {
            static bool prevEnter = false;
            bool nowEnter = (GetAsyncKeyState(VK_RETURN) & 0x8000) != 0;

            if (nowEnter && !prevEnter)
            {
                // Сбросить пароль
                SendMessage(hWnd, WM_COMMAND, 2001, 0);
            }
            prevEnter = nowEnter;
        }

        // 🔥 Обработка Enter для режима смены пароля
        if (isAuthMenuVisible && isChangePasswordMode)
        {
            static bool prevEnter = false;
            bool nowEnter = (GetAsyncKeyState(VK_RETURN) & 0x8000) != 0;

            if (nowEnter && !prevEnter && selectedButton != -1)
            {
                if (selectedButton == 0)
                {
                    // Сменить пароль
                    SendMessage(hWnd, WM_COMMAND, 2001, 0);
                }
                else if (selectedButton == 1)
                {
                    // Выйти
                    isAuthMenuVisible = false;
                    isChangePasswordMode = false;
                    authMenuAlpha = 0;

                    ShowWindow(hEditLogin, SW_HIDE);
                    ShowWindow(hEditPassword, SW_HIDE);
                    ShowWindow(hEditCode, SW_HIDE);
                    ShowWindow(hEditNewPassword, SW_HIDE);
                    ShowWindow(hEditConfirmPassword, SW_HIDE);
                    ShowWindow(hBtnLogin, SW_HIDE);
                    ShowWindow(hBtnCancel, SW_HIDE);

                    KillTimer(hWnd, 2);
                    InvalidateRect(hWnd, NULL, TRUE);
                }
            }
            prevEnter = nowEnter;
        }

        // Анимация градиента (обновляем только для таймера 1)
        if (wParam == 1)
        {
            static DWORD lastTime = GetTickCount();
            now = GetTickCount();
            gradientOffset += (now - lastTime) / 5;
            lastTime = now;
        }

        // Анимация меню авторизации
        if (wParam == 2)
        {
            if (isAuthMenuVisible)
                authMenuAlpha = 255;
            else
            {
                authMenuAlpha = max(authMenuAlpha - 20, 0);
                if (authMenuAlpha == 0)
                    KillTimer(hWnd, 2);
            }
        }

        // Перерисовываем окно
        InvalidateRect(hWnd, NULL, FALSE);
    }
    break;

    // В MainMenuWndProc:
case WM_UPDATE_STATS:
    UpdateMainMenuStats();
    break;

case WM_DRAWITEM:
{
    LPDRAWITEMSTRUCT pdis = (LPDRAWITEMSTRUCT)lParam;
    if (!pdis || pdis->CtlType != ODT_BUTTON) break;

    RECT rc;
    GetClientRect(pdis->hwndItem, &rc);

    int width = rc.right - rc.left;
    int height = rc.bottom - rc.top;

    bool isEnabled = IsWindowEnabled(pdis->hwndItem);

    // 👉 1. ФОН (локальные координаты!)
    if (backgroundImage && backgroundImage->GetLastStatus() == Ok)
    {
        Graphics graphics(pdis->hDC);

        UINT imgWidth = backgroundImage->GetWidth();
        UINT imgHeight = backgroundImage->GetHeight();

        float scale = max(
            (float)width / imgWidth,
            (float)height / imgHeight
        );

        UINT newWidth = (UINT)(imgWidth * scale);
        UINT newHeight = (UINT)(imgHeight * scale);

        int offsetX = -((int)newWidth - width) / 2;
        int offsetY = -((int)newHeight - height) / 2;

        Rect destRect(offsetX, offsetY, newWidth, newHeight);
        graphics.DrawImage(backgroundImage, destRect);
    }

    // 👉 2. hover
    POINT pt;
    GetCursorPos(&pt);
    ScreenToClient(pdis->hwndItem, &pt);

    RECT rcLocal = { 0, 0, width, height };
    bool isHover = PtInRect(&rcLocal, pt);

    // 🔥 Если диалог выхода активен, отключаем hover на главных кнопках
    if (isExitDialogVisible)
    {
        if (pdis->CtlID != IDM_EXIT_CONFIRM && pdis->CtlID != IDM_EXIT_CANCEL)
            isHover = false;
    }

    if (isLogoutDialogVisible)
    {
        if (pdis->CtlID != IDM_LOGOUT_CONFIRM && pdis->CtlID != IDM_LOGOUT_CANCEL)
            isHover = false;
    }

    // ❗ блокируем hover если открыто окно авторизации
// ❗ блокируем hover только если меню авторизации ВИДИМО
    if (isAuthMenuVisible && authMenuAlpha > 0)
    {
        if (pdis->CtlID != 2001 && pdis->CtlID != 2002)
            isHover = false;
    }

    int radius = 20;
    if (pdis->CtlID == 2001 || pdis->CtlID == 2002)
        radius = 15;

    // 👉 3. ОТРИСОВКА КНОПКИ (с логикой для статистики)
    if (isHover && isEnabled)
    {
        // 🔥 Для кнопки статистики - проверяем эксперт ли пользователь
        bool skipGradient = false;
        if (pdis->CtlID == IDM_STATISTICS && (!isAuthorized || !currentUser.isExpert))
        {
            skipGradient = true;
        }

        if (skipGradient)
        {
            // Заблокированная статистика - серый фон
            HBRUSH hBrush = CreateSolidBrush(RGB(100, 100, 100));
            HPEN hPen = CreatePen(PS_SOLID, 2, RGB(100, 100, 100));
            HGDIOBJ oldBrush = SelectObject(pdis->hDC, hBrush);
            HGDIOBJ oldPen = SelectObject(pdis->hDC, hPen);
            RoundRect(pdis->hDC, 0, 0, width, height, radius, radius);
            SelectObject(pdis->hDC, oldBrush);
            SelectObject(pdis->hDC, oldPen);
            DeleteObject(hBrush);
            DeleteObject(hPen);
        }
        else
        {
            // Обычный градиент для активных кнопок
            TRIVERTEX vertex[2];
            GRADIENT_RECT gRect = { 0, 1 };

            vertex[0].x = 0;
            vertex[0].y = 0;

            vertex[1].x = width;
            vertex[1].y = height;

            float t = (sin(gradientOffset * 0.05f) + 1.0f) / 2.0f;

            int r1 = 255;
            int g1 = 180 + (int)(60 * t);
            int b1 = 0;

            int r2 = 255;
            int g2 = 100 + (int)(80 * t);
            int b2 = 0;

            vertex[0].Red = r1 << 8;
            vertex[0].Green = g1 << 8;
            vertex[0].Blue = b1 << 8;

            vertex[1].Red = r2 << 8;
            vertex[1].Green = g2 << 8;
            vertex[1].Blue = b2 << 8;

            HRGN hRgn = CreateRoundRectRgn(0, 0, width, height, radius, radius);
            HRGN hOldRgn = CreateRectRgn(0, 0, 0, 0);

            if (GetClipRgn(pdis->hDC, hOldRgn) != 1)
            {
                DeleteObject(hOldRgn);
                hOldRgn = NULL;
            }

            SelectClipRgn(pdis->hDC, hRgn);
            GradientFill(pdis->hDC, vertex, 2, &gRect, 1, GRADIENT_FILL_RECT_H);
            SelectClipRgn(pdis->hDC, hOldRgn);

            DeleteObject(hOldRgn);
            DeleteObject(hRgn);
        }
    }
    else
    {
        // 🔥 ВЫБОР ЦВЕТА ДЛЯ КНОПОК
        COLORREF bgColor;

        // Для кнопки статистики
        if (pdis->CtlID == IDM_STATISTICS)
        {
            if (isAuthorized && currentUser.isExpert)
            {
                // Эксперт - синий фон
                bgColor = RGB(0, 120, 215);
            }
            else
            {
                // Не эксперт - серый фон
                bgColor = RGB(120, 120, 120);
            }
        }
        // Для кнопки никнейма - синий
        else if (pdis->CtlID == IDM_NICKNAME)
        {
            bgColor = RGB(0, 120, 215);
        }
        // 🔥 ДЛЯ ВСЕХ ОСТАЛЬНЫХ ГЛАВНЫХ КНОПОК - СИНИЙ ФОН
        else
        {
            bgColor = RGB(0, 120, 215);  // ← ИЗМЕНЕНО С ОРАНЖЕВОГО НА СИНИЙ
        }

        HBRUSH hBrush = CreateSolidBrush(bgColor);
        HPEN hPen = CreatePen(PS_SOLID, 2, bgColor);
        HGDIOBJ oldBrush = SelectObject(pdis->hDC, hBrush);
        HGDIOBJ oldPen = SelectObject(pdis->hDC, hPen);
        RoundRect(pdis->hDC, 0, 0, width, height, radius, radius);
        SelectObject(pdis->hDC, oldBrush);
        SelectObject(pdis->hDC, oldPen);
        DeleteObject(hBrush);
        DeleteObject(hPen);
    }

    // 👉 рамка (без изменений)
    HPEN oldPen = (HPEN)SelectObject(pdis->hDC, hPenOrange);
    HBRUSH oldBrush = (HBRUSH)SelectObject(pdis->hDC, GetStockObject(NULL_BRUSH));
    RoundRect(pdis->hDC, 0, 0, width, height, 20, 20);
    SelectObject(pdis->hDC, oldBrush);
    SelectObject(pdis->hDC, oldPen);

    // 👉 текст
    const wchar_t* text = L"";

    switch (pdis->CtlID)
    {
    case IDM_START: text = L"Интерактивный тренажер"; break;
    case IDM_LEVELS: text = L"Выбор разделов"; break;

        // 🔥 ИЗМЕНЯЕМ ТЕКСТ ДЛЯ СТАТИСТИКИ
    case IDM_STATISTICS:
    {
        if (isEnabled)
        {
            // Кнопка активна - значит пользователь эксперт
            text = L"Статистика пользователей";
        }
        else
        {
            // Кнопка заблокирована
            if (isAuthorized && !currentUser.isExpert)
            {
                text = L"Статистика 🔒 (требуются права)";
            }
            else
            {
                text = L"Статистика 🔒 (недоступно)";
            }
        }
        break;
    }

    case IDM_DOCUMENTATION:
        text = isInfoMode ? L"Закрыть инф меню" : L"Информационное меню";
        break;

    case IDM_EXIT: text = L"Завершение работы"; break;

    case IDM_NICKNAME:
        if (isAuthorized && currentUser.userID > 0)
        {
            static wchar_t userText[200];
            swprintf_s(userText, L"%s (ID: %d)", currentUser.nickname.c_str(), currentUser.userID);
            text = userText;
        }
        else
        {
            text = L"Нажмите для авторизации";
        }
        break;

    case 2001:
        if (isResetPasswordMode)
            text = L"Сбросить пароль";
        else if (isChangePasswordMode)
            text = L"Сменить пароль";
        else
            text = isLoginMode ? L"Войти" : L"Регистрация";
        break;

    case 2002: text = L"Отмена"; break;
    case 1001: text = isAuthorized ? L"Выйти" : L"Войти"; break;
    case IDM_LOGOUT_CONFIRM: text = L"Завершить сеанс"; break;
    case IDM_LOGOUT_CANCEL: text = L"Отменить операцию"; break;
    case IDM_EXIT_CONFIRM: text = L"Выйти из приложения"; break;
    case IDM_EXIT_CANCEL: text = L"Отменить операцию"; break;
    }

    SetTextColor(pdis->hDC, RGB(0, 0, 0));
    SetBkMode(pdis->hDC, TRANSPARENT);
    DrawText(pdis->hDC, text, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    // 👉 затемнение (добавляем проверку для статистики)
    if ((isExitDialogVisible && pdis->CtlID != IDM_EXIT_CONFIRM && pdis->CtlID != IDM_EXIT_CANCEL) ||
        (isAuthMenuVisible && pdis->CtlID != 2001 && pdis->CtlID != 2002 && !isLogoutDialogVisible) ||
        (isLogoutDialogVisible && pdis->CtlID != IDM_LOGOUT_CONFIRM && pdis->CtlID != IDM_LOGOUT_CANCEL) ||
        (pdis->CtlID == IDM_STATISTICS && (!isAuthorized || !currentUser.isExpert)))  // 🔥 ДОБАВЛЯЕМ
    {
        HBRUSH hOverlay = CreateSolidBrush(RGB(50, 50, 50));

        int alpha = 150;
        if (pdis->CtlID == IDM_STATISTICS && (!isAuthorized || !currentUser.isExpert))
        {
            alpha = 100;
        }

        BLENDFUNCTION bf = {};
        bf.BlendOp = AC_SRC_OVER;
        bf.SourceConstantAlpha = alpha;

        RECT overlayRect = { 0, 0, width, height };

        HDC memDC = CreateCompatibleDC(pdis->hDC);
        HBITMAP bmp = CreateCompatibleBitmap(pdis->hDC, width, height);
        HBITMAP oldBmp = (HBITMAP)SelectObject(memDC, bmp);

        FillRect(memDC, &overlayRect, hOverlay);

        AlphaBlend(pdis->hDC, 0, 0, width, height, memDC, 0, 0, width, height, bf);

        SelectObject(memDC, oldBmp);
        DeleteObject(bmp);
        DeleteDC(memDC);
        DeleteObject(hOverlay);
    }

    return TRUE;
}

    
    case WM_ERASEBKGND:
        return 1;







    case WM_PAINT:
    {




        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);

        RECT clientRect;
        GetClientRect(hWnd, &clientRect);
        

        
        // 👉 1. Рисуем фон

        if (backgroundImage && backgroundImage->GetLastStatus() == Ok)
        {
            Graphics graphics(hdc);

            UINT imgWidth = backgroundImage->GetWidth();
            UINT imgHeight = backgroundImage->GetHeight();

            float scale = max(
                (float)clientRect.right / imgWidth,
                (float)clientRect.bottom / imgHeight
            );

            UINT newWidth = (UINT)(imgWidth * scale);
            UINT newHeight = (UINT)(imgHeight * scale);

            int offsetX = (clientRect.right - newWidth) / 2;
            int offsetY = (clientRect.bottom - newHeight) / 2;

            RectF destRect((float)offsetX, (float)offsetY, (float)newWidth, (float)newHeight);
            graphics.DrawImage(backgroundImage, destRect);
        }
       
        RECT textRect = { 300, 150, 1200, 800 };

        SetTextColor(hdc, RGB(255, 255, 255));
        SetBkMode(hdc, TRANSPARENT);
        if (isInfoMode)
        {
            const wchar_t* instructionText =
                L"📖 КАК ПОЛЬЗОВАТЬСЯ ТРЕНАЖЁРОМ:\n"
                L"\n"
                L"1️⃣   Авторизуйтесь\n"
                L"   Нажмите кнопку 'Авторизоваться' в правом верхнем углу. Введите никнейм и пароль или зарегистрируйтесь\n"
                L"\n"
                L"2️⃣   Выберите уровень\n"
                L"   Нажмите 'Выбор раздела' в главном меню. Выберите раздел (1-3), задачу (1-20) и приступайте к выполнению заданий\n"
                L"   Разделы 4 и 5 открываются по особым требованиям, указанным в меню разделов (для лучшего понимания)\n"
                L"   Если вы уверены, что осилите 4 и 5 разделы, то можете попросить эксперта для открытия доступа к ним.\n"
                L"\n"
                L"3️⃣   Соберите запрос\n"
                L"   Используйте визуальный конструктор блоков. Правой кнопкой мыши добавьте блоки команд и полей. Соединяйте блоки: выход → вход.\n"
                L"\n"
                L"4️⃣   Проверьте запрос\n"
                L"   Нажмите кнопку 'Проверить'. Получите результат выполнения в виде таблицы и при необходимости в текстовое поле.\n"
                L"\n"
                L"5️⃣   Управление заданиями\n"
                L"   Стрелки ← и → - переключение задач. Кнопка 'Главная' - возврат в главное меню. Кнопка 'Меню разделов' - выбор другого раздела\n"
                L"\n"
                L"💡   СОВЕТЫ:\n"
                L"   • Кастомные блоки (Custom Block) можно редактировать нажатием клавиши <E>\n"
                L"   • Любые блоки можно удалить нажатием клавиши <R>, кроме блоков: <ВЫБРАТЬ*> и <END>\n"
                L"   • <ВЫБРАТЬ*> и <END> - это ключевые блоки, которые используются для построения конструкции самого запроса\n"
                L"   • Масштабирование - Ctrl + колесо мыши (при выделении блока можно в границах диапазона изменять его ширину для удобства)\n"
                L"   • Перетаскивание блоков - зажимаем левую кнопку и перетаскиваем куда угодно (в пределах поля конструктора)\n"
                L"   • Будет плюсом, если вы работали с блоками BluePrints в игровом движке Unreal Engine 5 и имеете о них представление.";

            // Получаем высоту шрифта
            TEXTMETRIC tm;
            GetTextMetrics(hdc, &tm);
            int lineHeight = (int)(tm.tmHeight * 1.1); // интервал 1.5

            RECT drawRect = textRect;

            // Рисуем построчно
            const wchar_t* p = instructionText;
            const wchar_t* start = p;
            int y = drawRect.top;

            while (*p)
            {
                if (*p == L'\n')
                {
                    // Рисуем строку
                    int len = p - start;
                    if (len > 0)
                    {
                        TextOutW(hdc, drawRect.left, y, start, len);
                    }
                    y += lineHeight;
                    start = p + 1;
                }
                p++;
            }
            // Последняя строка
            if (p > start)
            {
                TextOutW(hdc, drawRect.left, y, start, p - start);
            }
        }
        else
        {
            const wchar_t* welcomeText =
                L"Добро пожаловать в интерактивный тренажёр!\n"
                L"\n"
                L"Здесь вы пишете запросы в 1С-клиенте.\n"
                L"На сервере эти запросы имитируются через SQL, позволяя тестировать и оценивать качество ваших запросов.\n"
                L"\n"
                L"Используйте этот инструмент для улучшения навыков составления эффективных запросов и их оптимизации.\n"
                L"Весь процесс безопасно имитируется в среде, что помогает сосредоточиться на логике и правильности решений.\n"
                L"\n"
                L"Приятного обучения! Не бойтесь экспериментировать и учиться на ошибках. "
                L"Ваш прогресс заметен с каждой выполненной задачей!\n"
                L"Кнопка 'Статистика' заблокирована (🔒) для обычных пользователей. Она предназначена только для экперта\n"
                L"\n"
                L"==================================================\n"
                L"\n"
                L"💡 Особенности тренажёра:\n"
                L"• Поддержка различных типов запросов (ВЫБРАТЬ, ИЗ, СОРТИРОВАТЬ ПО, ГДЕ)\n"
                L"• Реалистичная симуляция выполнения запросов\n"
                L"• Встроенная система помощи в работе с блоками и анализ ошибок\n"
                L"• Возможность экспериментировать без риска\n"
                L"• Адаптивное обучение под ваш уровень\n"
                L"• Ступенчатый путь обучения с увеличением сложности";

            TEXTMETRIC tm;
            GetTextMetrics(hdc, &tm);
            int lineHeight = (int)(tm.tmHeight * 1.2);

            RECT drawRect = textRect;

            
            const wchar_t* p = welcomeText;
            const wchar_t* start = p;
            int y = drawRect.top;

            while (*p)
            {
                if (*p == L'\n')
                {
                    int len = p - start;
                    if (len > 0)
                    {
                        TextOutW(hdc, drawRect.left, y, start, len);
                    }
                    y += lineHeight;
                    start = p + 1;
                }
                p++;
            }
            if (p > start)
            {
                TextOutW(hdc, drawRect.left, y, start, p - start);
            }
        }

        // 👉 2. FAKE BLUR (ПРАВИЛЬНО)
        if (isAuthMenuVisible)
        {
            HDC memDC = CreateCompatibleDC(hdc);
            HBITMAP bmp = CreateCompatibleBitmap(hdc,
                clientRect.right, clientRect.bottom);

            HBITMAP oldBmp = (HBITMAP)SelectObject(memDC, bmp);

            HBRUSH hBrush = CreateSolidBrush(RGB(0, 0, 0));
            FillRect(memDC, &clientRect, hBrush);

            BLENDFUNCTION bf = {};
            bf.BlendOp = AC_SRC_OVER;
            bf.SourceConstantAlpha = 120; // прозрачность

            AlphaBlend(hdc,
                0, 0,
                clientRect.right, clientRect.bottom,
                memDC,
                0, 0,
                clientRect.right, clientRect.bottom,
                bf);



            SelectObject(memDC, oldBmp);
            DeleteObject(bmp);
            DeleteDC(memDC);
            DeleteObject(hBrush);
        }
        
        

        // 👉 3. ТЕКСТ (НЕ ТРОГАЕМ clientRect!)

        // 👉 4. МЕНЮ АВТОРИЗАЦИИ
        if (isAuthMenuVisible)
        {


            RECT menuRect = GetAuthMenuRect(hWnd);

            int w = menuRect.right - menuRect.left;
            int h = menuRect.bottom - menuRect.top;

            // =======================
            // 1. РИСУЕМ ФОН В memDC
            // =======================
            HDC memDC = CreateCompatibleDC(hdc);
            HBITMAP bmp = CreateCompatibleBitmap(hdc, w, h);
            HBITMAP oldBmp = (HBITMAP)SelectObject(memDC, bmp);

            RECT localRect = { 0, 0, w, h };

            HBRUSH hBg = CreateSolidBrush(RGB(30, 30, 30));
            FillRect(memDC, &localRect, hBg);
            DeleteObject(hBg);

            // =======================
            // 2. БЛЕНДИМ ТОЛЬКО ФОН
            // =======================
            BLENDFUNCTION bf = {};
            bf.BlendOp = AC_SRC_OVER;
            bf.SourceConstantAlpha = authMenuAlpha;

            AlphaBlend(hdc,
                menuRect.left, menuRect.top,
                w, h,
                memDC,
                0, 0,
                w, h,
                bf);

            // 🟠 РАМКА МЕНЮ
            HPEN hPen = CreatePen(PS_SOLID, 2, RGB(255, 165, 0)); // оранжевый
            HBRUSH hBrushNull = (HBRUSH)GetStockObject(NULL_BRUSH);

            HPEN oldPen = (HPEN)SelectObject(hdc, hPen);
            HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, hBrushNull);

            // 🔥 скруглённый прямоугольник
            RoundRect(
                hdc,
                menuRect.left,
                menuRect.top,
                menuRect.right,
                menuRect.bottom,
                20, 20 // радиус
            );

            

            SelectObject(hdc, oldBrush);
            SelectObject(hdc, oldPen);

            DeleteObject(hPen);

            // очистка memDC
            SelectObject(memDC, oldBmp);
            DeleteObject(bmp);
            DeleteDC(memDC);

            // =======================
            // 3. РИСУЕМ ТЕКСТ ПРЯМО В hdc (ЧЁТКИЙ!)
            // =======================
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, RGB(255, 255, 255));

            // 👉 нормальный жирный шрифт
            HFONT hFont = CreateFontW(
                18, 0, 0, 0,
                FW_BOLD,
                FALSE, FALSE, FALSE,
                DEFAULT_CHARSET,
                OUT_OUTLINE_PRECIS,
                CLIP_DEFAULT_PRECIS,
                CLEARTYPE_QUALITY,
                VARIABLE_PITCH,
                L"Segoe UI"
            );

            HFONT oldFont = (HFONT)SelectObject(hdc, hFont);

            // Заголовок
            RECT titleRect = {
                menuRect.left,
                menuRect.top,
                menuRect.right,
                menuRect.top + 50
            };

            // Подписи
            RECT rcLogin = {
                menuRect.left + 20,
                menuRect.top + 80,
                menuRect.right,
                menuRect.top + 100
            };
            

            RECT rcPass = {
                menuRect.left + 20,
                menuRect.top + 120,
                menuRect.right,
                menuRect.top + 140
            };

            RECT rcCode = {
                menuRect.left + 20,
                menuRect.top + 160,
                menuRect.right,
                menuRect.top + 180
            };

            int y = 0;  // Объявляем y в начале, чтобы она была доступна для всего кода

            DrawText(hdc,
                isResetPasswordMode ? L"Сброс пароля" :
                (isChangePasswordMode ? L"Смена пароля" :
                    (isLoginMode ? L"Вход" : L"Регистрация")),
                -1, &titleRect,
                DT_CENTER | DT_VCENTER | DT_SINGLELINE);

            RECT hintRect = {
                menuRect.left,
                menuRect.bottom - 40,
                menuRect.right,
                menuRect.bottom
            };
            



            // В секции отрисовки текста, найдите и исправьте:
// В секции отрисовки текста, найдите и исправьте:
// 🔥 ПРАВИЛЬНАЯ ОТРИСОВКА ТЕКСТОВЫХ ПОДПИСЕЙ
// 🔥 ПРАВИЛЬНАЯ ОТРИСОВКА ТЕКСТОВЫХ ПОДПИСЕЙ
// 🔥 ПРАВИЛЬНАЯ ОТРИСОВКА ТЕКСТОВЫХ ПОДПИСЕЙ
            if (isResetPasswordMode)
            {
                // Режим сброса пароля
                DrawText(hdc, L"ID (6 цифр):", -1, &rcLogin, DT_LEFT);
                DrawText(hdc, L"Новый пароль:", -1, &rcPass, DT_LEFT);
                DrawText(hdc, L"Подтверждение:", -1, &rcCode, DT_LEFT);
            }
            else if (isChangePasswordMode)
            {
                // Режим смены пароля - свои подписи
                DrawText(hdc, L"Старый пароль:", -1, &rcLogin, DT_LEFT);
                DrawText(hdc, L"Новый пароль:", -1, &rcPass, DT_LEFT);
                DrawText(hdc, L"Подтверждение:", -1, &rcCode, DT_LEFT);
            }
            else
            {
                // Режим входа/регистрации - стандартные подписи
                if (!isLoginMode)
                {
                    // Режим регистрации
                    DrawText(hdc, L"Никнейм:", -1, &rcLogin, DT_LEFT);
                    DrawText(hdc, L"Пароль:", -1, &rcPass, DT_LEFT);
                    DrawText(hdc, L"ID (6 цифр):", -1, &rcCode, DT_LEFT);
                }
                else
                {
                    // Режим входа
                    DrawText(hdc, L"Никнейм:", -1, &rcLogin, DT_LEFT);
                    DrawText(hdc, L"Пароль:", -1, &rcPass, DT_LEFT);
                }
            }

            // 🔥 выбираем текст
            const wchar_t* regText;
            const wchar_t* loginText;

            if (isLoginMode)
            {
                regText = L"Регистрация";
                loginText = L"--> Вход <--";
            }
            else
            {
                regText = L"--> Регистрация <--";
                loginText = L"Вход";
            }

            // После отрисовки полей, добавьте ссылку "Забыли пароль?"
            if (!isChangePasswordMode && !isResetPasswordMode && !isAuthorized)
            {
                RECT forgotRect = {
                    menuRect.left + 150,
                    menuRect.top + 190,
                    menuRect.right - 20,
                    menuRect.top + 210
                };

                SetTextColor(hdc, RGB(0, 120, 215));
                HFONT hFontLink = CreateFontW(14, 0, 0, 0, FW_NORMAL, FALSE, TRUE, FALSE,
                    DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS,
                    CLEARTYPE_QUALITY, VARIABLE_PITCH, L"Segoe UI");

                HFONT oldFontLink = (HFONT)SelectObject(hdc, hFontLink);

                DrawText(hdc, L"Забыли пароль?", -1, &forgotRect, DT_RIGHT | DT_SINGLELINE);

                SelectObject(hdc, oldFontLink);
                DeleteObject(hFontLink);
            }


            // 🔥 НИЖНЯЯ ПАНЕЛЬ (в зависимости от режима)
// 🔥 НИЖНЯЯ ПАНЕЛЬ (в зависимости от режима)
           // 🔥 НИЖНЯЯ ПАНЕЛЬ (в зависимости от режима)
// 🔥 НИЖНЯЯ ПАНЕЛЬ (в зависимости от режима)
            if (isResetPasswordMode)
            {
                // Для режима сброса пароля - только одна кнопка
                const wchar_t* resetText = L"Сброс пароля";

                SIZE szReset;
                GetTextExtentPoint32(hdc, resetText, lstrlen(resetText), &szReset);

                int centerX = (hintRect.left + hintRect.right) / 2;
                int x = centerX - szReset.cx / 2;
                int y = hintRect.top + 10;

                SetTextColor(hdc, RGB(255, 165, 0));
                TextOut(hdc, x, y, resetText, lstrlen(resetText));

                // ========== 🔥 ИНДИКАТОР РАСКЛАДКИ В ЛЕВОМ ВЕРХНЕМ УГЛУ ДЛЯ РЕЖИМА СБРОСА ПАРОЛЯ ==========
                RECT layoutRect = {
                    menuRect.left + 15,      // отступ слева 15px
                    menuRect.top + 15,       // отступ сверху 15px
                    menuRect.left + 75,      // ширина 60px
                    menuRect.top + 40        // высота 25px
                };

                std::wstring layoutText = GetCurrentKeyboardLayoutShort();
                std::wstring layoutFull = GetCurrentKeyboardLayoutName();

                // Фон индикатора
                HPEN hPenLayout = CreatePen(PS_SOLID, 1, RGB(80, 80, 80));
                HBRUSH hBrushLayout = CreateSolidBrush(RGB(40, 40, 40));
                HPEN oldPenLayout = (HPEN)SelectObject(hdc, hPenLayout);
                HBRUSH oldBrushLayout = (HBRUSH)SelectObject(hdc, hBrushLayout);

                RoundRect(hdc, layoutRect.left, layoutRect.top, layoutRect.right, layoutRect.bottom, 8, 8);

                SelectObject(hdc, oldBrushLayout);
                SelectObject(hdc, oldPenLayout);
                DeleteObject(hPenLayout);
                DeleteObject(hBrushLayout);

                // Текст раскладки
                HFONT hFontLayout = CreateFontW(12, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                    DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS,
                    CLEARTYPE_QUALITY, VARIABLE_PITCH, L"Segoe UI");
                HFONT oldFontLayout = (HFONT)SelectObject(hdc, hFontLayout);

                SetTextColor(hdc, RGB(220, 220, 220));
                DrawText(hdc, layoutText.c_str(), -1, &layoutRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

                // Подсказка при наведении
                POINT pt;
                GetCursorPos(&pt);
                ScreenToClient(hWnd, &pt);
                if (PtInRect(&layoutRect, pt))
                {
                    RECT tooltipRect = {
                        layoutRect.left,
                        layoutRect.top - 25,
                        layoutRect.right,
                        layoutRect.top - 5
                    };
                    HFONT hFontTooltip = CreateFontW(10, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                        DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS,
                        CLEARTYPE_QUALITY, VARIABLE_PITCH, L"Segoe UI");
                    HFONT oldFontTooltip = (HFONT)SelectObject(hdc, hFontTooltip);

                    SetBkMode(hdc, TRANSPARENT);
                    SetTextColor(hdc, RGB(150, 150, 150));
                    DrawText(hdc, layoutFull.c_str(), -1, &tooltipRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

                    SelectObject(hdc, oldFontTooltip);
                    DeleteObject(hFontTooltip);
                }

                SelectObject(hdc, oldFontLayout);
                DeleteObject(hFontLayout);
            }
            else if (isChangePasswordMode)
            {
                // Для режима смены пароля с индикатором раскладки между кнопками
                const wchar_t* changeText = L"Смена пароля";
                const wchar_t* exitText = L"Выйти";

                SIZE szChange, szExit, szSpace;
                GetTextExtentPoint32(hdc, changeText, lstrlen(changeText), &szChange);
                GetTextExtentPoint32(hdc, exitText, lstrlen(exitText), &szExit);
                GetTextExtentPoint32(hdc, L"  ", 2, &szSpace);

                // 🔥 Индикатор раскладки
                std::wstring layoutText = GetCurrentKeyboardLayoutShort();
                SIZE szLayout;
                GetTextExtentPoint32(hdc, layoutText.c_str(), layoutText.length(), &szLayout);

                // Отступ между элементами
                int spacing = 15;

                int totalWidth;
                int x;
                int y = hintRect.top + 10;

                // Рисуем левую кнопку, индикатор, правую кнопку
                if (selectedButton == 0)
                {
                    // Левая кнопка активна
                    totalWidth = szChange.cx + spacing + szLayout.cx + spacing + szExit.cx;
                    int centerX = (hintRect.left + hintRect.right) / 2;
                    x = centerX - totalWidth / 2;

                    // Левая кнопка со стрелками
                    wchar_t changeWithArrows[100];
                    swprintf_s(changeWithArrows, L"--> %s <--", changeText);
                    SIZE szChangeArrows;
                    GetTextExtentPoint32(hdc, changeWithArrows, lstrlen(changeWithArrows), &szChangeArrows);

                    SetTextColor(hdc, RGB(255, 165, 0));
                    TextOut(hdc, x, y, changeWithArrows, lstrlen(changeWithArrows));

                    x += szChangeArrows.cx + spacing;

                    // 🔥 Индикатор раскладки между кнопками
                    SetTextColor(hdc, RGB(220, 220, 220));
                    TextOut(hdc, x, y, layoutText.c_str(), layoutText.length());

                    x += szLayout.cx + spacing;

                    // Правая кнопка
                    SetTextColor(hdc, RGB(0, 120, 215));
                    TextOut(hdc, x, y, exitText, lstrlen(exitText));
                }
                else
                {
                    // Правая кнопка активна
                    totalWidth = szChange.cx + spacing + szLayout.cx + spacing + szExit.cx;
                    int centerX = (hintRect.left + hintRect.right) / 2;
                    x = centerX - totalWidth / 2;

                    // Левая кнопка
                    SetTextColor(hdc, RGB(0, 120, 215));
                    TextOut(hdc, x, y, changeText, lstrlen(changeText));

                    x += szChange.cx + spacing;

                    // 🔥 Индикатор раскладки между кнопками
                    SetTextColor(hdc, RGB(220, 220, 220));
                    TextOut(hdc, x, y, layoutText.c_str(), layoutText.length());

                    x += szLayout.cx + spacing;

                    // Правая кнопка со стрелками
                    wchar_t exitWithArrows[100];
                    swprintf_s(exitWithArrows, L"--> %s <--", exitText);
                    SIZE szExitArrows;
                    GetTextExtentPoint32(hdc, exitWithArrows, lstrlen(exitWithArrows), &szExitArrows);

                    SetTextColor(hdc, RGB(255, 165, 0));
                    TextOut(hdc, x, y, exitWithArrows, lstrlen(exitWithArrows));
                }

                // 🔥 Добавляем маленькую подсказку при наведении на индикатор
                POINT pt;
                GetCursorPos(&pt);
                ScreenToClient(hWnd, &pt);

                // Вычисляем позицию индикатора для проверки наведения
                int centerX = (hintRect.left + hintRect.right) / 2;
                int indicatorX = centerX - (szChange.cx + spacing + szLayout.cx + spacing + szExit.cx) / 2 + szChange.cx + spacing;
                RECT indicatorRect = {
                    indicatorX,
                    y,
                    indicatorX + szLayout.cx,
                    y + szLayout.cy
                };

                if (PtInRect(&indicatorRect, pt))
                {
                    std::wstring layoutFull = GetCurrentKeyboardLayoutName();
                    SIZE szFull;
                    GetTextExtentPoint32(hdc, layoutFull.c_str(), layoutFull.length(), &szFull);

                    RECT tooltipRect = {
                        indicatorRect.left,
                        indicatorRect.top - 25,
                        indicatorRect.left + szFull.cx + 10,
                        indicatorRect.top - 5
                    };

                    // Фон подсказки
                    HBRUSH hTooltipBrush = CreateSolidBrush(RGB(50, 50, 50));
                    FillRect(hdc, &tooltipRect, hTooltipBrush);
                    DeleteObject(hTooltipBrush);

                    // Рамка подсказки
                    HPEN hTooltipPen = CreatePen(PS_SOLID, 1, RGB(100, 100, 100));
                    HPEN oldTooltipPen = (HPEN)SelectObject(hdc, hTooltipPen);
                    HBRUSH hNullBrush = (HBRUSH)GetStockObject(NULL_BRUSH);
                    HBRUSH oldTooltipBrush = (HBRUSH)SelectObject(hdc, hNullBrush);

                    Rectangle(hdc, tooltipRect.left, tooltipRect.top, tooltipRect.right, tooltipRect.bottom);

                    SelectObject(hdc, oldTooltipBrush);
                    SelectObject(hdc, oldTooltipPen);
                    DeleteObject(hTooltipPen);

                    // Текст подсказки
                    HFONT hFontTooltip = CreateFontW(10, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                        DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS,
                        CLEARTYPE_QUALITY, VARIABLE_PITCH, L"Segoe UI");
                    HFONT oldFontTooltip = (HFONT)SelectObject(hdc, hFontTooltip);

                    SetBkMode(hdc, TRANSPARENT);
                    SetTextColor(hdc, RGB(200, 200, 200));
                    DrawText(hdc, layoutFull.c_str(), -1, &tooltipRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

                    SelectObject(hdc, oldFontTooltip);
                    DeleteObject(hFontTooltip);
                }
            }
            else
            {
                // Обычный режим входа/регистрации
                SIZE szShift, szReg, szSlash, szLogin;

                GetTextExtentPoint32(hdc, L"TAB: ", 7, &szShift);
                GetTextExtentPoint32(hdc, regText, lstrlen(regText), &szReg);
                GetTextExtentPoint32(hdc, L" / ", 3, &szSlash);
                GetTextExtentPoint32(hdc, loginText, lstrlen(loginText), &szLogin);

                int totalWidth = szShift.cx + szReg.cx + szSlash.cx + szLogin.cx;

                int centerX = (hintRect.left + hintRect.right) / 2;
                int x = centerX - totalWidth / 2;
                int y = hintRect.top + 10;

                // "TAB: "
                SetTextColor(hdc, RGB(255, 255, 255));
                TextOut(hdc, x, y, L"TAB: ", 7);

                SIZE sz;
                GetTextExtentPoint32(hdc, L"TAB: ", 7, &sz);
                x += sz.cx;

                // Регистрация (активная если isLoginMode == false)
                SetTextColor(hdc, isLoginMode ? RGB(0, 120, 215) : RGB(255, 165, 0));
                TextOut(hdc, x, y, regText, lstrlen(regText));

                GetTextExtentPoint32(hdc, regText, lstrlen(regText), &sz);
                x += sz.cx;

                // " / "
                SetTextColor(hdc, RGB(255, 255, 255));
                TextOut(hdc, x, y, L" / ", 3);

                GetTextExtentPoint32(hdc, L" / ", 3, &sz);
                x += sz.cx;

                // Вход (активный если isLoginMode == true)
                SetTextColor(hdc, isLoginMode ? RGB(255, 165, 0) : RGB(0, 120, 215));
                TextOut(hdc, x, y, loginText, lstrlen(loginText));
            }
           


                
                
                



            





            // 🔥 ОПИСАНИЕ ПОД СТРОКОЙ

// 🔥 ТЕКСТ ПОДСКАЗКИ В РАМКЕ
// 🔥 ОПИСАНИЕ ПОД СТРОКОЙ - ПОДСКАЗКА В РАМКЕ

// Тексты подсказок для разных режимов
            const wchar_t* hintText = L"ID нужен для получения задач от эксперта";           // для регистрации
            const wchar_t* hintText2 = L"Войдите чтобы выполнять задачи эксперта";          // для входа
            const wchar_t* hintChangePass = L"Введите старый и новый пароль";               // для смены пароля
            const wchar_t* hintResetPass = L"Введите ID и новый пароль для восстановления";


            // Определяем, какой текст показывать
            const wchar_t* currentHint = hintText2; // по умолчанию для входа

            if (isResetPasswordMode)
            {
                currentHint = hintResetPass;
            }
            else if (isChangePasswordMode)
            {
                currentHint = hintChangePass;
            }
            else if (!isLoginMode)
            {
                currentHint = hintText;
            }
            else
            {
                currentHint = hintText2;
            }

            // размер текста
            SIZE szHint;
            GetTextExtentPoint32(hdc, currentHint, lstrlen(currentHint), &szHint);

            // отступы внутри рамки
            int paddingX = 15;
            int paddingY = 8;

            // размеры блока (подстраиваем под длину текста)
            int boxWidth = szHint.cx + paddingX * 2;
            int boxHeight = szHint.cy + paddingY * 2;

            // позиция (по центру)
            int boxX = (hintRect.left + hintRect.right) / 2 - boxWidth / 2;
            int boxY = y + 30;

            // =======================
            // 🟤 ФОН БЛОКА
            // =======================
            HBRUSH hBoxBrush = CreateSolidBrush(RGB(40, 40, 40));
            RECT boxRect = { boxX, boxY, boxX + boxWidth, boxY + boxHeight };

            FillRect(hdc, &boxRect, hBoxBrush);
            DeleteObject(hBoxBrush);

            // =======================
            // 🟠 РАМКА (СКРУГЛЁННАЯ)
            // =======================
            HPEN hPenOrange = CreatePen(PS_SOLID, 2, RGB(255, 165, 0));
            HBRUSH hNullBrush = (HBRUSH)GetStockObject(NULL_BRUSH);

            oldPen = (HPEN)SelectObject(hdc, hPenOrange);
            oldBrush = (HBRUSH)SelectObject(hdc, hNullBrush);

            RoundRect(
                hdc,
                boxRect.left,
                boxRect.top,
                boxRect.right,
                boxRect.bottom,
                10, 10
            );

            

            SelectObject(hdc, oldBrush);
            SelectObject(hdc, oldPen);
            DeleteObject(hPenOrange);

            // =======================
            // ✍ ТЕКСТ ВНУТРИ
            // =======================
            SetTextColor(hdc, RGB(220, 220, 220));
            SetBkMode(hdc, TRANSPARENT);

            int textX = boxX + paddingX;
            int textY = boxY + paddingY;

            TextOut(hdc, textX, textY, currentHint, lstrlen(currentHint));

            

            // вернуть шрифт
            SelectObject(hdc, oldFont);
            DeleteObject(hFont);

            // 🔵 ПОДСВЕТКА EDIT ПОЛЕЙ
// 🔵 ПОДСВЕТКА EDIT ПОЛЕЙ
            HWND edits[] = {
                hEditLogin,
                hEditPassword,
                hEditCode,
                hEditNewPassword,
                hEditConfirmPassword
            };

            for (HWND hEdit : edits)
            {
                if (!IsWindowVisible(hEdit)) continue;

                RECT rc;
                GetWindowRect(hEdit, &rc);
                MapWindowPoints(NULL, hWnd, (LPPOINT)&rc, 2);

                bool isFocused = (GetFocus() == hEdit);  // 🔥 Проверяем, есть ли фокус на поле
                bool hover = IsMouseOver(hEdit);

                if (isFocused || hover)
                {
                    HPEN hPenBlue = CreatePen(PS_SOLID, 2, RGB(0, 120, 215));
                    HBRUSH hBrushNull = (HBRUSH)GetStockObject(NULL_BRUSH);

                    HPEN oldPen = (HPEN)SelectObject(hdc, hPenBlue);
                    HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, hBrushNull);

                    RoundRect(hdc, rc.left - 2, rc.top - 2, rc.right + 2, rc.bottom + 2, 8, 8);

                    SelectObject(hdc, oldBrush);
                    SelectObject(hdc, oldPen);

                    DeleteObject(hPenBlue);
                }
            }
        }

        

        // 👉 5. POSITION EDIT
// 👉 5. POSITION EDIT
// 👉 5. POSITION EDIT
// 👉 5. POSITION EDIT
// 👉 5. POSITION EDIT
        if (isAuthMenuVisible)
        {
            RECT menuRect = GetAuthMenuRect(hWnd);

            if (isResetPasswordMode)
            {
                // Режим сброса пароля - показываем только поля сброса
                SetWindowPos(hEditCode, nullptr,
                    menuRect.left + 150, menuRect.top + 80,
                    200, 25, SWP_NOZORDER);

                SetWindowPos(hEditNewPassword, nullptr,
                    menuRect.left + 150, menuRect.top + 120,
                    200, 25, SWP_NOZORDER);

                SetWindowPos(hEditConfirmPassword, nullptr,
                    menuRect.left + 150, menuRect.top + 160,
                    200, 25, SWP_NOZORDER);

                // 🔥 Скрываем ВСЕ остальные поля
                ShowWindow(hEditLogin, SW_HIDE);
                ShowWindow(hEditPassword, SW_HIDE);

                // 🔥 Показываем только поля сброса
                ShowWindow(hEditCode, SW_SHOW);
                ShowWindow(hEditNewPassword, SW_SHOW);
                ShowWindow(hEditConfirmPassword, SW_SHOW);
            }
            else if (isChangePasswordMode)
            {
                // Режим смены пароля - показываем только поля смены пароля
                SetWindowPos(hEditPassword, nullptr,
                    menuRect.left + 150, menuRect.top + 80,
                    200, 25, SWP_NOZORDER);

                SetWindowPos(hEditNewPassword, nullptr,
                    menuRect.left + 150, menuRect.top + 120,
                    200, 25, SWP_NOZORDER);
                
                SetWindowPos(hEditConfirmPassword, nullptr,
                    menuRect.left + 150, menuRect.top + 160,
                    200, 25, SWP_NOZORDER);

                // 🔥 Скрываем ВСЕ остальные поля
                ShowWindow(hEditLogin, SW_HIDE);
                ShowWindow(hEditCode, SW_HIDE);

                // 🔥 Показываем только поля смены пароля
                ShowWindow(hEditPassword, SW_SHOW);
                ShowWindow(hEditNewPassword, SW_SHOW);
                ShowWindow(hEditConfirmPassword, SW_SHOW);
            }
            else
            {
                // Режим входа/регистрации
                SetWindowPos(hEditLogin, nullptr,
                    menuRect.left + 150, menuRect.top + 80,
                    200, 25, SWP_NOZORDER);

                SetWindowPos(hEditPassword, nullptr,
                    menuRect.left + 150, menuRect.top + 120,
                    200, 25, SWP_NOZORDER);

                if (!isLoginMode)
                {
                    // В режиме регистрации показываем поле ID на позиции 160
                    SetWindowPos(hEditCode, nullptr,
                        menuRect.left + 150, menuRect.top + 160,
                        200, 25, SWP_NOZORDER);
                    ShowWindow(hEditCode, SW_SHOW);
                }
                else
                {
                    ShowWindow(hEditCode, SW_HIDE);
                }

                // 🔥 Показываем поля входа/регистрации
                ShowWindow(hEditLogin, SW_SHOW);
                ShowWindow(hEditPassword, SW_SHOW);

                // 🔥 Скрываем поля смены пароля и сброса
                ShowWindow(hEditNewPassword, SW_HIDE);
                ShowWindow(hEditConfirmPassword, SW_HIDE);
            }

            // Кнопки всегда в одном месте
            SetWindowPos(hBtnLogin, nullptr,
                menuRect.left + 60, menuRect.top + 220,
                120, 35, SWP_NOZORDER);

            SetWindowPos(hBtnCancel, nullptr,
                menuRect.left + 220, menuRect.top + 220,
                120, 35, SWP_NOZORDER);


            // После отрисовки полей, добавьте ссылку "Забыли пароль?"
// 🔥 ИНДИКАТОР РАСКЛАДКИ В ЛЕВОМ ВЕРХНЕМ УГЛУ ДЛЯ ВХОДА/РЕГИСТРАЦИИ
            if (!isChangePasswordMode && !isResetPasswordMode && !isAuthorized)
            {
                RECT layoutRect = {
                    menuRect.left + 15,      // отступ слева 15px
                    menuRect.top + 15,       // отступ сверху 15px
                    menuRect.left + 75,      // ширина 60px
                    menuRect.top + 40        // высота 25px
                };

                std::wstring layoutText = GetCurrentKeyboardLayoutShort();
                std::wstring layoutFull = GetCurrentKeyboardLayoutName();

                // Фон индикатора
                HPEN hPenLayout = CreatePen(PS_SOLID, 1, RGB(80, 80, 80));
                HBRUSH hBrushLayout = CreateSolidBrush(RGB(40, 40, 40));
                HPEN oldPenLayout = (HPEN)SelectObject(hdc, hPenLayout);
                HBRUSH oldBrushLayout = (HBRUSH)SelectObject(hdc, hBrushLayout);

                RoundRect(hdc, layoutRect.left, layoutRect.top, layoutRect.right, layoutRect.bottom, 8, 8);

                SelectObject(hdc, oldBrushLayout);
                SelectObject(hdc, oldPenLayout);
                DeleteObject(hPenLayout);
                DeleteObject(hBrushLayout);

                // Текст раскладки
                HFONT hFontLayout = CreateFontW(12, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                    DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS,
                    CLEARTYPE_QUALITY, VARIABLE_PITCH, L"Segoe UI");
                HFONT oldFontLayout = (HFONT)SelectObject(hdc, hFontLayout);

                SetTextColor(hdc, RGB(220, 220, 220));
                DrawText(hdc, layoutText.c_str(), -1, &layoutRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

                // Подсказка при наведении
                POINT pt;
                GetCursorPos(&pt);
                ScreenToClient(hWnd, &pt);
                if (PtInRect(&layoutRect, pt))
                {
                    RECT tooltipRect = {
                        layoutRect.left,
                        layoutRect.top - 25,
                        layoutRect.right,
                        layoutRect.top - 5
                    };
                    HFONT hFontTooltip = CreateFontW(10, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                        DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS,
                        CLEARTYPE_QUALITY, VARIABLE_PITCH, L"Segoe UI");
                    HFONT oldFontTooltip = (HFONT)SelectObject(hdc, hFontTooltip);

                    SetBkMode(hdc, TRANSPARENT);
                    SetTextColor(hdc, RGB(150, 150, 150));
                    DrawText(hdc, layoutFull.c_str(), -1, &tooltipRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

                    SelectObject(hdc, oldFontTooltip);
                    DeleteObject(hFontTooltip);
                }

                SelectObject(hdc, oldFontLayout);
                DeleteObject(hFontLayout);
            }
        }





        // 👉 6. ДИАЛОГ ВЫХОДА ИЗ СИСТЕМЫ
// 👉 6. ДИАЛОГ ВЫХОДА ИЗ СИСТЕМЫ
        if (isLogoutDialogVisible)
        {
            RECT clientRect;
            GetClientRect(hWnd, &clientRect);

            // Затемнение фона (код без изменений)
            HDC memDC = CreateCompatibleDC(hdc);
            HBITMAP bmp = CreateCompatibleBitmap(hdc, clientRect.right, clientRect.bottom);
            HBITMAP oldBmp = (HBITMAP)SelectObject(memDC, bmp);

            HBRUSH hBrush = CreateSolidBrush(RGB(0, 0, 0));
            FillRect(memDC, &clientRect, hBrush);
            DeleteObject(hBrush);

            BLENDFUNCTION bf = {};
            bf.BlendOp = AC_SRC_OVER;
            bf.SourceConstantAlpha = 120;

            AlphaBlend(hdc, 0, 0, clientRect.right, clientRect.bottom,
                memDC, 0, 0, clientRect.right, clientRect.bottom, bf);

            SelectObject(memDC, oldBmp);
            DeleteObject(bmp);
            DeleteDC(memDC);

            // Рисуем диалог
            int dialogW = 350;
            int dialogH = 180;
            int dialogX = (clientRect.right - dialogW) / 2;
            int dialogY = (clientRect.bottom - dialogH) / 2;

            // Фон диалога
            HDC dialogDC = CreateCompatibleDC(hdc);
            HBITMAP dialogBmp = CreateCompatibleBitmap(hdc, dialogW, dialogH);
            HBITMAP oldDialogBmp = (HBITMAP)SelectObject(dialogDC, dialogBmp);

            HBRUSH hBgBrush = CreateSolidBrush(RGB(30, 30, 30));

            RECT dialogRect = { 0, 0, dialogW, dialogH };
            FillRect(dialogDC, &dialogRect, hBgBrush);

            

            DeleteObject(hBgBrush);

            // Блендим фон диалога
            BLENDFUNCTION dialogBf = {};
            // Просто копируем фон без прозрачности
            BitBlt(hdc, dialogX, dialogY, dialogW, dialogH, dialogDC, 0, 0, SRCCOPY);

            // Рамка диалога
            HPEN hPen = CreatePen(PS_SOLID, 2, RGB(255, 165, 0));
            HPEN oldPen = (HPEN)SelectObject(hdc, hPen);
            HBRUSH hNullBrush = (HBRUSH)GetStockObject(NULL_BRUSH);
            HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, hNullBrush);

            RoundRect(hdc, dialogX, dialogY, dialogX + dialogW, dialogY + dialogH, 20, 20);

            SelectObject(hdc, oldBrush);
            SelectObject(hdc, oldPen);
            DeleteObject(hPen);

            // Текст
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, RGB(255, 255, 255));

            HFONT hFont = CreateFontW(20, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS,
                CLEARTYPE_QUALITY, VARIABLE_PITCH, L"Segoe UI");
            HFONT oldFont = (HFONT)SelectObject(hdc, hFont);

            RECT textRect = { dialogX, dialogY + 30, dialogX + dialogW, dialogY + 80 };
            DrawText(hdc, L"Выйти из аккаунта?", -1, &textRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

            SelectObject(hdc, oldFont);
            DeleteObject(hFont);

            // 🔥 Позиционируем кнопки (ЦЕНТРИРУЕМ)
            int buttonWidth = 150;
            int buttonSpacing = 20;
            int totalButtonsWidth = buttonWidth * 2 + buttonSpacing;
            int startX = dialogX + (dialogW - totalButtonsWidth) / 2;
            int buttonY = dialogY + dialogH - 55;

            SetWindowPos(hLogoutConfirm, nullptr,
                startX, buttonY,
                buttonWidth, 35, SWP_NOZORDER);

            SetWindowPos(hLogoutCancel, nullptr,
                startX + buttonWidth + buttonSpacing, buttonY,
                buttonWidth, 35, SWP_NOZORDER);

            // Обновляем скругление кнопок
            MakeRoundButton(hLogoutConfirm, 15);
            MakeRoundButton(hLogoutCancel, 15);

            ShowWindow(hLogoutConfirm, SW_SHOW);
            ShowWindow(hLogoutCancel, SW_SHOW);

            SelectObject(dialogDC, oldDialogBmp);
            DeleteObject(dialogBmp);
            DeleteDC(dialogDC);
        }
        else 
        {
            // Скрываем кнопки если диалог не виден
            ShowWindow(hLogoutConfirm, SW_HIDE);
            ShowWindow(hLogoutCancel, SW_HIDE);
        }

        // 👉 7. ДИАЛОГ ВЫХОДА ИЗ ПРИЛОЖЕНИЯ
        if (isExitDialogVisible)
        {
            RECT clientRect;
            GetClientRect(hWnd, &clientRect);

            // Затемнение фона
            HDC memDC = CreateCompatibleDC(hdc);
            HBITMAP bmp = CreateCompatibleBitmap(hdc, clientRect.right, clientRect.bottom);
            HBITMAP oldBmp = (HBITMAP)SelectObject(memDC, bmp);

            HBRUSH hBrush = CreateSolidBrush(RGB(0, 0, 0));
            FillRect(memDC, &clientRect, hBrush);
            DeleteObject(hBrush);

            BLENDFUNCTION bf = {};
            bf.BlendOp = AC_SRC_OVER;
            bf.SourceConstantAlpha = 120;

            AlphaBlend(hdc, 0, 0, clientRect.right, clientRect.bottom,
                memDC, 0, 0, clientRect.right, clientRect.bottom, bf);

            SelectObject(memDC, oldBmp);
            DeleteObject(bmp);
            DeleteDC(memDC);

            // Рисуем диалог  
            int dialogW = 350;
            int dialogH = 180;
            int dialogX = (clientRect.right - dialogW) / 2;
            int dialogY = (clientRect.bottom - dialogH) / 2;

            // Фон диалога
            HDC dialogDC = CreateCompatibleDC(hdc);
            HBITMAP dialogBmp = CreateCompatibleBitmap(hdc, dialogW, dialogH);
            HBITMAP oldDialogBmp = (HBITMAP)SelectObject(dialogDC, dialogBmp);

            HBRUSH hBgBrush = CreateSolidBrush(RGB(30, 30, 30));
            RECT dialogRect = { 0, 0, dialogW, dialogH };
            FillRect(dialogDC, &dialogRect, hBgBrush);
            DeleteObject(hBgBrush);

            // Блендим фон диалога
            BLENDFUNCTION dialogBf = {};
            // Копируем фон диалога (без прозрачности)
            BitBlt(hdc, dialogX, dialogY, dialogW, dialogH,
                dialogDC, 0, 0, SRCCOPY);

            // Рамка диалога
            HPEN hPen = CreatePen(PS_SOLID, 2, RGB(255, 165, 0));
            HPEN oldPen = (HPEN)SelectObject(hdc, hPen);
            HBRUSH hNullBrush = (HBRUSH)GetStockObject(NULL_BRUSH);
            HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, hNullBrush);

            RoundRect(hdc, dialogX, dialogY, dialogX + dialogW, dialogY + dialogH, 20, 20);

            SelectObject(hdc, oldBrush);
            SelectObject(hdc, oldPen);
            DeleteObject(hPen);

            // Текст
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, RGB(255, 255, 255));

            HFONT hFont = CreateFontW(20, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS,
                CLEARTYPE_QUALITY, VARIABLE_PITCH, L"Segoe UI");
            HFONT oldFont = (HFONT)SelectObject(hdc, hFont);

            RECT textRect = { dialogX, dialogY + 30, dialogX + dialogW, dialogY + 80 };
            DrawText(hdc, L"Выйти из приложения?", -1, &textRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

            SelectObject(hdc, oldFont);
            DeleteObject(hFont);

            // Позиционируем кнопки
            int buttonWidth = 150;
            int buttonSpacing = 20;
            int totalButtonsWidth = buttonWidth * 2 + buttonSpacing;
            int startX = dialogX + (dialogW - totalButtonsWidth) / 2;
            int buttonY = dialogY + dialogH - 55;

            SetWindowPos(hExitConfirm, nullptr,
                startX, buttonY,
                buttonWidth, 35, SWP_NOZORDER);

            SetWindowPos(hExitCancel, nullptr,
                startX + buttonWidth + buttonSpacing, buttonY,
                buttonWidth, 35, SWP_NOZORDER);

            ShowWindow(hExitConfirm, SW_SHOW);
            ShowWindow(hExitCancel, SW_SHOW);

            SelectObject(dialogDC, oldDialogBmp);
            DeleteObject(dialogBmp);
            DeleteDC(dialogDC);
        }
        else
        {
            // Скрываем кнопки если диалог не виден
            ShowWindow(hExitConfirm, SW_HIDE);
            ShowWindow(hExitCancel, SW_HIDE);
        }
        
        
        
        DrawAchievementNotification(hdc, clientRect);
        EndPaint(hWnd, &ps);
    }
    break;

    case WM_DESTROY:
        if (hBrushButton) DeleteObject(hBrushButton);
        if (hBrushEdit) DeleteObject(hBrushEdit);
        if (hBrushBlue) DeleteObject(hBrushBlue);
        if (hPenOrange) DeleteObject(hPenOrange);

        PostQuitMessage(0);
        break;

    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
}
// ===============================
// 📌 ОТРИСОВКА УВЕДОМЛЕНИЯ О ДОСТИЖЕНИИ
// ===============================
void DrawAchievementNotification(HDC hdc, RECT clientRect) {
    if (!achievementNotificationActive) return;

    DWORD now = GetTickCount();
    DWORD elapsed = now - achievementNotificationTime;

    // Уведомление показывается 5 секунд
    if (elapsed > 5000) {
        achievementNotificationActive = false;
        return;
    }

    // Вычисляем прозрачность (появление и исчезновение)
    int alpha = 255;
    if (elapsed < 500) {
        alpha = (int)(255 * elapsed / 500);  // Плавное появление
    }
    else if (elapsed > 4500) {
        alpha = (int)(255 * (5000 - elapsed) / 500);  // Плавное исчезновение
    }

    int notifyW = 380;
    int notifyH = 80;
    int notifyX = clientRect.right - notifyW - 20;
    int notifyY = clientRect.bottom - notifyH - 20;

    // Фон уведомления (скругленный)
    HBRUSH hBgBrush = CreateSolidBrush(RGB(30, 30, 40));
    RECT bgRect = { notifyX, notifyY, notifyX + notifyW, notifyY + notifyH };

    // Создаем скругленный регион
    HRGN hRgn = CreateRoundRectRgn(notifyX, notifyY, notifyX + notifyW, notifyY + notifyH, 15, 15);
    FillRgn(hdc, hRgn, hBgBrush);
    DeleteObject(hBgBrush);
    DeleteObject(hRgn);

    // Оранжевая рамка
    HPEN hPen = CreatePen(PS_SOLID, 2, RGB(255, 165, 0));
    HPEN oldPen = (HPEN)SelectObject(hdc, hPen);
    HBRUSH hNullBrush = (HBRUSH)GetStockObject(NULL_BRUSH);
    HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, hNullBrush);
    RoundRect(hdc, notifyX, notifyY, notifyX + notifyW, notifyY + notifyH, 15, 15);
    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(hPen);

    // Иконка (трофей)
    HFONT hFontBig = CreateFontW(28, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, VARIABLE_PITCH, L"Segoe UI");
    HFONT oldFont = (HFONT)SelectObject(hdc, hFontBig);
    SetTextColor(hdc, RGB(255, 200, 100));
    SetBkMode(hdc, TRANSPARENT);

    RECT iconRect = { notifyX + 10, notifyY + 20, notifyX + 50, notifyY + 60 };
    DrawTextW(hdc, L"🏆", -1, &iconRect, DT_CENTER | DT_VCENTER);

    SelectObject(hdc, oldFont);
    DeleteObject(hFontBig);

    // Название достижения
    HFONT hFontName = CreateFontW(14, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, VARIABLE_PITCH, L"Segoe UI");
    SelectObject(hdc, hFontName);

    SetTextColor(hdc, RGB(255, 255, 255));
    RECT nameRect = { notifyX + 60, notifyY + 15, notifyX + notifyW - 10, notifyY + 45 };
    DrawTextW(hdc, g_lastAchievement.name.c_str(), -1, &nameRect, DT_LEFT | DT_VCENTER);

    // Описание
    HFONT hFontDesc = CreateFontW(11, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, VARIABLE_PITCH, L"Segoe UI");
    SelectObject(hdc, hFontDesc);

    SetTextColor(hdc, RGB(180, 180, 180));
    RECT descRect = { notifyX + 60, notifyY + 45, notifyX + notifyW - 10, notifyY + 70 };
    DrawTextW(hdc, g_lastAchievement.description.c_str(), -1, &descRect, DT_LEFT | DT_VCENTER);

    SelectObject(hdc, oldFont);
    DeleteObject(hFontName);
    DeleteObject(hFontDesc);

    // Применяем прозрачность (для всего окна, не только уведомления) 
    BLENDFUNCTION bf = { AC_SRC_OVER, 0, (BYTE)alpha, 0 };
}


#include <windows.h>
#include <gdiplus.h>
#include "GameWindow.h"
#include <tchar.h>
#include <string>
#include <commctrl.h>
#include "StartWndProc.h"
#include <iostream>
#include <wingdi.h>
#include "DataBase.h"




#pragma comment(lib, "gdiplus.lib")

extern Gdiplus::Image* backgroundImage;
extern HINSTANCE hInstance;
extern HWND hGameWindow;
extern HWND hMainWindow;  // Добавьте эту строку


using namespace Gdiplus;

// ===============================
// ГЛОБАЛЬНЫЕ ПЕРЕМЕННЫЕ
// ===============================
int g_currentTaskID = 1;
int g_currentComplexityID = 1;
int g_progress[3] = { 0 };
int gradientOffset1 = 0;
bool g_taskCompleted[20] = { false };
float g_progressAnim[3] = { 0 };
int g_progressStartX = 700;
int g_progressStartY = 0;
// В глобальные переменные
bool g_showErrorFlash = false;
int g_errorFlashTimer = 0;


// ===============================
// DEFINES
// ===============================
#define ID_BACK 100
#define ID_TEXTBOX 101 
#define ID_TEXTBOX2 102
#define ID_TEXTBOX3 103 
#define ID_BUTTON_START 20
#define IDM_NICKNAME   7
#define IDM_LEVEL 40
#define ID_SECTION1 2000
#define ID_SECTION2 2001
#define ID_SECTION3 2002
#define ID_PROGRESS1 2100
#define ID_PROGRESS2 2101
#define ID_PROGRESS3 2102
#define ID_SELECTED 3000
#define ID_TOGGLE_TEXT 5000
// В начале файла после других defines
#define WM_UPDATE_STATS (WM_USER + 102)  // Должно совпадать с MainMenu

// ===============================
// ГЛОБАЛЬНЫЕ ХЕНДЛЫ
// ===============================
HWND hTempMessage = nullptr;
static HBRUSH g_hStaticBrush = nullptr;
HWND hProgressBars[3];
HWND hLabels[3];
static HWND hButtonNickname = nullptr;

// ===============================
// ГЛОБАЛЬНЫЕ ФЛАГИ
// ===============================
bool block4 = false;
bool block5 = false;
bool g_showDenied4 = false;
bool g_showDenied5 = false;
bool g_gameWindowClassRegistered = false;
bool g_showTextBlocks = true;

User g_gameCurrentUser;

// 🔥 ДОБАВИТЬ НОВЫЕ СООБЩЕНИЯ
#define WM_UPDATE_PROGRESS (WM_USER + 100)
#define WM_UPDATE_USER     (WM_USER + 101)
HWND CreateStartWindow(HWND hParent);
LRESULT CALLBACK StartWndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);

// ===============================
// ГЛОБАЛЬНЫЕ ПЕРЕМЕННЫЕ
// ===============================
int g_textAreaX = 500;      // X координата области текста
int g_textAreaY = 0;        // Y координата области текста
int g_textAreaWidth = 800;   // Ширина области текста
int g_textAreaHeight = 200;   // Высота области текста WM_UPDATE_PROGRESS  WM_COMMAND 
const wchar_t* sectionTitles[] = { L"База", L"Продвинутый", L"В разработке" };

// ===============================
// ФУНКЦИИ
// ===============================
int GetProgressForComplexity(int complexityID)
{
    return GetUserProgressInComplexity(g_gameCurrentUser.userID, complexityID);
}

#define TIMER_MESSAGE 2

void ShowTemporaryMessage(int selectedComplexity, HWND hWndParent, const std::wstring& text)
{
    if (hTempMessage)
    {
        DestroyWindow(hTempMessage);
        hTempMessage = nullptr;
    }

    RECT rc;
    GetClientRect(hWndParent, &rc);

    int width = 505;
    int height = 25;

    int x = (rc.right - width) / 2;
    int y = (rc.bottom - height) / 2;

    if (selectedComplexity == 4)
        y += 80;
    else if (selectedComplexity == 5)
        y += 120;

    hTempMessage = CreateWindowW(
        L"STATIC",
        text.c_str(),
        WS_CHILD | WS_VISIBLE | SS_CENTER | SS_CENTERIMAGE,
        x, y, width, height,
        hWndParent,
        (HMENU)9999,
        hInstance,
        nullptr
    );

    SetTimer(hWndParent, TIMER_MESSAGE, 1000, NULL);
}

void UpdateProgressBar(int value, int index)
{
    if (index < 1 || index > 3)
        return;

    value = max(0, min(100, value));
    g_progress[index - 1] = value;

    RECT r;
    r.left = g_progressStartX;
    r.right = g_progressStartX + 300;
    r.top = g_progressStartY + (index - 1) * 40;
    r.bottom = r.top + 20;

    InvalidateRect(GetParent(hLabels[index - 1]), &r, FALSE);
}

void LoadTasks()
{
    try
    {
        // Очищаем массив
        for (int i = 0; i < 20; i++)
        {
            g_taskCompleted[i] = false;
        }

        // 🔥 ПОЛУЧАЕМ СПИСОК ВЫПОЛНЕННЫХ ЗАДАЧ ИЗ НОВОЙ ФУНКЦИИ
        std::vector<int> completedTasks = GetUserCompletedTasks(g_gameCurrentUser.userID, g_currentComplexityID);

        // Отмечаем выполненные задачи
        for (int taskID : completedTasks) {
            if (taskID >= 1 && taskID <= 20) {
                g_taskCompleted[taskID - 1] = true;
            }
        }

        // 🔥 БЛОКИРУЕМ КНОПКИ ВЫПОЛНЕННЫХ ЗАДАЧ (если окно уже создано)
        if (hGameWindow && IsWindow(hGameWindow)) {
            for (int i = 0; i < 20; i++) {
                HWND hBtn = GetDlgItem(hGameWindow, ID_BUTTON_START + i);
                if (hBtn) {
                    // ВСЕ КНОПКИ ВСЕГДА АКТИВНЫ
                    EnableWindow(hBtn, TRUE);
                    InvalidateRect(hBtn, NULL, TRUE);
                }
            }
        }
    }
    catch (...)
    {
        MessageBox(nullptr, L"Ошибка загрузки задач!", L"Ошибка", MB_ICONERROR);
    }
}

void UpdateLocks()
{
    // Получаем прогресс пользователя в разделах
    int p1 = GetUserProgressInComplexity(g_gameCurrentUser.userID, 1);
    int p2 = GetUserProgressInComplexity(g_gameCurrentUser.userID, 2);
    int p3 = GetUserProgressInComplexity(g_gameCurrentUser.userID, 3);

    // Убрать блоки для 4 и 5 разделов
    wchar_t debugMsg[256];
    swprintf_s(debugMsg, L"Progress: p1=%d%%, p2=%d%%, p3=%d%%",
        p1, p2, p3);
    OutputDebugStringW(debugMsg);
}

// ===============================
// СОЗДАНИЕ ИГРОВОГО ОКНА
// ===============================

// В начале программы или при создании окна
// ===============================
// НОВЫЕ ФУНКЦИИ ДЛЯ РАБОТЫ С БД
// ===============================

// Функция инициализации системы (вызывается 1 раз при запуске)
void InitializeGameSystem() {
    // Создаем/обновляем базу данных
    CreateDatabase();

    // Устанавливаем баллы для задач (если их нет)
    InitializeTaskScores();

    // Пересчитываем статистику всех пользователей
    RecalculateAllUsersStats();

    std::cout << "✅ Система инициализирована\n";
}

// Проверка доступности раздела
// Проверка доступности раздела
bool IsComplexityAvailable(int complexityID) {
    if (complexityID == 1) return true;  // Раздел 1 всегда доступен

    if (complexityID == 2) {
        // Раздел 2 доступен если:
        // 1. Пользователь - эксперт (isExpert == true)
        // 2. ИЛИ пройдено 60% в разделе 1
        if (g_gameCurrentUser.isExpert) return true;
        int p1 = GetUserProgressInComplexity(g_gameCurrentUser.userID, 1);
        return (p1 >= 60);
    }

    if (complexityID == 3) {
        // Раздел 3 ВСЕГДА ЗАБЛОКИРОВАН
        return false;
    }

    return false;
}

HWND CreateGameWindow(User* user)
{
    static bool systemInitialized = false;
    if (!systemInitialized) {
        InitializeGameSystem();
        systemInitialized = true;
    }
    // Если окно уже существует, просто показываем его
    if (hGameWindow && IsWindow(hGameWindow))
    {
        ShowWindow(hGameWindow, SW_SHOW);
        SetForegroundWindow(hGameWindow);

        // 🔥 ДАЖЕ ЕСЛИ ОКНО СУЩЕСТВУЕТ, ОБНОВЛЯЕМ ДАННЫЕ ПОЛЬЗОВАТЕЛЯ WM_UPDATE_PROGRESS
        if (user && user->userID > 0)
        {
            // Перезагружаем пользователя из БД, чтобы получить актуальные списки задач
            User refreshedUser;
            if (LoginUserByNickname(user->nickname, user->password, refreshedUser))
            {
                g_gameCurrentUser = refreshedUser;

                // Обновляем кнопку с ником
                HWND hNicknameButton = GetDlgItem(hGameWindow, IDM_NICKNAME);
                if (hNicknameButton)
                {
                    wchar_t buttonText[200];
                    swprintf_s(buttonText, L"%s (ID: %d)", refreshedUser.nickname.c_str(), refreshedUser.userID);
                    SetWindowText(hNicknameButton, buttonText);
                    InvalidateRect(hNicknameButton, NULL, TRUE);
                }

                // Перезагружаем задачи
                LoadTasks();
                UpdateLocks();

                // Обновляем прогресс-бары
                for (int i = 0; i < 3; ++i)
                {
                    int progress = GetProgressForComplexity(i + 1);
                    UpdateProgressBar(progress, i + 1);
                }

                InvalidateRect(hGameWindow, NULL, TRUE);
            }
        }

        return hGameWindow;
    }

    // Сохраняем пользователя в глобальную переменную
    if (user && user->userID > 0)
    {
        g_gameCurrentUser = *user;
    }
    else
    {
        g_gameCurrentUser = User();  // Пустой пользователь
    }

    int screenWidth = GetSystemMetrics(SM_CXSCREEN);
    int screenHeight = GetSystemMetrics(SM_CYSCREEN);

    if (!g_gameWindowClassRegistered)
    {
        WNDCLASS wc = { 0 };
        wc.lpfnWndProc = GameWndProc;
        wc.hInstance = hInstance;
        wc.lpszClassName = L"GameWindowClass";
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.hbrBackground = nullptr;

        RegisterClass(&wc);
        g_gameWindowClassRegistered = true;
    }

    // Создаем окно напрямую, без участия главного меню
    HWND hWnd = CreateWindowEx(
        0,
        L"GameWindowClass",
        L"Выбор уровней",
        WS_POPUP | WS_VISIBLE,
        0, 0, screenWidth, screenHeight,
        nullptr, nullptr, hInstance, nullptr
    );

    if (!hWnd)
        return nullptr;

    hGameWindow = hWnd;  // ← СОХРАНЯЕМ ГЛОБАЛЬНЫЙ ХЕНДЛ

    // Создаем кнопку "Назад"
    CreateWindowW(L"BUTTON", L"Назад", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
        100, screenHeight / 2 - 200, 225, 50, hWnd, (HMENU)ID_BACK, hInstance, nullptr);

    RECT rcClient;
    GetClientRect(hWnd, &rcClient);
    int centerX = 505;
    int centerY = (rcClient.bottom - rcClient.top) / 2 - 175;
    int textWidth = 310;
    int textHeight = 50;

    // При создании кнопки в CreateGameWindow()
    std::wstring buttonText = L"Текущий раздел: " + std::to_wstring(g_currentComplexityID);

    const wchar_t* sectionNames[] = {
        L"Начальный",
        L"Средний",
        L"Продвинутый",
        L"Экспертный",
        L"Мастер-уровень"
    };

    int index = g_currentComplexityID - 1;
    if (index >= 0 && index < 5)
    {
        buttonText = L"Текущий раздел: " + std::to_wstring(g_currentComplexityID) +
            L" - " + sectionNames[index];
    }

    HWND hDifficultyButton = CreateWindowW(
        L"BUTTON",
        buttonText.c_str(),
        WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
        centerX - textWidth / 2,
        centerY - textHeight / 2,
        textWidth,
        textHeight,
        hWnd,
        (HMENU)IDM_LEVEL,
        hInstance,
        nullptr
    );

    // Кнопка "Скрыть текст" теперь на месте "Настроек" (слева)
    CreateWindowW(
        L"BUTTON",
        g_showTextBlocks ? L"Скрыть текст" : L"Показать текст",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
        100, 600, 200, 50,
        hWnd, (HMENU)ID_TOGGLE_TEXT, hInstance, nullptr);

    // Создаем 20 кнопок задач
    const int btnWidth = 100;
    const int btnHeight = 60;
    const int btnSpacingX = 15;
    const int btnSpacingY = 15;
    const int buttonsPerRow = 5;
    int startX = 100;
    int startY = screenHeight / 2 - 130;

    for (int i = 0; i < 20; ++i)
    {
        int row = i / buttonsPerRow;
        int col = i % buttonsPerRow;
        int x = startX + col * (btnWidth + btnSpacingX);
        int y = startY + row * (btnHeight + btnSpacingY);
        wchar_t buttonText[3];
        wsprintf(buttonText, L"%d", i + 1);
        CreateWindowW(L"BUTTON", buttonText, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
            x, y, btnWidth, btnHeight, hWnd, (HMENU)(ID_BUTTON_START + i), hInstance, nullptr);
    }

    LoadTasks();

    int sectionStartX = 700;
    int sectionStartY = startY;

    CreateWindowW(L"BUTTON", L"Выберите раздел для прохождения", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
        700, startY - 70, 530, 50, hWnd, (HMENU)ID_SELECTED, hInstance, nullptr);

    // Создаем 5 кнопок сложности WM_DRAWITEM 
    const int sectionBtnWidth = 163;
    const int sectionBtnHeight = 40;
    const int sectionBtnSpacingX = 20;


    for (int i = 0; i < 3; ++i)
    {
        int x = sectionStartX + i * (sectionBtnWidth + sectionBtnSpacingX);
        int y = sectionStartY;

        HWND hBtn = CreateWindowW(L"BUTTON", sectionTitles[i], WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
            x, y, sectionBtnWidth, sectionBtnHeight, hWnd, (HMENU)(ID_SECTION1 + i), hInstance, nullptr);

        // Проверяем доступность раздела и устанавливаем состояние кнопки
        bool isAvailable = IsComplexityAvailable(i + 1);
        EnableWindow(hBtn, isAvailable);
    }

    // Прогресс-бары
    const int progressBarHeight = 20;
    const int progressBarSpacingY = 20;
    const int progressBarWidth = 300;
    const int labelWidth = 220;
    const int labelHeight = 20;
    const int progressTopOffset = 70;

    g_progressStartY = sectionStartY + sectionBtnHeight + progressTopOffset;

    for (int i = 0; i < 3; ++i)
    {
        int complexityID = i + 1;
        int progressPercent = GetProgressForComplexity(complexityID);

        // Инициализируем значения прогресса
        g_progress[i] = progressPercent;
        g_progressAnim[i] = (float)progressPercent;

        int y = g_progressStartY + i * (progressBarHeight + progressBarSpacingY);

        HWND hLabel = CreateWindowW(
            L"STATIC", L"",
            WS_CHILD | WS_VISIBLE | SS_CENTER,
            g_progressStartX + progressBarWidth + 10,
            y,
            labelWidth, labelHeight,
            hWnd,
            (HMENU)(ID_PROGRESS1 + 100 + i),
            hInstance,
            nullptr
        );

        hLabels[i] = hLabel;

        // Устанавливаем текст лейбла
        wchar_t text[64];
        swprintf_s(text, 64, L"Раздел %d: Пройдено %d%%", complexityID, progressPercent);
        SetWindowText(hLabel, text);
    }

    // Сохраняем окно в глобальную переменную
    hGameWindow = hWnd;

    // Показываем окно
    ShowWindow(hWnd, SW_SHOW);
    UpdateWindow(hWnd);

    return hWnd;
}

// ===============================
// ОБРАБОТЧИК ИГРОВОГО ОКНА
// ===============================
LRESULT CALLBACK GameWndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_CREATE:
    {
        hButtonNickname = CreateWindowW(L"BUTTON", L"Никнейм (ФИО)", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
            0, 0, 150, 50, hWnd, (HMENU)IDM_NICKNAME, hInstance, nullptr);
        SendMessage(hWnd, WM_SIZE, 0, 0);
        SetTimer(hWnd, 555, 1000, NULL);
        SetTimer(hWnd, 1, 100, NULL);  // ← как в MainMenu (60 мс)
        // Создаем кисть для фона лейблов
        if (!g_hStaticBrush)
            g_hStaticBrush = CreateSolidBrush(RGB(0, 120, 215)); // Синий фон как у кнопки
        break;
    }

    case WM_UPDATE_PROGRESS:
    {
        // Обновляем прогресс-бары для всех разделов
        for (int i = 0; i < 3; ++i)
        {
            int progress = GetProgressForComplexity(i + 1);
            UpdateProgressBar(progress, i + 1);
        }

        // Обновляем блокировки разделов
        UpdateLocks();

        // 🔥 ОБНОВЛЯЕМ СОСТОЯНИЕ КНОПОК РАЗДЕЛОВ
        for (int i = 0; i < 3; ++i)
        {
            HWND hBtn = GetDlgItem(hWnd, ID_SECTION1 + i);
            if (hBtn)
            {
                bool isAvailable = IsComplexityAvailable(i + 1);
                EnableWindow(hBtn, isAvailable);
                InvalidateRect(hBtn, NULL, TRUE);
            }
        }

        // Перезагружаем задачи для текущего раздела
        LoadTasks();

        // 🔥 ДОБАВЛЯЕМ ОТПРАВКУ СООБЩЕНИЯ В ГЛАВНОЕ ОКНО
        if (hMainWindow && IsWindow(hMainWindow)) {
            SendMessage(hMainWindow, WM_UPDATE_STATS, 0, 0);
        }

        // Перерисовываем все кнопки задач
        for (int i = 0; i < 20; i++)
        {
            HWND hBtn = GetDlgItem(hWnd, ID_BUTTON_START + i);
            if (hBtn)
                InvalidateRect(hBtn, NULL, TRUE);
        }

        // Обновляем окно
        InvalidateRect(hWnd, NULL, TRUE);
        return 0;
    }

    case WM_UPDATE_USER:
    {
        User* user = (User*)lParam;
        if (user && user->userID > 0)
        {
            g_gameCurrentUser = *user;  // Сохраняем в глобальную переменную

            HWND hNicknameButton = GetDlgItem(hWnd, IDM_NICKNAME);
            if (hNicknameButton)
            {
                wchar_t buttonText[200];
                swprintf_s(buttonText, L"%s (ID: %d)", user->nickname.c_str(), user->userID);
                SetWindowText(hNicknameButton, buttonText);
                InvalidateRect(hNicknameButton, NULL, TRUE);
                UpdateWindow(hNicknameButton);
            }
        }
        return 0;
    }

    case WM_TIMER:
    {
        if (wParam == 1)
        {
            gradientOffset1 += 5;

            // Перерисовываем кнопки
            for (int i = 0; i < 20; i++)
            {
                HWND hBtn = GetDlgItem(hWnd, ID_BUTTON_START + i);
                if (hBtn) InvalidateRect(hBtn, NULL, FALSE);
            }

            for (int i = 0; i < 3; i++)
            {
                HWND hBtn = GetDlgItem(hWnd, ID_SECTION1 + i);
                if (hBtn) InvalidateRect(hBtn, NULL, FALSE);
            }

            HWND hBack = GetDlgItem(hWnd, ID_BACK);
            HWND hNickname = GetDlgItem(hWnd, IDM_NICKNAME);
            HWND hLevel = GetDlgItem(hWnd, IDM_LEVEL);
            HWND hSelected = GetDlgItem(hWnd, ID_SELECTED);
            HWND hToggle = GetDlgItem(hWnd, ID_TOGGLE_TEXT);
            if (hToggle) InvalidateRect(hToggle, NULL, FALSE);

            if (hBack) InvalidateRect(hBack, NULL, FALSE);
            if (hNickname) InvalidateRect(hNickname, NULL, FALSE);
            if (hLevel) InvalidateRect(hLevel, NULL, FALSE);
            if (hSelected) InvalidateRect(hSelected, NULL, FALSE);
        }
        else if (wParam == 1000) // Таймер для сброса красной вспышки
        {
            if (g_errorFlashTimer > 0)
            {
                g_errorFlashTimer--;
                if (g_errorFlashTimer == 0)
                {
                    g_showErrorFlash = false;
                    KillTimer(hWnd, 1000);

                    // Перерисовываем кнопки для сброса красного цвета
                    for (int i = 0; i < 20; i++)
                    {
                        HWND hBtn = GetDlgItem(hWnd, ID_BUTTON_START + i);
                        if (hBtn)
                            InvalidateRect(hBtn, NULL, TRUE);
                    }
                }
            }
        }
        else if (wParam == 999)
        {
            KillTimer(hWnd, 999);
            g_showDenied4 = false;
            g_showDenied5 = false;

            // Сбрасываем красный цвет
            g_showErrorFlash = false;

            // Восстанавливаем текст в кнопке IDM_LEVEL
            HWND hDifficultyButton = GetDlgItem(hWnd, IDM_LEVEL);
            if (hDifficultyButton)
            {
                wchar_t buf[128];

                // Массив названий разделов
                const wchar_t* sectionNames[] = {
                    L"Начальный уровень",
                    L"Средний уровень",
                    L"Продвинутый уровень",
                    L"Экспертный уровень",
                    L"Мастер-уровень"
                };

                int index = g_currentComplexityID - 1;
                if (index >= 0 && index < 5)
                {
                    wsprintf(buf, L"Текущий раздел: %d - %s", g_currentComplexityID, sectionNames[index]);
                }
                else
                {
                    wsprintf(buf, L"Текущий раздел: %d", g_currentComplexityID);
                }

                SetWindowText(hDifficultyButton, buf);
                InvalidateRect(hDifficultyButton, nullptr, TRUE);
            }

            for (int i = 0; i < 20; i++)
            {
                HWND hBtn = GetDlgItem(hWnd, ID_BUTTON_START + i);
                if (hBtn)
                {
                    EnableWindow(hBtn, TRUE);
                    InvalidateRect(hBtn, NULL, TRUE);
                }
            }

            InvalidateRect(hWnd, NULL, TRUE);
        }
        break;
    }

    case WM_SIZE:
    {
        int width = LOWORD(lParam);
        int height = HIWORD(lParam);
        const int btnWidth = 150;
        const int btnHeight = 100;
        const int textBoxWidth = 400;
        const int textBoxHeight = 120;
        const int spacing = 20;
        const int textBoxSpacing = 10;

        int centerX = width / 2;
        int centerY = height / 2;

        HWND hBackButton = GetDlgItem(hWnd, ID_BACK);
        SetWindowPos(hBackButton, nullptr,
            centerX - btnWidth + 400,
            centerY - btnHeight - 500,
            btnWidth, btnHeight, SWP_NOZORDER);

        HWND hTextBox1 = GetDlgItem(hWnd, ID_TEXTBOX);
        SetWindowPos(hTextBox1, nullptr,
            centerX - textBoxWidth / 2,
            centerY + btnHeight / 2 + spacing,
            textBoxWidth, textBoxHeight, SWP_NOZORDER);

        HWND hTextBox2 = GetDlgItem(hWnd, ID_TEXTBOX2);
        SetWindowPos(hTextBox2, nullptr,
            centerX - textBoxWidth / 2,
            centerY + btnHeight / 2 + spacing + textBoxHeight + textBoxSpacing,
            textBoxWidth, textBoxHeight, SWP_NOZORDER);

        HWND hTextBox3 = GetDlgItem(hWnd, ID_TEXTBOX3);
        SetWindowPos(hTextBox3, nullptr,
            centerX - textBoxWidth / 2,
            centerY + btnHeight / 2 + spacing + (textBoxHeight + textBoxSpacing) * 2,
            textBoxWidth, textBoxHeight, SWP_NOZORDER);

        HWND hButtonNickname = GetDlgItem(hWnd, IDM_NICKNAME);
        SetWindowPos(hButtonNickname, nullptr, 1075, 25, 200, 25, SWP_NOZORDER);
        break;
    }

    case WM_CTLCOLORSTATIC:
    {
        HDC hdcStatic = (HDC)wParam;
        HWND hwndStatic = (HWND)lParam;
        int id = GetDlgCtrlID(hwndStatic);

        // Для лейблов прогресс-баров
        if (id >= ID_PROGRESS1 + 100 && id < ID_PROGRESS1 + 105)
        {
            // Белый текст
            SetTextColor(hdcStatic, RGB(0, 0, 0));
            // Непрозрачный фон
            SetBkMode(hdcStatic, OPAQUE);
            // Синий фон
            SetBkColor(hdcStatic, RGB(0, 120, 215));

            // Возвращаем синюю кисть
            return (INT_PTR)g_hStaticBrush;
        }
        break;
    }

    case WM_COMMAND:
    {
        switch (LOWORD(wParam))
        {

        case ID_BACK:
            DestroyWindow(hWnd);     // уничтожаем окно
            hGameWindow = nullptr;   // обнуляем указатель
            break;

        case ID_TEXTBOX:
        case ID_TEXTBOX2:
        case ID_TEXTBOX3:
            if (HIWORD(wParam) == EN_CHANGE)
            {
                HWND hTextBox = GetDlgItem(hWnd, LOWORD(wParam));
                wchar_t buffer[256];
                GetWindowTextW(hTextBox, buffer, 256);
            }
            break;

        case ID_TOGGLE_TEXT:
        {
            g_showTextBlocks = !g_showTextBlocks;

            HWND hBtn = GetDlgItem(hWnd, ID_TOGGLE_TEXT);
            if (hBtn)
            {
                SetWindowText(hBtn, g_showTextBlocks ? L"Скрыть текст" : L"Показать текст");
            }

            InvalidateRect(hWnd, NULL, TRUE);
            return 0;
        }

        default:
            // Кнопки сложности (Разделы 1-5)
// Кнопки сложности (Разделы 1-3)
            if (LOWORD(wParam) >= ID_SECTION1 && LOWORD(wParam) <= ID_SECTION3)
            {
                int selectedComplexity = LOWORD(wParam) - ID_SECTION1 + 1;

                // Используем функцию IsComplexityAvailable для проверки
                bool isAvailable = IsComplexityAvailable(selectedComplexity);

                if (!isAvailable)
                {
                    // Показываем сообщение о блокировке
                    if (selectedComplexity == 2)
                    {
                        MessageBoxW(hWnd,
                            L"Раздел 2 'Продвинутый' недоступен!\n\n"
                            L"Условия доступа:\n"
                            L"• Статус эксперта, ИЛИ\n"
                            L"• Пройти 60% в разделе 1 (База)",
                            L"Раздел заблокирован", MB_ICONINFORMATION);
                    }
                    else if (selectedComplexity == 3)
                    {
                        MessageBoxW(hWnd,
                            L"Раздел 3 'В разработке' временно недоступен!\n\n"
                            L"Раздел будет добавлен в следующих обновлениях.",
                            L"Раздел заблокирован", MB_ICONINFORMATION);
                    }
                    return 0;
                }

                // Если раздел доступен - переключаемся
                g_currentComplexityID = selectedComplexity;
                LoadTasks();
                UpdateLocks();

                // Обновляем состояние кнопок задач
                for (int i = 0; i < 20; i++)
                {
                    HWND hBtn = GetDlgItem(hWnd, ID_BUTTON_START + i);
                    if (hBtn)
                    {
                        bool isCompleted = IsTaskCompletedByUser(g_gameCurrentUser.userID, i + 1, selectedComplexity);
                        EnableWindow(hBtn, !isCompleted);
                        InvalidateRect(hBtn, NULL, TRUE);
                    }
                }

                // Обновляем прогресс-бары (только для 3 разделов)
                for (int i = 0; i < 3; ++i)
                {
                    int progress = GetUserProgressInComplexity(g_gameCurrentUser.userID, i + 1);
                    UpdateProgressBar(progress, i + 1);
                }

                // Обновляем текст кнопки с текущим разделом
                HWND hDifficultyButton = GetDlgItem(hWnd, IDM_LEVEL);
                if (hDifficultyButton)
                {
                    wchar_t buf[128];
                    const wchar_t* sectionNames[] = {
                        L"База",
                        L"Продвинутый",
                        L"В разработке"
                    };

                    wsprintf(buf, L"Текущий раздел: %d - %s",
                        g_currentComplexityID,
                        sectionNames[selectedComplexity - 1]);
                    SetWindowText(hDifficultyButton, buf);
                    InvalidateRect(hDifficultyButton, nullptr, TRUE);
                }

                // Перерисовываем окно
                InvalidateRect(hWnd, NULL, TRUE);
                return 0;
            }

            // Кнопки задач (1-20)
            if (LOWORD(wParam) >= ID_BUTTON_START && LOWORD(wParam) < ID_BUTTON_START + 20)
            {
                int taskID = LOWORD(wParam) - ID_BUTTON_START + 1;

                // Дополнительная проверка: доступен ли текущий раздел?
                bool isComplexityAvailable = true;
                if (g_currentComplexityID == 4)
                {
                    int p1 = GetUserProgressInComplexity(g_gameCurrentUser.userID, 1);
                    int p2 = GetUserProgressInComplexity(g_gameCurrentUser.userID, 2);
                    int p3 = GetUserProgressInComplexity(g_gameCurrentUser.userID, 3);
                    isComplexityAvailable = (p1 >= 60 && p2 >= 60 && p3 >= 60);
                }
                else if (g_currentComplexityID == 5)
                {
                    int p4 = GetUserProgressInComplexity(g_gameCurrentUser.userID, 4);
                    isComplexityAvailable = (p4 >= 60);
                }

                if (!isComplexityAvailable)
                {
                    MessageBoxW(hWnd,
                        L"Этот раздел сейчас недоступен!\n\n"
                        L"Вернитесь на доступный раздел для выполнения заданий.",
                        L"Раздел заблокирован",
                        MB_ICONINFORMATION);
                    return 0;
                }

                g_currentTaskID = taskID;

                // Получаем задачу
                TaskData task = GetTaskByIDAndComplexity(taskID, g_currentComplexityID);

                // Создаем окно тренажера
                HWND hStartWnd = CreateStartWindow(nullptr);

                // Устанавливаем текст задачи
                HWND hTaskText = GetDlgItem(hStartWnd, ID_TEXTBOX);
                if (hTaskText)
                {
                    SetWindowText(hTaskText, task.taskText.c_str());
                }

                // Передаем имя таблицы и сложность
                std::wstring tableName = task.nameTable;
                SendMessage(hStartWnd, WM_USER + 1, (WPARAM)g_currentComplexityID, (LPARAM)tableName.c_str());

                ShowWindow(hStartWnd, SW_SHOW);
                SetForegroundWindow(hStartWnd);

                return 0;
            }
            break;
        }
    }
    break;



    case WM_CTLCOLORBTN:
    {
        HDC hdc = (HDC)wParam;
        HWND hwnd = (HWND)lParam;

        // Создаем прозрачную кисть
        SetBkMode(hdc, TRANSPARENT);

        // Возвращаем кисть для фона (нужно сохранить где-то)
        static HBRUSH hBrush = CreateSolidBrush(RGB(240, 240, 240)); // Цвет фона родительского окна
        return (LRESULT)hBrush;
    }

    case WM_DRAWITEM:
    {
        LPDRAWITEMSTRUCT pdis = (LPDRAWITEMSTRUCT)lParam;

        if (!pdis || pdis->CtlType != ODT_BUTTON)
            break;

        SetBkMode(pdis->hDC, TRANSPARENT);

        // =========================
        // КНОПКИ ЗАДАЧ (1-20)
        // =========================
// =========================
// КНОПКИ ЗАДАЧ (1-20)
// =========================
        if (pdis->CtlID >= ID_BUTTON_START && pdis->CtlID < ID_BUTTON_START + 20)
        {
            int taskID = pdis->CtlID - ID_BUTTON_START + 1;
            int width = pdis->rcItem.right - pdis->rcItem.left;
            int height = pdis->rcItem.bottom - pdis->rcItem.top;

            // ✅ КРАСНАЯ ВСПЫШКА ПРИ ОШИБКЕ
            if (g_showErrorFlash)
            {
                // Создаем скругленный регион
                HRGN hRgn = CreateRoundRectRgn(0, 0, width, height, 20, 20);
                SelectClipRgn(pdis->hDC, hRgn);

                // Заливаем красным
                HBRUSH hRedBrush = CreateSolidBrush(RGB(255, 0, 0));
                RECT localRect = { 0, 0, width, height };
                FillRect(pdis->hDC, &localRect, hRedBrush);
                DeleteObject(hRedBrush);

                // Восстанавливаем регион
                SelectClipRgn(pdis->hDC, NULL);
                DeleteObject(hRgn);

                // Рисуем рамку (чтобы сохранить оранжевую обводку)
                HPEN hPen = CreatePen(PS_SOLID, 1, RGB(255, 150, 0));
                HPEN oldPen = (HPEN)SelectObject(pdis->hDC, hPen);
                HBRUSH hNullBrush = (HBRUSH)GetStockObject(NULL_BRUSH);
                HBRUSH oldBrush = (HBRUSH)SelectObject(pdis->hDC, hNullBrush);
                RoundRect(pdis->hDC, 0, 0, width, height, 20, 20);
                SelectObject(pdis->hDC, oldBrush);
                SelectObject(pdis->hDC, oldPen);
                DeleteObject(hPen);

                // Текст белым цветом
                wchar_t text[3];
                wsprintfW(text, L"%d", taskID);
                SetTextColor(pdis->hDC, RGB(255, 255, 255));
                SetBkMode(pdis->hDC, TRANSPARENT);
                DrawTextW(pdis->hDC, text, -1, &pdis->rcItem, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                return TRUE;
            }

            // Hover проверка
            POINT pt;
            GetCursorPos(&pt);
            ScreenToClient(pdis->hwndItem, &pt);
            RECT localRectHover = { 0, 0, width, height };
            bool isHover = PtInRect(&localRectHover, pt);

            TRIVERTEX vertex[2];
            GRADIENT_RECT gRect = { 0, 1 };
            bool isCompleted = g_taskCompleted[taskID - 1];

            // Сначала заливаем фон кнопки цветом фона окна (синий)
            HBRUSH hBgBrush = CreateSolidBrush(RGB(0, 0, 139));
            FillRect(pdis->hDC, &pdis->rcItem, hBgBrush);
            DeleteObject(hBgBrush);

            // Скругленная область
            HRGN hRgn = CreateRoundRectRgn(0, 0, width, height, 20, 20);
            HRGN hOldRgn = CreateRectRgn(0, 0, 0, 0);
            int hasOldRgn = GetClipRgn(pdis->hDC, hOldRgn);
            SelectClipRgn(pdis->hDC, hRgn);

            if (isHover)
            {
                // ✅ БЫСТРАЯ АНИМАЦИЯ ДЛЯ ОРАНЖЕВОГО ГРАДИЕНТА
                float tFast = (sin(gradientOffset1 * 0.2f) + 1.0f) / 2.0f;

                vertex[0].x = 0;
                vertex[0].y = 0;
                vertex[1].x = width;
                vertex[1].y = height;

                vertex[0].Red = (255) << 8;
                vertex[0].Green = (180 + (int)(60 * tFast)) << 8;
                vertex[0].Blue = 0;
                vertex[1].Red = (255) << 8;
                vertex[1].Green = (100 + (int)(80 * tFast)) << 8;
                vertex[1].Blue = 0;
            }
            else
            {
                // Обычный градиент (красный/зеленый) - МЕДЛЕННАЯ АНИМАЦИЯ или без анимации
                float tSlow = (sin(gradientOffset1 * 0.05f) + 1.0f) / 2.0f;
                int baseR, baseG, baseB;

                if (!isCompleted)
                {
                    baseR = 200; baseG = 40; baseB = 40;
                }
                else
                {
                    baseR = 40; baseG = 200; baseB = 40;
                }

                int r1 = baseR + (int)(40 * tSlow);
                int g1 = baseG + (int)(40 * tSlow);
                int b1 = baseB + (int)(40 * tSlow);
                int r2 = max(0, baseR - (int)(30 * tSlow));
                int g2 = max(0, baseG - (int)(30 * tSlow));
                int b2 = max(0, baseB - (int)(30 * tSlow));

                vertex[0].x = 0;
                vertex[0].y = 0;
                vertex[0].Red = r1 << 8;
                vertex[0].Green = g1 << 8;
                vertex[0].Blue = b1 << 8;

                vertex[1].x = width;
                vertex[1].y = height;
                vertex[1].Red = r2 << 8;
                vertex[1].Green = g2 << 8;
                vertex[1].Blue = b2 << 8;
            }

            // Рисуем градиент
            GradientFill(pdis->hDC, vertex, 2, &gRect, 1, GRADIENT_FILL_RECT_H);

            // Восстанавливаем область
            if (hasOldRgn)
                SelectClipRgn(pdis->hDC, hOldRgn);
            else
                SelectClipRgn(pdis->hDC, NULL);
            DeleteObject(hOldRgn);
            DeleteObject(hRgn);

            // Текст
            wchar_t text[3];
            wsprintfW(text, L"%d", taskID);

            if (isHover)
                SetTextColor(pdis->hDC, RGB(0, 0, 0));
            else
                SetTextColor(pdis->hDC, RGB(0, 0, 0));

            DrawTextW(pdis->hDC, text, -1, &pdis->rcItem, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            return TRUE;
        }

        // =========================
        // КНОПКИ СЛОЖНОСТИ (Раздел 1-5) WM_PAINT 
        // =========================
// =========================
// КНОПКИ СЛОЖНОСТИ (Раздел 1-5)
// =========================
        if (pdis->CtlID >= ID_SECTION1 && pdis->CtlID <= ID_SECTION3)
        {
            int index = pdis->CtlID - ID_SECTION1 + 1;
            bool isSelected = (index == g_currentComplexityID);
            int width = pdis->rcItem.right - pdis->rcItem.left;
            int height = pdis->rcItem.bottom - pdis->rcItem.top;

            // ✅ ИСПОЛЬЗУЕМ ФУНКЦИЮ IsComplexityAvailable
            bool isAvailable = IsComplexityAvailable(index);
            bool isEnabled = IsWindowEnabled(pdis->hwndItem);

            // Hover проверка
            POINT pt;
            GetCursorPos(&pt);
            ScreenToClient(pdis->hwndItem, &pt);
            RECT localRectHover = { 0, 0, width, height };
            bool isHover = PtInRect(&localRectHover, pt);

            // Сначала заливаем фон кнопки цветом фона окна (синий)
            HBRUSH hBgBrush = CreateSolidBrush(RGB(0, 0, 139));
            FillRect(pdis->hDC, &pdis->rcItem, hBgBrush);
            DeleteObject(hBgBrush);

            // Скругленная область
            HRGN hRgn = CreateRoundRectRgn(0, 0, width, height, 20, 20);
            SelectClipRgn(pdis->hDC, hRgn);

            // Проверяем, доступна ли кнопка (для 4 и 5)
            isAvailable = true;
            if (index == 4 && !block4)
                isAvailable = false;
            else if (index == 5 && !block5)
                isAvailable = false;

            if (!isAvailable || !isEnabled)
            {
                // 🔒 Заблокировано - серый фон
                HBRUSH hBrush = CreateSolidBrush(RGB(120, 120, 120));
                RECT localRect = { 0, 0, width, height };
                FillRect(pdis->hDC, &localRect, hBrush);
                DeleteObject(hBrush);

                // Текст серым цветом
                SetTextColor(pdis->hDC, RGB(80, 80, 80));
                SetBkMode(pdis->hDC, TRANSPARENT);
                DrawTextW(pdis->hDC, sectionTitles[index - 1], -1, &pdis->rcItem, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                return TRUE;
            }
            else
            {
                bool hasGradientOnHover = (index == 1 || index == 2 || index == 3);

                if (isHover && hasGradientOnHover)
                {
                    // 🔥 ОРАНЖЕВЫЙ ГРАДИЕНТ (hover)
                    TRIVERTEX vertex[2];
                    GRADIENT_RECT gRect = { 0, 1 };

                    float tFast = (sin(gradientOffset1 * 0.5f) + 1.0f) / 2.0f;

                    vertex[0].x = 0;
                    vertex[0].y = 0;
                    vertex[1].x = width;
                    vertex[1].y = height;

                    vertex[0].Red = (255) << 8;
                    vertex[0].Green = (180 + (int)(60 * tFast)) << 8;
                    vertex[0].Blue = 0;

                    vertex[1].Red = (255) << 8;
                    vertex[1].Green = (100 + (int)(80 * tFast)) << 8;
                    vertex[1].Blue = 0;

                    GradientFill(pdis->hDC, vertex, 2, &gRect, 1, GRADIENT_FILL_RECT_H);
                }
                else if (isSelected)
                {
                    // 🔵 ВЫБРАННЫЙ РАЗДЕЛ (постоянная подсветка)
                    HBRUSH hBrush = CreateSolidBrush(RGB(0, 180, 255)); // голубой
                    RECT localRect = { 0, 0, width, height };
                    FillRect(pdis->hDC, &localRect, hBrush);
                    DeleteObject(hBrush);
                }
                else
                {
                    // 🔷 Обычное состояние
                    COLORREF bgColor = isHover ? RGB(0, 150, 245) : RGB(173, 216, 230);

                    HBRUSH hBrush = CreateSolidBrush(bgColor);
                    RECT localRect = { 0, 0, width, height };
                    FillRect(pdis->hDC, &localRect, hBrush);
                    DeleteObject(hBrush);
                }
            }

            // Восстанавливаем область
            SelectClipRgn(pdis->hDC, NULL);
            DeleteObject(hRgn);

            // Текст
            wchar_t text[32];
            wsprintf(text, L"Раздел %d", index);

            // Для заблокированных кнопок текст светлее
            if (!isAvailable)
                SetTextColor(pdis->hDC, RGB(80, 80, 80));
            else if (isHover && (index == 1 || index == 2 || index == 3))
                SetTextColor(pdis->hDC, RGB(0, 0, 0)); // Белый текст на оранжевом градиенте
            else
                SetTextColor(pdis->hDC, RGB(0, 0, 0));

            SetBkMode(pdis->hDC, TRANSPARENT);
            DrawTextW(pdis->hDC, text, -1, &pdis->rcItem, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            return TRUE;
        }

        // =========================
        // КРАСИВЫЕ КНОПКИ
        // =========================
        if (pdis->CtlID == ID_BACK ||
            pdis->CtlID == IDM_NICKNAME || pdis->CtlID == IDM_LEVEL ||
            pdis->CtlID == ID_SELECTED || pdis->CtlID == ID_TOGGLE_TEXT)
        {
            int width = pdis->rcItem.right - pdis->rcItem.left;
            int height = pdis->rcItem.bottom - pdis->rcItem.top;

            // ✅ НОРМАЛЬНЫЙ HOVER (без глюков)
            POINT pt;
            GetCursorPos(&pt);
            RECT rcBtn;
            GetWindowRect(pdis->hwndItem, &rcBtn);
            bool isHover = PtInRect(&rcBtn, pt);

            // Фон (чтобы не было артефактов)
            HBRUSH hBgBrush = CreateSolidBrush(RGB(0, 0, 139));
            FillRect(pdis->hDC, &pdis->rcItem, hBgBrush);
            DeleteObject(hBgBrush);

            // Скругление
            HRGN hRgn = CreateRoundRectRgn(0, 0, width, height, 20, 20);
            SelectClipRgn(pdis->hDC, hRgn);

            // Кнопки с градиентом
            bool hasGradient = (
                pdis->CtlID == ID_BACK ||
                pdis->CtlID == ID_TOGGLE_TEXT); // IDM_NICKNAME удалён!

            if (isHover && hasGradient)
            {
                TRIVERTEX vertex[2];
                GRADIENT_RECT gRect = { 0, 1 };

                float t = (sin(gradientOffset1 * 0.3f) + 1.0f) / 2.0f;

                vertex[0].x = 0;
                vertex[0].y = 0;
                vertex[1].x = width;
                vertex[1].y = height;

                vertex[0].Red = 255 << 8;
                vertex[0].Green = (180 + (int)(60 * t)) << 8;
                vertex[0].Blue = 0;

                vertex[1].Red = 255 << 8;
                vertex[1].Green = (100 + (int)(80 * t)) << 8;
                vertex[1].Blue = 0;

                GradientFill(pdis->hDC, vertex, 2, &gRect, 1, GRADIENT_FILL_RECT_H);
            }
            else
            {
                // 🔥 ТУТ: для IDM_NICKNAME и IDM_LEVEL обычный ховер, для остальных - стандартный
                COLORREF color;

                // Для кнопки с ником и текущим разделом используем обычный ховер
                if (pdis->CtlID == IDM_NICKNAME || pdis->CtlID == IDM_LEVEL)
                {
                    // Как у кнопки "Текущий раздел" - синий фон, при наведении - светлее
                    color = isHover ? RGB(0, 150, 245) : RGB(0, 120, 215);
                }
                else
                {
                    // Для остальных кнопок оставляем стандартный цвет
                    color = isHover ? RGB(0, 150, 245) : RGB(0, 120, 215);
                }

                HBRUSH hBrush = CreateSolidBrush(color);
                RECT r = { 0, 0, width, height };
                FillRect(pdis->hDC, &r, hBrush);
                DeleteObject(hBrush);
            }

            // Убираем clip
            SelectClipRgn(pdis->hDC, NULL);
            DeleteObject(hRgn);

            // Рамка
            HPEN hPen = CreatePen(PS_SOLID, 1, RGB(255, 150, 0));
            HPEN oldPen = (HPEN)SelectObject(pdis->hDC, hPen);

            HBRUSH hNull = (HBRUSH)GetStockObject(NULL_BRUSH);
            HBRUSH oldBrush = (HBRUSH)SelectObject(pdis->hDC, hNull);

            RoundRect(pdis->hDC, 0, 0, width, height, 20, 20);

            SelectObject(pdis->hDC, oldBrush);
            SelectObject(pdis->hDC, oldPen);
            DeleteObject(hPen);

            // Текст
            wchar_t text[128] = L"";
            switch (pdis->CtlID)
            {


            case IDM_NICKNAME:
            {
                if (g_gameCurrentUser.userID > 0)
                {
                    // 🔥 ПОКАЗЫВАЕМ ОЧКИ НА КНОПКЕ
                    swprintf_s(text, 128, L"%s(ID:%d)|Балл: %d",
                        g_gameCurrentUser.nickname.c_str(),
                        g_gameCurrentUser.userID,
                        g_gameCurrentUser.totalScore);
                }
                else
                {
                    wcscpy_s(text, L"Вы не авторизованы");
                }
                break;
            }



            case ID_BACK: wcscpy_s(text, L"Главное меню"); break;

            case ID_SELECTED: wcscpy_s(text, L"Выберите раздел"); break;
            case IDM_LEVEL: GetWindowText(pdis->hwndItem, text, 128); break;
            case ID_TOGGLE_TEXT: GetWindowText(pdis->hwndItem, text, 128); break;
            }

            SetTextColor(pdis->hDC, RGB(0, 0, 0));
            SetBkMode(pdis->hDC, TRANSPARENT);

            RECT txtRect = { 0, 0, width, height };
            DrawTextW(pdis->hDC, text, -1, &txtRect,
                DT_CENTER | DT_VCENTER | DT_SINGLELINE);

            return TRUE;
        }

        break;
    }



    case WM_ERASEBKGND:
    {
        return 1;
    }

    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);
        RECT rect = ps.rcPaint;

        // Фон
        if (backgroundImage && backgroundImage->GetLastStatus() == Ok)
        {
            Graphics graphics(hdc);
            UINT imgWidth = backgroundImage->GetWidth();
            UINT imgHeight = backgroundImage->GetHeight();
            float scale = max((float)rect.right / imgWidth, (float)rect.bottom / imgHeight);
            UINT newWidth = (UINT)(imgWidth * scale);
            UINT newHeight = (UINT)(imgHeight * scale);
            int offsetX = (rect.right - newWidth) / 2;
            int offsetY = (rect.bottom - newHeight) / 2;
            RectF destRect((float)offsetX, (float)offsetY, (float)newWidth, (float)newHeight);
            graphics.DrawImage(backgroundImage, destRect);
        }

        // Получаем кнопку "Возврат"
        HWND hBackButton = GetDlgItem(hWnd, ID_BACK);

        if (g_showTextBlocks) {
            if (hBackButton)
            {
                RECT btnRect;
                GetWindowRect(hBackButton, &btnRect);

                ScreenToClient(hWnd, (LPPOINT)&btnRect);
                ScreenToClient(hWnd, (LPPOINT)&btnRect + 1);

                int textX = btnRect.left;
                int textY = btnRect.top - 105;

                int width = 1130;
                int height = 100;

                RECT blockRect = { textX, textY, textX + width, textY + height };

                // =========================
                // 🔷 ФОН (полупрозрачный)
                // =========================
                HBRUSH bgBrush = CreateSolidBrush(RGB(20, 20, 40)); // тёмно-синий
                FillRect(hdc, &blockRect, bgBrush);
                DeleteObject(bgBrush);

                // =========================
                // 🔶 РАМКА (скруглённая)
                // =========================
                HPEN hPen = CreatePen(PS_SOLID, 2, RGB(255, 150, 0));
                HPEN oldPen = (HPEN)SelectObject(hdc, hPen);

                HBRUSH hNullBrush = (HBRUSH)GetStockObject(NULL_BRUSH);
                HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, hNullBrush);

                RoundRect(hdc,
                    blockRect.left,
                    blockRect.top,
                    blockRect.right,
                    blockRect.bottom,
                    20, 20);

                SelectObject(hdc, oldBrush);
                SelectObject(hdc, oldPen);
                DeleteObject(hPen);

                // =========================
                // 📝 ТЕКСТ (с отступами)
                // =========================
                SetBkMode(hdc, TRANSPARENT);
                SetTextColor(hdc, RGB(255, 255, 255));

                HFONT hFont = CreateFontW(
                    14, 0, 0, 0, FW_NORMAL,
                    FALSE, FALSE, FALSE,
                    DEFAULT_CHARSET, OUT_OUTLINE_PRECIS,
                    CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                    VARIABLE_PITCH, L"Segoe UI"
                );

                HFONT oldFont = (HFONT)SelectObject(hdc, hFont);

                // 🔥 внутренние отступы
                RECT textRect = {
                    blockRect.left + 20,
                    blockRect.top + 15,
                    blockRect.right - 20,
                    blockRect.bottom - 15
                };

                DrawTextW(hdc,
                    L"Выберите раздел, чтобы начать прохождение. В каждом разделе представлены задания, направленные на развитие ваших навыков работы с данными.\n\n"
                    L"Выполняйте задания для повышения прогресса. Вы используете симулированный язык запросов 1С, который интерпретируется как SQL.\n\n"
                    L"Открывайте новые разделы — они предназначены для опытных пользователей. Задания составлены экспертами и адаптируются под ваш уровень подготовки.",
                    -1,
                    &textRect,
                    DT_LEFT | DT_WORDBREAK);

                SelectObject(hdc, oldFont);
                DeleteObject(hFont);
            }
        }

        // Прогресс-бары
        for (int i = 0; i < 3; i++)
        {
            int x = g_progressStartX;
            int y = g_progressStartY + i * 40;
            int width = 300;
            int height = 20;

            // Фон
            HBRUSH bgBrush = CreateSolidBrush(RGB(80, 80, 80));
            RECT bgRect = { x, y, x + width, y + height };
            FillRect(hdc, &bgRect, bgBrush);
            DeleteObject(bgBrush);

            // Прогресс
            int fillWidth = (int)(width * (g_progress[i] / 100.0f));
            HBRUSH fillBrush = CreateSolidBrush(RGB(0, 200, 100));
            RECT fillRect = { x, y, x + fillWidth, y + height };
            FillRect(hdc, &fillRect, fillBrush);
            DeleteObject(fillBrush);

            // Рамка прогресс-бара
            FrameRect(hdc, &bgRect, (HBRUSH)GetStockObject(WHITE_BRUSH));

            // Обновляем текст лейбла
            if (hLabels[i])
            {
                wchar_t text[128];

                // Проверяем блокировку
                if ((i + 1 == 4 && !block4) || (i + 1 == 5 && !block5))
                {
                    swprintf_s(text, 128, L"Раздел %d пока недоступен: 🔒", i + 1);
                }
                else
                {
                    swprintf_s(text, 128, L"Раздел %d: Пройдено %d%%", i + 1, g_progress[i]);
                }

                SetWindowText(hLabels[i], text);

                // РИСУЕМ ОРАНЖЕВУЮ РАМКУ ВОКРУГ ЛЕЙБЛА
                RECT labelRect;
                GetWindowRect(hLabels[i], &labelRect);
                ScreenToClient(hWnd, (LPPOINT)&labelRect);
                ScreenToClient(hWnd, (LPPOINT)&labelRect + 1);

                HPEN hOrangePen = CreatePen(PS_SOLID, 1, RGB(255, 150, 0));
                HPEN oldPen = (HPEN)SelectObject(hdc, hOrangePen);
                HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));

                RoundRect(hdc, labelRect.left, labelRect.top, labelRect.right, labelRect.bottom, 8, 8);

                SelectObject(hdc, oldBrush);
                SelectObject(hdc, oldPen);
                DeleteObject(hOrangePen);
            }
        }

        // ===============================
        // ТЕКСТ ПОД ПРОГРЕСС-БАРАМИ (С БЛОКОМ)
        // ===============================
        if (g_showTextBlocks) {
            // Позиция
            int lastProgressBarY = g_progressStartY + 4 * 40;
            int progressBarHeight = 20;
            int textOffset = 50;

            int textStartY = lastProgressBarY + progressBarHeight + textOffset;

            // 🔷 РАЗМЕР БЛОКА
            int width = 730;
            int height = 125;
            int textX = g_progressStartX - 200;

            RECT blockRect = { textX - 20, textStartY - 15, textX + width, textStartY + height };

            // =========================
            // 🔷 ФОН
            // =========================
            HBRUSH bgBrush = CreateSolidBrush(RGB(20, 20, 40));
            FillRect(hdc, &blockRect, bgBrush);
            DeleteObject(bgBrush);

            // =========================
            // 🔶 РАМКА
            // =========================
            HPEN hPen = CreatePen(PS_SOLID, 2, RGB(255, 150, 0));
            HPEN oldPen = (HPEN)SelectObject(hdc, hPen);

            HBRUSH hNullBrush = (HBRUSH)GetStockObject(NULL_BRUSH);
            HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, hNullBrush);

            RoundRect(hdc,
                blockRect.left,
                blockRect.top,
                blockRect.right,
                blockRect.bottom,
                20, 20);

            SelectObject(hdc, oldBrush);
            SelectObject(hdc, oldPen);
            DeleteObject(hPen);

            // =========================
            // 📝 ТЕКСТ
            // =========================
            int oldBkMode = SetBkMode(hdc, TRANSPARENT);

            HFONT hFont = CreateFontW(18, 0, 0, 0, FW_NORMAL,
                FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_OUTLINE_PRECIS,
                CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                VARIABLE_PITCH, L"Segoe UI");

            HFONT oldFont = (HFONT)SelectObject(hdc, hFont);

            // 🔥 внутренние отступы
            int innerX = blockRect.left + 20;
            int innerY = blockRect.top + 15;

            // 🔥 авто-интервал строк (лучше чем фикс 28)
            TEXTMETRIC tm;
            GetTextMetrics(hdc, &tm);
            int lineHeight = tm.tmHeight + 6;

            // Твой текст
            const wchar_t* lines[] = {
                L"★ Раздел 1: База - Доступен всегда",
                L"★★ Раздел 2: Продвинутый - Требуется 60% в разделе 1 или статус эксперта",
                L"★★★ Раздел 3: В разработке - Временно недоступен"
            };

            // Рисуем
            for (int i = 0; i < 3; i++)
            {
                RECT lineRect = {
                    innerX,
                    innerY + i * lineHeight,
                    innerX + (blockRect.right - blockRect.left - 40), // 👈 ширина блока минус padding
                    innerY + (i + 1) * lineHeight
                };

                if (i + 1 == g_currentComplexityID)
                    SetTextColor(hdc, RGB(255, 255, 255));
                else
                    SetTextColor(hdc, RGB(160, 160, 160));

                DrawTextW(
                    hdc,
                    lines[i],
                    -1,
                    &lineRect,
                    DT_LEFT | DT_WORDBREAK
                );
            }


            // Восстановление WM_DRAWITEM 
            SelectObject(hdc, oldFont);
            DeleteObject(hFont);
            SetBkMode(hdc, oldBkMode);
        }

        EndPaint(hWnd, &ps);
        break;
    }



    case WM_DESTROY:
    {
        hGameWindow = nullptr;
        if (g_hStaticBrush)
        {
            DeleteObject(g_hStaticBrush);
            g_hStaticBrush = nullptr;
        }
        break;
    }

    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }

    return 0;
}
// StatisticsWndProc.cpp
#include "StatisticsWndProc.h"
#include "DataBase.h"
#include <windows.h>
#include <gdiplus.h>
#include <commctrl.h>
#include <sstream>
#include <iomanip>
#include <vector>
#include "WindowsProjectClassic.h"
#include <algorithm>

#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "msimg32.lib")

// Добавьте в начало файла после #include
#ifndef ID_STATISTICS_BACK
#define ID_STATISTICS_BACK    1001
#endif
#ifndef ID_STATISTICS_LIST
#define ID_STATISTICS_LIST    1003
#endif 

using namespace Gdiplus;
// Добавьте после других глобальных переменных
static HDC g_hdcMem = nullptr;
static HBITMAP g_hbmMem = nullptr;

static int gradientOffset = 0;  // Для анимации градиента кнопок
// Константы для таблицы
const int TABLE_MARGIN = 40;
const int TABLE_ROW_HEIGHT = 35;
const int TABLE_HEADER_HEIGHT = 40;
const int SCROLLBAR_WIDTH = 20;

// Структура для хранения данных для отображения
struct UserDisplayData {
    int userID;
    std::wstring nickname;
    int totalScore;
    std::wstring tasksOne;
    std::wstring tasksTwo;
    int progressOne;
    int progressTwo;
    std::wstring status;
    bool isExpert;
    bool access45;
};

// Глобальные переменные для окна статистики
static HWND hStatsList = nullptr;
static HWND hStatsBack = nullptr;
static HFONT hTableFont = nullptr;
static HFONT hHeaderFont = nullptr;
static std::vector<UserDisplayData> g_usersData;
static int g_scrollOffset = 0;
static int g_totalHeight = 0;
static bool g_isDraggingScroll = false;
static POINT g_scrollDragStart;

// Добавьте глобальные переменные в начало файла (после других static переменных)
static int g_scrollX = 0;  // Горизонтальная прокрутка
static int g_totalWidth = 0;  // Общая ширина таблицы
static bool g_isDraggingScrollH = false;
static POINT g_scrollDragStartH;
// Функция для извлечения краткой информации о задачах
std::wstring GetShortTaskInfo(const std::wstring& tasksInfo, int maxTasksToShow = 5) {
    if (tasksInfo.empty()) return L"-";

    // Извлекаем количество выполненных задач
    size_t slashPos = tasksInfo.find(L'/');
    if (slashPos == std::wstring::npos) return L"-";

    // Ищем "Выполнено: X"
    size_t startPos = tasksInfo.find(L"Выполнено: ");
    if (startPos == std::wstring::npos) return L"-";

    startPos += 11; // длина "Выполнено: "
    size_t endPos = tasksInfo.find(L" |", startPos);
    if (endPos == std::wstring::npos) return L"-";

    std::wstring countStr = tasksInfo.substr(startPos, endPos - startPos); // "5/20"

    // Обрезаем список задач до нужного количества WM_SIZE
    std::vector<int> taskIds;
    size_t pos = 0;
    std::wstring token;

    // Формируем краткий список
    std::wstring shortList;
    int showCount = min((int)taskIds.size(), maxTasksToShow);
    for (int i = 0; i < showCount; i++) {
        if (i > 0) shortList += L",";
        shortList += std::to_wstring(taskIds[i]);
    }
    if (taskIds.size() > maxTasksToShow) {
        shortList += L"...";
    }

    return countStr + L" [" + shortList + L"]";
}

// Вспомогательные функции
// Вспомогательные функции
std::wstring FormatTasksList(const std::wstring& tasksList, int totalTasks) {
    if (tasksList.empty()) {
        return L"Выполнено: 0/" + std::to_wstring(totalTasks);
    }

    std::vector<int> tasks;
    size_t pos = 0;
    std::wstring str = tasksList;
    std::wstring token;

    while ((pos = str.find(L',')) != std::wstring::npos) {
        token = str.substr(0, pos);
        if (!token.empty()) {
            tasks.push_back(_wtoi(token.c_str()));
        }
        str.erase(0, pos + 1);
    }
    if (!str.empty()) {
        tasks.push_back(_wtoi(str.c_str()));
    }

    // Возвращаем только количество выполненных задач, без списка ID
    return L"Выполнено: " + std::to_wstring(tasks.size()) + L"/" + std::to_wstring(totalTasks);
}

std::wstring GetStatusText(int totalScore) {
    if (totalScore >= 100) return L"Завершён ✅";
    if (totalScore >= 60) return L"Квалификация 🟡";
    return L"Недобор 🔴";
}

COLORREF GetStatusColor(int totalScore) {
    if (totalScore >= 100) return RGB(0, 200, 0);
    if (totalScore >= 60) return RGB(255, 200, 0);
    return RGB(255, 80, 80);
}

// Улучшенная функция LoadUsersData с отладочным выводом WM_LBUTTONDOWN 
void LoadUsersData() {
    g_usersData.clear();

    std::vector<User> users = GetAllUsers();

    wchar_t debugMsg[256];
    wsprintf(debugMsg, L"LoadUsersData: найдено %d пользователей\n", users.size());
    OutputDebugString(debugMsg);

    int maxTasks1 = GetMaxTaskID(1);
    int maxTasks2 = GetMaxTaskID(2);
    int maxTasks3 = GetMaxTaskID(3);
    int maxTasks4 = GetMaxTaskID(4);
    int maxTasks5 = 20;

    for (const auto& user : users) {
        UserDisplayData data;
        data.userID = user.userID;
        data.nickname = user.nickname;
        data.totalScore = user.totalScore;
        data.access45 = (user.access45 == 1);
        data.isExpert = user.isExpert;

        // Отладочный вывод для проверки access45
        wsprintf(debugMsg, L"Пользователь %s: access45=%d\n",
            data.nickname.c_str(), data.access45);
        OutputDebugString(debugMsg);

        // Форматируем для отображения - теперь только "Выполнено: X/Y"
        data.tasksOne = FormatTasksList(user.completedTasksOne, maxTasks1);
        data.tasksTwo = FormatTasksList(user.completedTasksTwo, maxTasks2);

        data.progressOne = GetUserProgressInComplexity(user.userID, 1);
        data.progressTwo = GetUserProgressInComplexity(user.userID, 2);

        data.status = GetStatusText(user.totalScore);

        g_usersData.push_back(data);
    }

    wsprintf(debugMsg, L"LoadUsersData: загружено %d записей в g_usersData\n", g_usersData.size());
    OutputDebugString(debugMsg);
}

void DrawCenteredText(HDC hdc, int x, int y, int width, const std::wstring& text) {
    RECT rect = { x, y, x + width, y + 35 }; // 35 - высота строки
    DrawTextW(hdc, text.c_str(), -1, &rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

void DrawProgressBar(HDC hdc, int x, int y, int width, int height, int percent) {
    // Фон
    HBRUSH bgBrush = CreateSolidBrush(RGB(60, 60, 60));
    RECT bgRect = { x, y, x + width, y + height };
    FillRect(hdc, &bgRect, bgBrush);
    DeleteObject(bgBrush);
    
    // Прогресс
    int fillWidth = (width * percent) / 100;
    if (fillWidth > 0) {
        COLORREF fillColor;
        if (percent >= 80) fillColor = RGB(0, 200, 0);
        else if (percent >= 50) fillColor = RGB(255, 200, 0);
        else fillColor = RGB(255, 80, 80);

        HBRUSH fillBrush = CreateSolidBrush(fillColor);
        RECT fillRect = { x, y, x + fillWidth, y + height };
        FillRect(hdc, &fillRect, fillBrush);
        DeleteObject(fillBrush);
    }

    // Рамка
    HPEN pen = CreatePen(PS_SOLID, 1, RGB(255, 150, 0));
    HPEN oldPen = (HPEN)SelectObject(hdc, pen);
    HBRUSH nullBrush = (HBRUSH)GetStockObject(NULL_BRUSH);
    HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, nullBrush);
    Rectangle(hdc, x, y, x + width, y + height);
    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(pen);

    // Текст процентов
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(255, 255, 255));
    wchar_t percentText[16];
    swprintf_s(percentText, L"%d%%", percent);
    DrawText(hdc, percentText, -1, &bgRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

void DrawTable(HDC hdc, RECT clientRect) {
    // Проверяем, загружены ли данные
    if (g_usersData.empty()) {
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, RGB(255, 0, 0));
        RECT msgRect = clientRect;
        DrawTextW(hdc, L"Нет данных для отображения", -1, &msgRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        return;
    }
    
    // Определяем ширину колонок (только ID и Имя)
    const int colWidths[] = {
        80,   // ID
        200,  // Имя
    };

    // Массив заголовков (только ID и Имя)
    const wchar_t* headers[] = {
        L"ID", L"Имя"
    };

    const int numCols = 2;  // Только 2 колонки

    // Вычисляем общую ширину таблицы
    int totalWidth = colWidths[0] + colWidths[1];

    // Вычисляем позицию X для центрирования таблицы
    int startX = (clientRect.left + clientRect.right - totalWidth) / 2;
    int startY = clientRect.top + 120;  // Отступ сверху

    // ========== ФОН ТАБЛИЦЫ ==========
    HBRUSH tableBgBrush = CreateSolidBrush(RGB(240, 240, 240));
    int tableHeight = TABLE_HEADER_HEIGHT + (int)g_usersData.size() * TABLE_ROW_HEIGHT;
    RECT tableBgRect = { startX - 5, startY - 5,
                         startX + totalWidth + 5,
                         startY + tableHeight + 5 };
    FillRect(hdc, &tableBgRect, tableBgBrush);
    DeleteObject(tableBgBrush);

    // ========== ЗАГОЛОВКИ ==========
    HBRUSH headerBrush = CreateSolidBrush(RGB(70, 130, 200));
    HPEN borderPen = CreatePen(PS_SOLID, 2, RGB(255, 150, 0));
    HPEN oldPen = (HPEN)SelectObject(hdc, borderPen);

    // Проверяем и создаем шрифт если его нет
    if (!hHeaderFont) {
        hHeaderFont = CreateFontW(13, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, VARIABLE_PITCH, L"Segoe UI");
    }

    HFONT oldFont = (HFONT)SelectObject(hdc, hHeaderFont);

    int x = startX;
    for (int i = 0; i < numCols; i++) {
        RECT headerRect = { x, startY, x + colWidths[i], startY + TABLE_HEADER_HEIGHT };
        FillRect(hdc, &headerRect, headerBrush);

        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, RGB(255, 255, 255));

        RECT textRect = headerRect;
        InflateRect(&textRect, -5, -5);

        DrawTextW(hdc, headers[i], -1, &textRect,
            DT_CENTER | DT_VCENTER | DT_WORDBREAK);

        Rectangle(hdc, headerRect.left, headerRect.top, headerRect.right, headerRect.bottom);

        x += colWidths[i];
    }

    SelectObject(hdc, oldFont);
    DeleteObject(headerBrush);

    // ========== СТРОКИ ДАННЫХ ==========
    int y = startY + TABLE_HEADER_HEIGHT;

    if (!hTableFont) {
        hTableFont = CreateFontW(12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, VARIABLE_PITCH, L"Segoe UI");
    }
    SelectObject(hdc, hTableFont);

    for (size_t row = 0; row < g_usersData.size(); row++) {
        const auto& user = g_usersData[row];

        // Чередование фона строк
        HBRUSH rowBrush;
        if (row % 2 == 0) {
            rowBrush = CreateSolidBrush(RGB(255, 255, 255));  // Белый
        }
        else {
            rowBrush = CreateSolidBrush(RGB(245, 245, 245));  // Светло-серый
        }

        x = startX;

        // Колонка ID
        RECT idRect = { x, y, x + colWidths[0], y + TABLE_ROW_HEIGHT };
        FillRect(hdc, &idRect, rowBrush);
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, RGB(0, 0, 0));  // ЧЁРНЫЙ текст (лучше видно на белом фоне)
        RECT idTextRect = idRect;
        InflateRect(&idTextRect, -5, -5);
        wchar_t idStr[16];
        swprintf_s(idStr, L"%d", user.userID);
        DrawTextW(hdc, idStr, -1, &idTextRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        Rectangle(hdc, idRect.left, idRect.top, idRect.right, idRect.bottom);
        x += colWidths[0];

        // Колонка Имя
        RECT nameRect = { x, y, x + colWidths[1], y + TABLE_ROW_HEIGHT };
        FillRect(hdc, &nameRect, rowBrush);
        RECT nameTextRect = nameRect;
        InflateRect(&nameTextRect, -5, -5);
        DrawTextW(hdc, user.nickname.c_str(), -1, &nameTextRect, DT_LEFT | DT_VCENTER | DT_WORDBREAK);
        Rectangle(hdc, nameRect.left, nameRect.top, nameRect.right, nameRect.bottom);

        y += TABLE_ROW_HEIGHT;
        DeleteObject(rowBrush);
    }

    SelectObject(hdc, oldPen);
    DeleteObject(borderPen);
}

// Создание окна статистики
// Создание окна статистики
// Создание окна статистики
HWND CreateStatisticWindow(HWND hParent) {
    int screenWidth = GetSystemMetrics(SM_CXSCREEN);
    int screenHeight = GetSystemMetrics(SM_CYSCREEN);

    // Статическая переменная для отслеживания регистрации класса
    static bool classRegistered = false;

    // Регистрируем класс только один раз
    if (!classRegistered) {
        WNDCLASSEX wc = {};
        wc.cbSize = sizeof(WNDCLASSEX);
        wc.lpfnWndProc = StatisticWndProc;
        wc.hInstance = hInstance;
        wc.lpszClassName = L"StatisticWindowClass";
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.hbrBackground = nullptr;
        wc.style = CS_HREDRAW | CS_VREDRAW;

        if (!RegisterClassEx(&wc)) {
            // Если регистрация не удалась, проверяем, может класс уже зарегистрирован
            if (GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
                MessageBox(nullptr, L"Не удалось зарегистрировать класс окна статистики", L"Ошибка", MB_ICONERROR);
                return nullptr;
            }
        }
        classRegistered = true;
    }

    HWND hWnd = CreateWindowEx(
        WS_EX_TOPMOST,  // Добавляем поверх всех окон
        L"StatisticWindowClass",
        L"📊 СТАТИСТИКА ПОЛЬЗОВАТЕЛЕЙ 📊 (Esc - выход)",
        WS_POPUP | WS_CLIPCHILDREN | WS_VISIBLE,
        0, 0, screenWidth, screenHeight,
        hParent, nullptr, hInstance, nullptr
    );

    if (!hWnd) {
        MessageBox(nullptr, L"Не удалось создать окно статистики", L"Ошибка", MB_ICONERROR);
        return nullptr;
    }

    // Загружаем данные
    LoadUsersData();

    // Создаем шрифты
    hTableFont = CreateFontW(12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, VARIABLE_PITCH, L"Segoe UI");
    hHeaderFont = CreateFontW(13, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, VARIABLE_PITCH, L"Segoe UI");

    ShowWindow(hWnd, SW_SHOW);
    UpdateWindow(hWnd);

    return hWnd;
}

// Обработчик окна статистики
// Обработчик окна статистики
LRESULT CALLBACK StatisticWndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
    static HWND hBackButton = nullptr;
    static Gdiplus::Image* backgroundImage = nullptr;

    switch (message) {
    case WM_CREATE: {
        // Загружаем фон
        backgroundImage = new Gdiplus::Image(L"Main_Font.jpg");
        if (backgroundImage->GetLastStatus() != Gdiplus::Ok) {
            delete backgroundImage;
            backgroundImage = nullptr;
        }

        SetTimer(hWnd, 999, 50, NULL);  // ID таймера 999, интервал 50 мс
        break;
    }

    case WM_SIZE: {
        InvalidateRect(hWnd, NULL, TRUE);
        break;
    }

                // Улучшенная обработка команды "Обновить"
    case WM_COMMAND: {
        switch (LOWORD(wParam)) {
        case ID_STATISTICS_BACK:
            DestroyWindow(hWnd);
            hStatisticWindow = nullptr;
            break;
        }

        break;
    }

    case WM_KEYDOWN: {
        if (wParam == VK_ESCAPE) {
            DestroyWindow(hWnd);
            hStatisticWindow = nullptr;
            return 0;
        }
        break;
    }

                   // Добавляем обработчик таймера для возврата заголовка WM_KEYDOWN
    case WM_TIMER: {
        if (wParam == 999) {
            gradientOffset++;
            InvalidateRect(hWnd, NULL, FALSE);
        }
        else if (wParam == 1000) {
            // Возвращаем нормальный заголовок
            SetWindowTextW(hWnd, L"📊 СТАТИСТИКА ПОЛЬЗОВАТЕЛЕЙ 📊 (Esc - выход)");
            KillTimer(hWnd, 1000);
        }
        break;
    }

    case WM_LBUTTONDOWN: {
        POINT pt;
        pt.x = LOWORD(lParam);
        pt.y = HIWORD(lParam);

        RECT rect;
        GetClientRect(hWnd, &rect);

        // Те же размеры, что и в WM_PAINT
        int colID = 45;
        int colName = 110;
        int colScore = 60;
        int colStatus = 75;
        int colAccess45 = 100;
        int colProgress1 = 90;
        int colProgress2 = 90;
        int colTasks1 = 115;
        int colTasks2 = 115;
        int colEdit = 30;

        int totalWidth = colID + colName + colScore + colStatus + colAccess45 +
            colProgress1 + colProgress2 +
            colTasks1 + colTasks2 + colEdit;

        int startX = (rect.right - rect.left - totalWidth) / 2;
        if (startX < 5) startX = 5;

        int headerY = 55;
        int dataStartY = 90;
        int rowHeight = 35;

        if (pt.y >= dataStartY) {
            int rowIndex = (pt.y - dataStartY) / rowHeight;
            if (rowIndex >= 0 && rowIndex < (int)g_usersData.size()) {

                // X-координата колонки "Доступ 4/5" (после статуса)
                int accessX = startX + colID + colName + colScore + colStatus;

                if (pt.x >= accessX && pt.x <= accessX + colAccess45) {
                    // Переключаем доступ
                    bool newAccess = !g_usersData[rowIndex].access45;

                    // Сохраняем в БД
                    if (UpdateUserAccess45(g_usersData[rowIndex].userID, newAccess ? 1 : 0)) {
                        // Обновляем данные в памяти
                        g_usersData[rowIndex].access45 = newAccess;

                        // Обновляем только измененную область (без мерцания)
                        RECT updateRect;
                        updateRect.left = accessX;
                        updateRect.top = dataStartY + rowIndex * rowHeight;
                        updateRect.right = accessX + colAccess45;
                        updateRect.bottom = updateRect.top + rowHeight;
                        InvalidateRect(hWnd, &updateRect, FALSE);  // FALSE - не стирать фон

                        // Или обновить всё окно (если нужно)
                        // InvalidateRect(hWnd, NULL, FALSE);
                    }
                    return 0;
                }
            }
        }
        break;
    }


    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);

        RECT rect;
        GetClientRect(hWnd, &rect);

        // Создаем буфер для двойной буферизации
        HDC hdcMem = CreateCompatibleDC(hdc);
        HBITMAP hbmMem = CreateCompatibleBitmap(hdc, rect.right - rect.left, rect.bottom - rect.top);
        HBITMAP hbmOld = (HBITMAP)SelectObject(hdcMem, hbmMem);

        // Очищаем фон в буфере
        HBRUSH bgBrush = CreateSolidBrush(RGB(30, 30, 40));
        FillRect(hdcMem, &rect, bgBrush);
        DeleteObject(bgBrush);

        // Создаем шрифты
        HFONT hHeaderFontLocal = CreateFontW(20, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, VARIABLE_PITCH, L"Segoe UI");
        HFONT hDataFont = CreateFontW(13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, VARIABLE_PITCH, L"Segoe UI");

        SetBkMode(hdcMem, TRANSPARENT);

        // ========== ЗАГОЛОВОК ==========
        HFONT oldTitleFont = (HFONT)SelectObject(hdcMem, hHeaderFontLocal);
        SetTextColor(hdcMem, RGB(255, 200, 100));
        RECT titleRect = { rect.left, rect.top + 15, rect.right, rect.top + 50 };
        DrawTextW(hdcMem, L"📊 СТАТИСТИКА ПОЛЬЗОВАТЕЛЕЙ 📊 (Esc - выход)", -1, &titleRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        // ========== ОПРЕДЕЛЯЕМ КОЛОНКИ ==========
        int colID = 45;
        int colName = 110;
        int colScore = 60;
        int colStatus = 75;
        int colAccess45 = 100;
        int colProgress1 = 90;
        int colProgress2 = 90;
        int colTasks1 = 115;
        int colTasks2 = 115;
        int colEdit = 30;

        int totalWidth = colID + colName + colScore + colStatus + colAccess45 +
            colProgress1 + colProgress2 +
            colTasks1 + colTasks2 + colEdit;

        int startX = (rect.right - rect.left - totalWidth) / 2;
        if (startX < 5) startX = 5;

        int headerY = 55;
        int dataStartY = 90;

        // ========== ШАПКА ТАБЛИЦЫ ==========
        SelectObject(hdcMem, hHeaderFontLocal);
        SetTextColor(hdcMem, RGB(255, 200, 0));

        int x = startX;

        // ID
        DrawCenteredText(hdcMem, x, headerY, colID, L"ID");
        x += colID;

        // Никнейм
        DrawCenteredText(hdcMem, x, headerY, colName, L"Никнейм");
        x += colName;

        // Рейтинг
        DrawCenteredText(hdcMem, x, headerY, colScore, L"Рейтинг");
        x += colScore;

        // Статус
        DrawCenteredText(hdcMem, x, headerY, colStatus, L"Статус");
        x += colStatus;

        // Доступ 4/5
        DrawCenteredText(hdcMem, x, headerY, colAccess45, L"Доступ 2");
        x += colAccess45;

        // Прогресс 1
        DrawCenteredText(hdcMem, x, headerY, colProgress1, L"Прогресс 1");
        x += colProgress1;

        // Прогресс 2
        DrawCenteredText(hdcMem, x, headerY, colProgress2, L"Прогресс 2");
        x += colProgress2;

        // Выполнение 1
        DrawCenteredText(hdcMem, x, headerY, colTasks1, L"Выполнение 1");
        x += colTasks1;

        // Выполнение 2
        DrawCenteredText(hdcMem, x, headerY, colTasks2, L"Выполнение 2");
        x += colTasks2;

        // ✎
        DrawCenteredText(hdcMem, x, headerY, colEdit, L"✎");
        x += colEdit;

        // ========== ДАННЫЕ ==========
        SelectObject(hdcMem, hDataFont);
        int yPos = dataStartY;
        int rowHeight = 35;

        for (size_t i = 0; i < g_usersData.size(); i++) {
            const auto& user = g_usersData[i];

            // Логика цвета
            if (user.isExpert) {
                SetTextColor(hdcMem, RGB(255, 255, 255));
            }
            else {
                SetTextColor(hdcMem, RGB(210, 210, 210));
            }

            x = startX;

            // 1. ID
            wchar_t idStr[16];
            swprintf_s(idStr, L"%d", user.userID);
            DrawCenteredText(hdcMem, x, yPos, colID, idStr);
            x += colID;

            // 2. Имя
            std::wstring displayName = user.nickname;
            if (user.isExpert) {
                displayName += L" *(админ)";
                COLORREF oldColor = GetTextColor(hdcMem);
                SetTextColor(hdcMem, RGB(255, 215, 0));
                DrawCenteredText(hdcMem, x, yPos, colName, displayName);
                SetTextColor(hdcMem, oldColor);
            }
            else {
                DrawCenteredText(hdcMem, x, yPos, colName, displayName);
            }
            x += colName;

            // 3. Очки
            wchar_t scoreStr[16];
            swprintf_s(scoreStr, L"%d", user.totalScore);
            DrawCenteredText(hdcMem, x, yPos, colScore, scoreStr);
            x += colScore;

            // 4. Статус
            COLORREF statusColor;
            if (user.totalScore >= 100) statusColor = RGB(0, 255, 0);
            else if (user.totalScore >= 60) statusColor = RGB(255, 200, 0);
            else statusColor = RGB(255, 80, 80);
            SetTextColor(hdcMem, statusColor);
            DrawCenteredText(hdcMem, x, yPos, colStatus, user.status);

            if (user.isExpert) {
                SetTextColor(hdcMem, RGB(255, 255, 255));
            }
            else {
                SetTextColor(hdcMem, RGB(210, 210, 210));
            }
            x += colStatus;

            // 5. Доступ 4/5
            std::wstring accessText = user.access45 ? L"Есть" : L"Нет";
            COLORREF oldTextColor = GetTextColor(hdcMem);
            if (user.access45) {
                SetTextColor(hdcMem, RGB(0, 255, 0));
            }
            else {
                SetTextColor(hdcMem, RGB(255, 0, 0));
            }
            DrawCenteredText(hdcMem, x, yPos, colAccess45, accessText);
            SetTextColor(hdcMem, oldTextColor);
            x += colAccess45;

            // 6-9. Прогресс-бары
            int progressY = yPos + 4;
            int progressHeight = 27;
            DrawProgressBar(hdcMem, x, progressY, colProgress1 - 8, progressHeight, user.progressOne);
            x += colProgress1;
            DrawProgressBar(hdcMem, x, progressY, colProgress2 - 8, progressHeight, user.progressTwo);
            x += colProgress2;

            // 10-13. Задачи с цветом
            auto GetColorByPercent = [](int percent) -> COLORREF {
                if (percent >= 100) return RGB(0, 255, 0);
                if (percent >= 60) return RGB(255, 200, 0);
                return RGB(255, 80, 80);
                };

            COLORREF oldTaskColor = GetTextColor(hdcMem);

            SetTextColor(hdcMem, GetColorByPercent(user.progressOne));
            DrawCenteredText(hdcMem, x, yPos, colTasks1, user.tasksOne);
            x += colTasks1;

            SetTextColor(hdcMem, GetColorByPercent(user.progressTwo));
            DrawCenteredText(hdcMem, x, yPos, colTasks2, user.tasksTwo);
            x += colTasks2;

            SetTextColor(hdcMem, oldTaskColor);

            // 14. Кнопка редактирования
            SetTextColor(hdcMem, RGB(0, 150, 255));
            DrawCenteredText(hdcMem, x, yPos, colEdit, L"✎");

            yPos += rowHeight;
        }

        // ИТОГО
        SetTextColor(hdcMem, RGB(0, 255, 0));

        // Подсчитываем количество администраторов
        int adminCount = 0;
        for (const auto& user : g_usersData) {
            if (user.isExpert) {
                adminCount++;
            }
        }

        wchar_t totalMsg[512];
        wsprintf(totalMsg, L"Всего пользователей: %d | Администраторов: %d", g_usersData.size(), adminCount);
        RECT totalRect = { rect.left, rect.bottom - 30, rect.right, rect.bottom - 8 };
        DrawTextW(hdcMem, totalMsg, -1, &totalRect, DT_CENTER | DT_TOP);

        // Копируем буфер на экран
        BitBlt(hdc, 0, 0, rect.right - rect.left, rect.bottom - rect.top, hdcMem, 0, 0, SRCCOPY);

        // Очистка
        SelectObject(hdcMem, oldTitleFont);
        SelectObject(hdcMem, hbmOld);
        DeleteObject(hbmMem);
        DeleteDC(hdcMem);

        DeleteObject(hHeaderFontLocal);
        DeleteObject(hDataFont);

        EndPaint(hWnd, &ps);
        break;
    }

                   
    case WM_DESTROY:
        if (hTableFont) DeleteObject(hTableFont);
        if (hHeaderFont) DeleteObject(hHeaderFont);
        if (backgroundImage) delete backgroundImage;
        hStatisticWindow = nullptr;
        break;

    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }

    return 0;
}

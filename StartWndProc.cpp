#pragma execution_character_set("utf-8")
// 2) Окно интерактивного тренажера
#include <dwmapi.h>
#pragma comment(lib, "dwmapi.lib")

#include <string>
#include <windows.h>
#include <gdiplus.h>
#include "StartWndProc.h"
#include "GameWindow.h"
#include <tchar.h>
#include <sstream>
#include <iomanip>
#include <cmath>
#include <set>
#include <functional>
#include "DataBase.h"
#include <vector>
#include <debugapi.h>
#include <algorithm>  // для std::all_of
#include <cctype>     // для iswdigit
#include <iostream>
#include "WindowsProjectClassic.h"
#include "AIAssistant.h"
#pragma comment(lib, "gdiplus.lib")
#include <commctrl.h>  // Для ListView
#pragma comment(lib, "comctl32.lib")  // Для ListView ID_COMPILE  WM_LBUTTONDOWN

static int g_gradientOffsetStart = 0;
#include <richedit.h>

// В начале файла, после includes
#ifdef _DEBUG
#define DBG_NEW new(_NORMAL_BLOCK, __FILE__, __LINE__)
#define new DBG_NEW
#endif

#include <crtdbg.h>  // Добавьте в includes  

#define IDC_TABLE_START 3000
#define WM_UPDATE_PROGRESS (WM_USER + 100)
#define WM_AI_RESULT (WM_USER + 200)
#define WM_UPDATE_USER     (WM_USER + 101)

// --- Исправление: определяем GET_X_LPARAM и GET_Y_LPARAM вручную --- WM_RBUTTONDOWN Сотрудники
#ifndef GET_X_LPARAM
#define GET_X_LPARAM(lParam) ((int)(short)LOWORD(lParam))
#endif
#ifndef GET_Y_LPARAM
#define GET_Y_LPARAM(lParam) ((int)(short)HIWORD(lParam))
#endif

#define WM_UPDATE_PROGRESS (WM_USER + 100)
#define WM_UPDATE_USER     (WM_USER + 101)

#define IDC_CONSTRUCTOR_START 2000
#define IDC_FIELD_START 2100  // Было 2010
#define ID_EDIT_CENTER 311
#define ID_BACK 100
#define IDM_NICKNAME   7
#define ID_PREV_TASK   301
#define ID_NEXT_TASK   302

#define ID_COMPILE     304
#define ID_BACK_LEVELS 305
#define ID_BACK_HOME   306
#define ID_INFORMATION 307
#define ID_HELP_TASK   308
#define ID_CONSTRUCTOR 309
#define ID_CLEAR_FORM  310
#define ID_HELP_USE     401
#define ID_HELP_CANCEL  402

// ========== СТРУКТУРЫ ДЛЯ ЛОГИРОВАНИЯ И ВАЛИДАЦИИ ========== ID_AI_ASSISTANT WM_CLOSE
enum class LogLevel { LOG_INFO, LOG_WARNING, LOG_ERROR };

// Добавьте после структур LogMessage, ValidationResult 6000
struct AIResultData {
    AIAnalysisResult result;
    HWND hTargetWnd;
    std::wstring originalQuery;  // Добавьте это поле для сохранения исходного запроса
};

struct LogMessage {
    LogLevel level;
    std::wstring text;
    int nodeId;          // ID блока (-1 если общее)
    int pinIndex;        // индекс пина (-1 если не относится) 5001
    std::wstring timestamp;
};

// ========== СТРУКТУРА ДЛЯ ДИАЛОГОВОГО ОКНА РЕЗУЛЬТАТОВ ==========
struct ResultDialogData {
    std::wstring query1C;           // Запрос на 1С
    std::wstring querySQL;          // Запрос на SQL
    std::wstring explanation;       // Объяснение от ИИ
    std::wstring errors;            // Ошибки/рекомендации от ИИ
    std::vector<std::vector<std::wstring>> tableData;  // Данные для таблицы
    std::vector<std::wstring> columnNames;             // Имена колонок таблицы
    std::wstring hashKey;  // ← НОВОЕ ПОЛЕ
};

#define ID_MODIFIER_FIRST    7100
#define ID_MODIFIER_LAST     7101
#define ID_MODIFIER_DISTINCT 7102
#define ID_NUMBER_BLOCK      7103

// ========== ДЛЯ ДИАЛОГОВОГО ОКНА РЕЗУЛЬТАТОВ ==========
#define ID_RESULT_DIALOG_CLOSE     5050
#define ID_RESULT_1C_QUERY         5002
#define ID_RESULT_SQL_QUERY        5003
#define ID_RESULT_EXPLANATION      5004
#define ID_RESULT_ERRORS           5005
#define ID_RESULT_TABLE            5006

struct ValidationResult {
    bool is1CValid = false;
    bool isSQLValid = false;
    std::wstring generatedSQL;
    std::vector<LogMessage> logs;
    int similarityPercent = 0;
    std::vector<std::wstring> userFields;
    std::vector<std::wstring> expectedFields;
};


static bool g_startWindowClassRegistered = false;
static std::wstring g_currentTableName;
#define ID_AI_ASSISTANT 400
// Новые константы для вертикального разделения
#define VERTICAL_SPLIT_POS 600  // Позиция вертикальной черты hCenterButtonCompile

const int LEFT_PANEL_WIDTH = 600;
const int RIGHT_PANEL_WIDTH = 300;
const int BOTTOM_HEIGHT = 200;
static bool g_visualClassRegistered = false;
static bool g_constructorClassRegistered = false;


std::wstring g_initialHint;

using namespace Gdiplus;
int g_gradientOffset = 0;  // Смещение для анимации градиента
// В начале файла, после includes

const int NODE_WIDTH = 150;   // достаточно для "Кастом Блок" и других
const int NODE_HEIGHT = 40;   // увеличенная высота
const int PIN_RADIUS = 6;     // чуть больше для удобства

// Структура для пина (точки подключения)
struct NodePin {
    enum PinType { Input, Output };
    PinType type = Input;           // ← добавьте
    std::wstring name;
    RECT rect = { 0, 0, 0, 0 };       // ← добавьте
    int parentNodeId = 0;           // ← добавьте
    int pinIndex = 0;               // ← добавьте
};
static HBRUSH hDarkBgBrush = nullptr;
// Структура для нода (блока)
struct VisualNode {
    int id = 0;                     // ← добавьте
    std::wstring command;
    std::wstring text;
    std::wstring customText;
    RECT rect = { 0, 0, 0, 0 };       // ← добавьте
    int width = NODE_WIDTH;         // ← добавьте
    int height = NODE_HEIGHT;       // ← добавьте
    bool isSelected = false;        // ← добавьте
    bool isDragging = false;        // ← добавьте
    POINT dragOffset = { 0, 0 };      // ← добавьте
    std::vector<NodePin> pins;
    bool isEditing = false;         // ← добавьте
    HWND hEdit = nullptr;           // ← добавьте
    RECT editButtonRect = { 0, 0, 0, 0 };  // ← добавьте
    bool hasEditButton = false;     // ← добавьте
};
// Глобальная переменная для отслеживания ошибки семантики WHERE
bool g_whereSemanticError = false;
// ========== ПРОТОТИПЫ ФУНКЦИЙ ==========
void AddLogMessage(LogLevel level, const std::wstring& text, int nodeId = -1, int pinIndex = -1);
void ClearLogs();
bool IsField(const std::wstring& command);
LRESULT CALLBACK LogPanelProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK ResultPanelProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
DWORD WINAPI AIAssistantThread(LPVOID lpParam);  // ← ДОБАВЬТЕ ЭТУ СТРОКУ
// Прототипы для диалогового окна результатов
LRESULT CALLBACK ResultDialogProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);
void ShowResultDialog(HWND hParent, const ResultDialogData& data);
void SyncAnswerControlsVisibility();  // ← ДОБАВЬТЕ ЭТУ СТРОКУ

// Структура для соединения между пинами
struct NodeConnection {
    int id;  // ← ДОБАВЬТЕ ЭТО ПОЛЕ
    int sourceNodeId;
    int sourcePinIndex;
    int targetNodeId;
    int targetPinIndex;
};
// В глобальной области, после существующих глобальных переменных
std::vector<VisualNode> g_visualNodes;
std::vector<NodeConnection> g_nodeConnections;
int g_nextNodeId = 1;
VisualNode* g_draggedNode = nullptr;
POINT g_dragStartPoint;
bool g_isDraggingCanvas = false;
POINT g_canvasOffset = { 0, 0 };
POINT g_lastMousePos = { 0, 0 };
HWND g_visualQueryArea = nullptr;

// Добавьте после структуры VisualNode, перед глобальными переменными
struct BlockColors {
    COLORREF background;
    COLORREF text;
    COLORREF border; 
    bool isCustom;

    BlockColors() : background(RGB(80, 80, 80)), text(RGB(255, 255, 255)), border(RGB(255, 165, 0)), isCustom(false) {}
    BlockColors(COLORREF bg, COLORREF txt, COLORREF brd) : background(bg), text(txt), border(brd), isCustom(true) {}
};

HWND hAnswerEdit = nullptr;
HWND hPassButton = nullptr;

// Функция для поиска контрола под курсором WM_LBUTTONDOWN
HWND FindControlUnderCursor(HWND hWnd, POINT pt) {
    HWND hChild = ChildWindowFromPoint(hWnd, pt);
    if (hChild && hChild != hWnd) {
        wchar_t className[256];
        GetClassNameW(hChild, className, 256);

        wchar_t debug[512];
        wsprintf(debug, L"🔍 Контрол под курсором: HWND=%p, CLASS='%s'\n",
            hChild, className);
        OutputDebugString(debug);

        // Получаем ID контрола
        int ctrlId = GetDlgCtrlID(hChild);
        wsprintf(debug, L"🔍 ID контрола: %d\n", ctrlId);
        OutputDebugString(debug);

        return hChild;
    }
    return nullptr;
}

// 6000

// Глобальная переменная (добавьте после других глобальных переменных)
BlockColors g_currentBlockColors;

int g_specialSelectId = -1;  // ID специального блока ВЫБРАТЬ*

HWND hInfoPanel = nullptr;
const int SQUARE_SIZE_LEFT = 1200;
const int SQUARE_SIZE_RIGHT = 600;
//HWND hToggleVisualMode = nullptr;  // Кнопка переключения режима


HWND hCenterEditMain = nullptr;
HWND g_StartWindow = nullptr;
HWND hCenterEdit = nullptr;
HWND hCenterEdit2 = nullptr;
HWND hCenterEdit3 = nullptr;
HWND hCenterButtonConstructor = nullptr;
HWND hCenterButtonConstructorClose = nullptr;
HWND hCenterButtonNext = nullptr;
HWND hCenterButtonPrev = nullptr;
HWND hCenterButtonHelp = nullptr;
HWND hCenterButtonInfo = nullptr;
HWND hCenterButtonCompile = nullptr;

HWND hCenterButtonHome = nullptr;
HWND hCenterButtonPrevWindow = nullptr;
HWND hHintPanel = nullptr;
HWND hConstructorWindow = nullptr;
HWND hCenterButtonLevel = nullptr;
HWND hCenterButtonStatus = nullptr;

// ========== ОТЛАДОЧНЫЙ МАКРОС ==========
#define DEBUG_TRACE(msg) OutputDebugString(L"[TRACE] " msg L"\n")
#define DEBUG_VALUE(name, value) { wchar_t buf[512]; wsprintf(buf, L"[DEBUG] %s = %d\n", name, value); OutputDebugString(buf); }
#define DEBUG_STRING(name, str) { wchar_t buf[1024]; wsprintf(buf, L"[DEBUG] %s = %s\n", name, str.c_str()); OutputDebugString(buf); }

// Добавьте в существующие #define
#define ID_VISUAL_QUERY_AREA 501
#define ID_NODE_CONTEXT_MENU 502
#define ID_COMPILE_VISUAL 503

// В глобальной области, после других глобальных переменных
HWND hVisualQueryArea = nullptr;
HWND hVisualWindow = nullptr;
//bool g_isVisualMode = false; // Флаг режима визуального конструктора
// ========== ГЛОБАЛЬНЫЕ ПЕРЕМЕННЫЕ ДЛЯ ЛОГИРОВАНИЯ ========== ID_AI_ASSISTANT
HWND g_hLogPanel = nullptr;              // хендл панели логов
std::vector<LogMessage> g_currentLogs;   // текущие логи (очищаются при изменении)
HBRUSH g_hLogInfoBrush = nullptr;        // кисть для INFO
HBRUSH g_hLogWarningBrush = nullptr;     // кисть для WARNING
HBRUSH g_hLogErrorBrush = nullptr;       // кисть для ERROR

#define ID_SORT_ASC  7200   // СОРТИРОВАТЬ ПО ВОЗР
#define ID_SORT_DESC 7201   // СОРТИРОВАТЬ ПО УБЫВ

// Структура для хранения модификаторов блока ВЫБРАТЬ*
struct SelectModifiers {
    bool hasFirst = false;      // есть ли ПЕРВЫЕ
    bool hasLast = false;       // есть ли ПОСЛЕДНИЕ  
    bool hasDistinct = false;   // есть ли РАЗЛИЧНЫЕ
    int numberValue = 0;        // число после ПЕРВЫЕ/ПОСЛЕДНИЕ
};

// Константы для панели результатов
#define ID_RESULT_PANEL 5002              // ID для панели результата
#define ID_LOG_PANEL    5003              // ID для панели логов hAIButton 

// В глобальной области, замените g_sqlCommands на:
std::vector<std::wstring> g_sqlCommands = {
    L"ВЫБРАТЬ", L"ИЗ", L"ГДЕ", L"СОРТИРОВАТЬ ПО", L"ОГРАНИЧИТЬ", L"ОБЪЕДИНИТЬ",
    L"ЛЕВОЕ СОЕДИНЕНИЕ", L"ВНУТРЕННЕЕ СОЕДИНЕНИЕ", L"ПОЛНОЕ СОЕДИНЕНИЕ",
    L"ГРУППИРОВАТЬ ПО", L"ИМЕЮЩИЕ", L"ПОДЗАПРОС",
    L"ОБЪЕДИНИТЬ ВСЕ", L"ПЕРЕСЕЧЕНИЕ", L"РАЗНОСТЬ",
    L"ВЫБРАТЬ РАЗЛИЧНЫЕ", L"ВЫБРАТЬ ПЕРВЫЕ", L"ВЫБРАТЬ ПОСЛЕДНИЕ",
    L"УПОРЯДОЧИТЬ ПО ВОЗРАСТ", L"УПОРЯДОЧИТЬ ПО УБЫВ",
    L"Кастом Блок",
    L"ПЕРВЫЕ", L"ПОСЛЕДНИЕ", L"РАЗЛИЧНЫЕ",
    L"СОРТИРОВАТЬ ПО ВОЗР",   // ← НОВОЕ
    L"СОРТИРОВАТЬ ПО УБЫВ"    // ← НОВОЕ
};

std::vector<std::wstring> g_1cCommands = {
    L"Выбрать", L"Из", L"Где", L"Упорядочить", L"Ограничить", L"Объединить"
};

std::wstring NormalizeFieldName(const std::wstring& field);

std::vector<std::wstring> g_fieldNames;
std::vector<std::wstring> g_commandHints = {
    L"ВЫБРАТЬ — указывает поля, которые нужно извлечь.\n\nПример:\nВЫБРАТЬ\n\tНоменклатура.Код,\n\tНоменклатура.Наименование",
    L"ИЗ — указывает источник данных (справочник или документ).\n\nПример:\nИЗ\n\tСправочник.Номенклатура",
    L"ГДЕ — фильтрует записи по условию.\n\nПример:\nГДЕ\n\tНоменклатура.Код = '001'",
    L"СОРТИРОВАТЬ ПО — упорядочивает результат.\n\nПример:\nСОРТИРОВАТЬ ПО\n\tНоменклатура.Наименование ВПЕРЁД",
    L"ОГРАНИЧИТЬ — ограничивает количество результатов.\n\nПример:\nОГРАНИЧИТЬ 10",
    L"ОБЪЕДИНИТЬ — объединяет результаты двух запросов.\n\nПример:\nОБЪЕДИНИТЬ\n\tВЫБРАТЬ ... ИЗ ... \n\tОБЪЕДИНИТЬ\n\tВЫБРАТЬ ... ИЗ ...",
    L"ЛЕВОЕ СОЕДИНЕНИЕ — объединяет таблицы, сохраняя все записи из левой таблицы.\n\nПример:\nЛЕВОЕ СОЕДИНЕНИЕ\n\tСправочник.Товары ПО Товары.Код = Продажи.ТоварКод",
    L"ВНУТРЕННЕЕ СОЕДИНЕНИЕ — объединяет только совпадающие записи из двух таблиц.\n\nПример:\nВНУТРЕННЕЕ СОЕДИНЕНИЕ\n\tСправочник.Товары ПО Товары.Код = Продажи.ТоварКод",
    L"ПОЛНОЕ СОЕДИНЕНИЕ — объединяет все записи из обеих таблиц.\n\nПример:\nПОЛНОЕ СОЕДИНЕНИЕ\n\tСправочник.Товары ПО Товары.Код = Продажи.ТоварКод",
    L"ГРУППИРОВАТЬ ПО — группирует записи по указанным полям.\n\nПример:\nГРУППИРОВАТЬ ПО\n\tПродажи.Отдел",
    // ↓↓↓ ДОБАВЬТЕ ЭТИ СТРОКИ ↓↓↓
    L"ИМЕЮЩИЕ — фильтрует группы после группировки.\n\nПример:\nИМЕЮЩИЕ\n\tСУММА(Продажи.Сумма) > 10000",
    L"ПОДЗАПРОС — вложенный запрос внутри основного.\n\nПример:\nВЫБРАТЬ * ИЗ Товары ГДЕ Цена > (ВЫБРАТЬ СРЗНАЧ(Цена) ИЗ Товары)",
    L"ОБЪЕДИНИТЬ ВСЕ — объединяет результаты с дубликатами.\n\nПример:\nВЫБРАТЬ ... ОБЪЕДИНИТЬ ВСЕ ВЫБРАТЬ ...",
    L"ПЕРЕСЕЧЕНИЕ — возвращает записи, присутствующие в обоих запросах.\n\nПример:\nВЫБРАТЬ ... ПЕРЕСЕЧЕНИЕ ВЫБРАТЬ ...",
    // ↑↑↑ ДОБАВЬТЕ ЭТИ СТРОКИ ↑↑↑
    L"РАЗНОСТЬ — возвращает записи из первого запроса, отсутствующие во втором.\n\nПример:\nВЫБРАТЬ ... РАЗНОСТЬ ВЫБРАТЬ ...",
    L"ВЫБРАТЬ РАЗЛИЧНЫЕ — исключает дубликаты из результата.\n\nПример:\nВЫБРАТЬ РАЗЛИЧНЫЕ Отдел ИЗ Продажи",
    L"ВЫБРАТЬ ПЕРВЫЕ — выбирает первые N записей.\n\nПример:\nВЫБРАТЬ ПЕРВЫЕ 10 * ИЗ Товары",
    L"ВЫБРАТЬ ПОСЛЕДНИЕ — выбирает последние N записей.\n\nПример:\nВЫБРАТЬ ПОСЛЕДНИЕ 10 * ИЗ Товары УПОРЯДОЧИТЬ ПО Код",
    L"УПОРЯДОЧИТЬ ПО ВОЗРАСТ — сортировка по возрастанию.\n\nПример:\nУПОРЯДОЧИТЬ ПО ВОЗРАСТ\n\tЦена",
    L"УПОРЯДОЧИТЬ ПО УБЫВ — сортировка по убыванию.\n\nПример:\nУПОРЯДОЧИТЬ ПО УБЫВ\n\tЦена",
    L"Кастомный блок — создаёт блок с произвольным именем"
};

std::vector<std::wstring> g_fieldHints = {
    L"ID — уникальный числовой идентификатор записи.\n\nТип: INTEGER",
    L"Name — наименование сотрудника.\n\nТип: STRING",
    L"Department — отдел, к которому относится сотрудник.\n\nТип: STRING",
    L"Salary — размер заработной платы.\n\nТип: DOUBLE"
};


// ========== ЦВЕТОВАЯ ПОДСВЕТКА СИНТАКСИСА ==========
struct SyntaxColors {
    COLORREF keyword;      // Ключевые слова - Оранжевый
    COLORREF field;        // Имена полей - Жёлтый
    COLORREF param;        // Параметры/значения - Серебристый
    COLORREF table;        // Таблицы/справочники - Фиолетовый
    COLORREF text;         // Обычный текст - Светло-серый
};

static SyntaxColors g_colors1C = {
    RGB(255, 165, 0),   // keyword - оранжевый
    RGB(255, 255, 0),   // field - жёлтый
    RGB(192, 192, 192), // param - серебристый
    RGB(160, 32, 240),  // table - фиолетовый
    RGB(220, 220, 220)  // text - светло-серый
};

static SyntaxColors g_colorsSQL = {
    RGB(255, 165, 0),   // keyword - оранжевый (как в 1С)
    RGB(255, 255, 0),   // field - жёлтый
    RGB(192, 192, 192), // param - серебристый
    RGB(160, 32, 240),  // table - фиолетовый
    RGB(220, 220, 220)  // text - светло-серый
};


// ========== СТРУКТУРА ДЛЯ ПАРСИНГА ЗАПРОСА ==========
struct ParsedQuery {
    std::set<std::wstring> selectFields;  // поля (как множество, порядок не важен)
    std::wstring fromTable;               // таблица
    std::wstring whereCondition;          // условие (нормализованное)
    std::wstring orderByField;            // поле сортировки
    int limitValue = 0;                   // число (0 если нет)
    bool hasWhere = false;                // есть ли WHERE
    bool hasOrderBy = false;              // есть ли сортировка
    bool hasLimit = false;                // есть ли LIMIT
    bool isValid = false;                 // удалось ли распарсить
    std::wstring errorMessage;            // сообщение об ошибке парсинга
};

// ========== НОРМАЛИЗАЦИЯ СТРОКИ (удаляем всё лишнее) ==========
std::wstring NormalizeString(const std::wstring& input) {
    if (input.empty()) return L"";

    std::wstring result = input;

    // 1. Удаляем все пробелы, табуляции, переносы строк
    result.erase(std::remove_if(result.begin(), result.end(), [](wchar_t c) {
        return c == L' ' || c == L'\t' || c == L'\n' || c == L'\r';
        }), result.end());

    // 2. Приводим к ВЕРХНЕМУ РЕГИСТРУ (с поддержкой русских букв)
    for (auto& c : result) {
        if (c >= L'а' && c <= L'я') c = c - L'а' + L'А';
        else if (c == L'ё') c = L'Ё';
        else if (c >= L'a' && c <= L'z') c = c - L'a' + L'A';
    }

    // 3. Заменяем двойные кавычки на одинарные
    for (auto& c : result) {
        if (c == L'"') c = L'\'';
    }

    // 4. Заменяем операторы
    size_t pos;
    while ((pos = result.find(L"==")) != std::wstring::npos) {
        result.replace(pos, 2, L"=");
    }
    while ((pos = result.find(L"!=")) != std::wstring::npos) {
        result.replace(pos, 2, L"<>");
    }

    // В NormalizeString(), после других замен, добавьте:
// Заменяем "УПОРЯДОЧИТЬ" на "СОРТИРОВАТЬ"
    while ((pos = result.find(L"УПОРЯДОЧИТЬ")) != std::wstring::npos) {
        result.replace(pos, 12, L"СОРТИРОВАТЬ");
    }

    // 5. Удаляем кавычки вокруг значений (одинарные)
    //    'IT' → IT
    result.erase(std::remove(result.begin(), result.end(), L'\''), result.end());

    return result;
}

// ========== ПОЛУЧИТЬ НОРМАЛИЗОВАННОЕ ИМЯ ТАБЛИЦЫ (без "Справочник.") ==========
std::wstring NormalizeTableName(const std::wstring& tableName) {
    std::wstring result = tableName;

    // Удаляем префикс "СПРАВОЧНИК."
    if (result.find(L"СПРАВОЧНИК.") == 0) {
        result = result.substr(10);
    }

    // Удаляем "КАК ..." если есть
    size_t kakPos = result.find(L"КАК");
    if (kakPos != std::wstring::npos) {
        result = result.substr(0, kakPos);
    }

    // Удаляем лишние пробелы
    while (!result.empty() && result.back() == L' ') result.pop_back();
    while (!result.empty() && result.front() == L' ') result.erase(0, 1);

    return result;
}

// ========== НОРМАЛИЗАЦИЯ ОТДЕЛЬНОГО ПОЛЯ ==========
std::wstring NormalizeFieldName(const std::wstring& field) {
    std::wstring result = field;

    // 1. Удаляем префикс "СПРАВОЧНИК.СОТРУДНИКИ." (и точку в конце)
    if (result.find(L"СПРАВОЧНИК.СОТРУДНИКИ.") == 0) {
        result = result.substr(21); // длина "СПРАВОЧНИК.СОТРУДНИКИ."
    }
    else if (result.find(L"СПРАВОЧНИК.") == 0) {
        result = result.substr(10);
    }
    // ↓↓↓ НОВОЕ: удаляем "СОТРУДНИКИ." (без СПРАВОЧНИК)
    else if (result.find(L"СОТРУДНИКИ.") == 0) {
        result = result.substr(10);  // длина "СОТРУДНИКИ." = 10
    }

    // 2. Удаляем "КАК ..." (включая пробел после КАК, если есть)
    size_t kakPos = result.find(L"КАК");
    if (kakPos != std::wstring::npos) {
        result = result.substr(0, kakPos);
    }

    // 3. 🔥 ВАЖНО: Удаляем точку в начале, если она осталась
    while (!result.empty() && result.front() == L'.') {
        result.erase(0, 1);
    }

    // 4. Удаляем лишние пробелы
    while (!result.empty() && result.back() == L' ') result.pop_back();
    while (!result.empty() && result.front() == L' ') result.erase(0, 1);

    // 5. Если после всех преобразований поле пустое — возвращаем исходное
    if (result.empty()) return field;

    return result;
}


// ========== НОРМАЛИЗАЦИЯ УСЛОВИЯ WHERE ==========
std::wstring NormalizeWhereCondition(const std::wstring& condition) {
    if (condition.empty()) return L"";

    std::wstring result = condition;

    // 1. Удаляем префикс "Справочник.Сотрудники." из имён полей
    //    Ищем "Справочник.Сотрудники." и заменяем на пустоту
    size_t pos = 0;
    std::wstring searchPattern = L"Справочник.Сотрудники.";
    while ((pos = result.find(searchPattern, pos)) != std::wstring::npos) {
        result.replace(pos, searchPattern.length(), L"");
        pos += 1; // Продолжаем поиск
    }

    // 2. Удаляем префикс "Справочник." (более короткий вариант)
    searchPattern = L"Справочник.";
    pos = 0;
    while ((pos = result.find(searchPattern, pos)) != std::wstring::npos) {
        // Проверяем, не часть ли это другого слова
        if (pos + searchPattern.length() < result.length()) {
            wchar_t nextChar = result[pos + searchPattern.length()];
            if (nextChar >= L'А' && nextChar <= L'Я') { // Если после точки буква
                result.replace(pos, searchPattern.length(), L"");
                continue;
            }
        }
        pos += searchPattern.length();
    }

    // 3. Приводим к верхнему регистру (для полей)
    for (auto& c : result) {
        if (c >= L'а' && c <= L'я') c = c - L'а' + L'А';
        else if (c == L'ё') c = L'Ё';
        else if (c >= L'a' && c <= L'z') c = c - L'a' + L'A';
    }

    // 4. Заменяем операторы сравнения
    //    Замена "==" на "="
    while ((pos = result.find(L"==")) != std::wstring::npos) {
        result.replace(pos, 2, L"=");
    }
    //    Замена "!=" на "<>"
    while ((pos = result.find(L"!=")) != std::wstring::npos) {
        result.replace(pos, 2, L"<>");
    }

    // 5. Заменяем двойные кавычки на одинарные (для значений)
    for (auto& c : result) {
        if (c == L'"') c = L'\'';
    }

    // 6. Удаляем лишние пробелы (один пробел между словами)
    std::wstring cleaned;
    bool lastWasSpace = false;
    for (wchar_t c : result) {
        if (c == L' ') {
            if (!lastWasSpace && !cleaned.empty()) {
                cleaned += L' ';
                lastWasSpace = true;
            }
        }
        else {
            cleaned += c;
            lastWasSpace = false;
        }
    }

    // Удаляем пробелы в начале и конце
    while (!cleaned.empty() && cleaned.front() == L' ') cleaned.erase(0, 1);
    while (!cleaned.empty() && cleaned.back() == L' ') cleaned.pop_back();

    return cleaned;
}



// ========== НОВЫЙ АЛГОРИТМ ДЛЯ ГЕНЕРАЦИИ УНИКАЛЬНОГО КЛЮЧА ==========

// Подсчёт количества вхождений цифры в ID
int CountDigitInID(int userID, int digit) {
    int count = 0;
    int id = abs(userID);  // защита от отрицательного ID
    if (id == 0 && digit == 0) return 1;  // ID=0 содержит цифру 0
    while (id > 0) {
        if (id % 10 == digit) count++;
        id /= 10;
    }
    return count;
}

// Проверка, есть ли цифра в ID
bool IsDigitInID(int userID, int digit) {
    int id = abs(userID);
    if (id == 0 && digit == 0) return true;
    while (id > 0) {
        if (id % 10 == digit) return true;
        id /= 10;
    }
    return false;
}

// Количество вхождений → буква (1→A, 2→B, ..., 9→I, 10+→J)
wchar_t CountToLetter(int count) {
    if (count <= 0) return L'?';
    if (count <= 9) return L'A' + (count - 1);
    return L'J';  // 10 и более → J
}

// Цифра → буква (0→O, 1→A, 2→B, ..., 9→I)
wchar_t DigitToLetter(int digit) {
    if (digit == 0) return L'O';
    if (digit >= 1 && digit <= 9) return L'A' + (digit - 1);
    return L'?';
}

// Буква → цифра по правилу суммы цифр позиции
int LetterToDigit(wchar_t letter) {
    if (letter < L'A' || letter > L'Z') return -1;

    int pos = (letter - L'A') + 1;  // A=1, B=2, ..., Z=26

    if (pos <= 9) {
        return pos;  // A-I → 1-9
    }
    else {
        int sum = (pos / 10) + (pos % 10);
        if (sum > 9) {
            return 0;  // S(19) → 1+9=10 → 0
        }
        return sum;  // J(10)→1, K(11)→2, ..., R(18)→9
    }
}

// ГЛАВНАЯ ФУНКЦИЯ: Генерация уникального ключа студента
// Вход: taskHashKey (8 символов, буквы A-Z и цифры 0-9)
//       userID (ID пользователя)
// Выход: 8-символьный ключ (только БУКВЫ A-Z)
std::wstring GenerateStudentKey(const std::wstring& taskHashKey, int userID) {
    if (taskHashKey.length() != 8) {
        return L"ERRORKEY";
    }

    std::wstring result;

    for (int i = 0; i < 8; i++) {
        wchar_t c = taskHashKey[i];

        // ========== ПРАВИЛО ДЛЯ ЦИФР ==========
        if (c >= L'0' && c <= L'9') {
            int digit = c - L'0';

            if (IsDigitInID(userID, digit)) {
                // Цифра ЕСТЬ в ID → заменяем на КОЛИЧЕСТВО (как букву)
                int count = CountDigitInID(userID, digit);
                result += CountToLetter(count);
                OutputDebugString((L"  Цифра " + std::to_wstring(digit) + L" есть в ID, count=" + std::to_wstring(count) + L" → " + result.back() + L"\n").c_str());
            }
            else {
                // Цифры НЕТ в ID → заменяем на букву (0→O, 1→A, 2→B, ...)
                result += DigitToLetter(digit);
                OutputDebugString((L"  Цифра " + std::to_wstring(digit) + L" нет в ID → " + result.back() + L"\n").c_str());
            }
        }
        // ========== ПРАВИЛО ДЛЯ БУКВ ==========
        else if (c >= L'A' && c <= L'Z') {
            int digit = LetterToDigit(c);
            if (digit >= 0 && digit <= 9) {
                // Цифра → буква (0→O, 1→A, ..., 9→I)
                result += DigitToLetter(digit);
                OutputDebugString((L"  Буква " + std::wstring(1, c) + L" → позиция " + std::to_wstring(c - L'A' + 1) + L" → сумма=" + std::to_wstring(digit) + L" → " + result.back() + L"\n").c_str());
            }
            else {
                result += L'?';
            }
        }
        else {
            result += L'?';
        }
    }

    return result;
}



// ========== ПАРСИНГ ЗАПРОСА 1С В СТРУКТУРУ ==========
ParsedQuery Parse1CQuery(const std::wstring& query) {
    ParsedQuery result;

    if (query.empty()) {
        result.errorMessage = L"Запрос пуст";
        return result;
    }

    // Нормализуем весь запрос
    std::wstring normalized = NormalizeString(query);

    // ========== 1. НАХОДИМ КЛЮЧЕВЫЕ СЛОВА ==========
    size_t selectPos = normalized.find(L"ВЫБРАТЬ");
    size_t fromPos = normalized.find(L"ИЗ");
    size_t wherePos = normalized.find(L"ГДЕ");
    size_t orderPos = normalized.find(L"СОРТИРОВАТЬПО");
    size_t limitPos = normalized.find(L"ОГРАНИЧИТЬ");

    // Проверка наличия обязательных частей
    if (selectPos == std::wstring::npos) {
        result.errorMessage = L"Отсутствует ключевое слово ВЫБРАТЬ";
        return result;
    }
    if (fromPos == std::wstring::npos || fromPos < selectPos) {
        result.errorMessage = L"Отсутствует ключевое слово ИЗ после ВЫБРАТЬ";
        return result;
    }

    // ========== 2. ИЗВЛЕКАЕМ ПОЛЯ SELECT ==========
    std::wstring fieldsPart = normalized.substr(
        selectPos + 7,  // длина "ВЫБРАТЬ"
        fromPos - selectPos - 7
    );

    // ОТЛАДКА: выводим вырезанную часть с полями
    OutputDebugString(L"=== DEBUG Parse1CQuery ===\n");
    OutputDebugString((L"fieldsPart = '" + fieldsPart + L"'\n").c_str());

    // ========== НОВОЕ: Удаляем модификаторы из строки полей ==========
// Удаляем "ПЕРВЫЕ", "ПОСЛЕДНИЕ", "РАЗЛИЧНЫЕ" и следующие за ними цифры
    std::vector<std::wstring> modifiers = { L"ПЕРВЫЕ", L"ПОСЛЕДНИЕ", L"РАЗЛИЧНЫЕ" };
    for (const auto& mod : modifiers) {
        size_t pos = fieldsPart.find(mod);
        if (pos != std::wstring::npos) {
            // Удаляем модификатор
            fieldsPart.erase(pos, mod.length());
            // Удаляем следующие за ним цифры (например, "3" из "ПЕРВЫЕ3")
            while (pos < fieldsPart.length() && iswdigit(fieldsPart[pos])) {
                fieldsPart.erase(pos, 1);
            }
            break; // нашли один модификатор - выходим
        }
    }
    OutputDebugString((L"fieldsPart после удаления модификатора = '" + fieldsPart + L"'\n").c_str());


    // Разбиваем поля по запятым
// Разбиваем поля по запятым
    size_t commaPos = 0;
    size_t start = 0;
    while ((commaPos = fieldsPart.find(L',', start)) != std::wstring::npos) {
        std::wstring rawField = fieldsPart.substr(start, commaPos - start);
        if (!rawField.empty()) {
            // 🔥 ОТЛАДКА
            OutputDebugString(L"  rawField = '");
            OutputDebugString(rawField.c_str());
            OutputDebugString(L"'\n");

            std::wstring normalizedField = NormalizeFieldName(rawField);  // ← ЗАМЕНИТЬ

            OutputDebugString(L"  normalized = '");
            OutputDebugString(normalizedField.c_str());
            OutputDebugString(L"'\n");

            if (!normalizedField.empty()) {
                result.selectFields.insert(normalizedField);
            }
        }
        start = commaPos + 1;
    }

    // Последнее поле
    std::wstring rawLastField = fieldsPart.substr(start);
    if (!rawLastField.empty()) {
        // 🔥 ОТЛАДКА
        OutputDebugString(L"  rawField = '");
        OutputDebugString(rawLastField.c_str());
        OutputDebugString(L"'\n");

        std::wstring normalizedField = NormalizeFieldName(rawLastField);  // ← ЗАМЕНИТЬ

        OutputDebugString(L"  normalized = '");
        OutputDebugString(normalizedField.c_str());
        OutputDebugString(L"'\n");

        if (!normalizedField.empty()) {
            result.selectFields.insert(normalizedField);
        }
    }







    // ========== 3. ИЗВЛЕКАЕМ ТАБЛИЦУ ==========
    size_t tableEnd = normalized.length();
    if (wherePos != std::wstring::npos && wherePos > fromPos) {
        tableEnd = wherePos;
    }
    else if (orderPos != std::wstring::npos && orderPos > fromPos) {
        tableEnd = orderPos;
    }
    else if (limitPos != std::wstring::npos && limitPos > fromPos) {
        tableEnd = limitPos;
    }

    std::wstring tablePart = normalized.substr(fromPos + 2, tableEnd - fromPos - 2);
    result.fromTable = NormalizeTableName(tablePart);

    // ========== 4. ИЗВЛЕКАЕМ УСЛОВИЕ WHERE ==========
    if (wherePos != std::wstring::npos) {
        result.hasWhere = true;

        size_t whereEnd = normalized.length();
        if (orderPos != std::wstring::npos && orderPos > wherePos) {
            whereEnd = orderPos;
        }
        else if (limitPos != std::wstring::npos && limitPos > wherePos) {
            whereEnd = limitPos;
        }

        result.whereCondition = normalized.substr(wherePos + 3, whereEnd - wherePos - 3);

        size_t pos = 0;
        std::wstring searchPattern = L"СПРАВОЧНИК.СОТРУДНИКИ.";
        while ((pos = result.whereCondition.find(searchPattern, pos)) != std::wstring::npos) {
            result.whereCondition.replace(pos, searchPattern.length(), L"");
            pos += 1;
        }
    }

    // ========== 5. ИЗВЛЕКАЕМ СОРТИРОВКУ ==========
    if (orderPos != std::wstring::npos) {
        result.hasOrderBy = true;

        size_t orderEnd = normalized.length();
        if (limitPos != std::wstring::npos && limitPos > orderPos) {
            orderEnd = limitPos;
        }

        result.orderByField = normalized.substr(orderPos + 11, orderEnd - orderPos - 11);
    }

    // ========== 6. ИЗВЛЕКАЕМ LIMIT ==========
    if (limitPos != std::wstring::npos) {
        result.hasLimit = true;

        std::wstring limitPart = normalized.substr(limitPos + 8);
        result.limitValue = _wtoi(limitPart.c_str());
        if (result.limitValue <= 0 && !limitPart.empty()) {
            result.limitValue = 1;  // значение по умолчанию, если не удалось распарсить
        }
    }

    result.isValid = true;
    return result;
}



// ========== СРАВНЕНИЕ ДВУХ ПАРСНУТЫХ ЗАПРОСОВ ==========
bool CompareParsedQueries(const ParsedQuery& expected, const ParsedQuery& user,
    std::wstring& errors, int& similarityPercent) {

    OutputDebugString(L"=== DEBUG CompareParsedQueries ===\n");
    OutputDebugString((L"expected.selectFields.size() = " + std::to_wstring(expected.selectFields.size()) + L"\n").c_str());
    for (const auto& f : expected.selectFields) {
        OutputDebugString((L"  expected поле: '" + f + L"'\n").c_str());
    }
    OutputDebugString((L"user.selectFields.size() = " + std::to_wstring(user.selectFields.size()) + L"\n").c_str());
    for (const auto& f : user.selectFields) {
        OutputDebugString((L"  user поле: '" + f + L"'\n").c_str());
    }

    errors.clear();
    similarityPercent = 100;
    int totalChecks = 5;  // поля, таблица, where, сортировка, limit
    int passedChecks = 0;

    // ========== 1. СРАВНЕНИЕ ПОЛЕЙ ==========
    if (expected.selectFields == user.selectFields) {
        passedChecks++;
    }
    else {
        // Проверяем, какие поля лишние, каких не хватает
        std::wstring missingFields;
        std::wstring extraFields;

        for (const auto& field : expected.selectFields) {
            if (user.selectFields.find(field) == user.selectFields.end()) {
                if (!missingFields.empty()) missingFields += L", ";
                missingFields += field;
            }
        }

        for (const auto& field : user.selectFields) {
            if (expected.selectFields.find(field) == expected.selectFields.end()) {
                if (!extraFields.empty()) extraFields += L", ";
                extraFields += field;
            }
        }

        if (!missingFields.empty()) {
            errors += L"❌ Не хватает полей: " + missingFields + L"\n";
        }
        if (!extraFields.empty()) {
            errors += L"❌ Лишние поля: " + extraFields + L"\n";
        }
    }

    // ========== 2. СРАВНЕНИЕ ТАБЛИЦЫ ==========
    if (expected.fromTable == user.fromTable) {
        passedChecks++;
    }
    else {
        errors += L"❌ Неправильная таблица. Ожидалось: " + expected.fromTable +
            L", получено: " + user.fromTable + L"\n";
    }

    // ========== 3. СРАВНЕНИЕ WHERE ==========
    if (expected.hasWhere == user.hasWhere) {
        if (expected.hasWhere) {
            if (expected.whereCondition == user.whereCondition) {
                passedChecks++;
            }
            else {
                errors += L"❌ Неправильное условие WHERE.\n";
                errors += L"   Ожидалось: " + expected.whereCondition + L"\n";
                errors += L"   Получено:  " + user.whereCondition + L"\n";
            }
        }
        else {
            // WHERE нет ни у кого — проверка пройдена
            passedChecks++;
        }
    }
    else {
        if (expected.hasWhere && !user.hasWhere) {
            errors += L"❌ Отсутствует блок ГДЕ (требуется по заданию)\n";
        }
        else if (!expected.hasWhere && user.hasWhere) {
            errors += L"❌ Лишний блок ГДЕ (не требуется по заданию)\n";
        }
    }

    // ========== 4. СРАВНЕНИЕ СОРТИРОВКИ ==========
    if (expected.hasOrderBy == user.hasOrderBy) {
        if (expected.hasOrderBy) {
            if (expected.orderByField == user.orderByField) {
                passedChecks++;
            }
            else {
                errors += L"❌ Неправильная сортировка. Ожидалось: " +
                    expected.orderByField + L", получено: " + user.orderByField + L"\n";
            }
        }
        else {
            passedChecks++;
        }
    }
    else {
        if (expected.hasOrderBy && !user.hasOrderBy) {
            errors += L"❌ Отсутствует сортировка (требуется по заданию)\n";
        }
        else if (!expected.hasOrderBy && user.hasOrderBy) {
            errors += L"❌ Лишняя сортировка (не требуется по заданию)\n";
        }
    }

    // ========== 5. СРАВНЕНИЕ LIMIT ==========
    if (expected.hasLimit == user.hasLimit) {
        if (expected.hasLimit) {
            if (expected.limitValue == user.limitValue) {
                passedChecks++;
            }
            else {
                errors += L"❌ Неправильный LIMIT. Ожидалось: " +
                    std::to_wstring(expected.limitValue) +
                    L", получено: " + std::to_wstring(user.limitValue) + L"\n";
            }
        }
        else {
            passedChecks++;
        }
    }
    else {
        if (expected.hasLimit && !user.hasLimit) {
            errors += L"❌ Отсутствует LIMIT (требуется по заданию)\n";
        }
        else if (!expected.hasLimit && user.hasLimit) {
            errors += L"❌ Лишний LIMIT (не требуется по заданию)\n";
        }
    }

    // Вычисляем процент совпадения
    similarityPercent = (passedChecks * 100) / totalChecks;

    return (passedChecks == totalChecks);
}



// Ключевые слова 1С
static std::vector<std::wstring> g_keywords1C = {
    L"ВЫБРАТЬ", L"ИЗ", L"ГДЕ", L"СОРТИРОВАТЬ ПО", L"ОГРАНИЧИТЬ",
    L"ОБЪЕДИНИТЬ", L"ЛЕВОЕ СОЕДИНЕНИЕ", L"ВНУТРЕННЕЕ СОЕДИНЕНИЕ",
    L"ПОЛНОЕ СОЕДИНЕНИЕ", L"ГРУППИРОВАТЬ ПО", L"ИМЕЮЩИЕ", L"ПОДЗАПРОС"
};

// Ключевые слова SQL
static std::vector<std::wstring> g_keywordsSQL = {
    L"SELECT", L"FROM", L"WHERE", L"ORDER BY", L"LIMIT",
    L"JOIN", L"LEFT JOIN", L"RIGHT JOIN", L"INNER JOIN",
    L"GROUP BY", L"HAVING", L"UNION", L"INSERT", L"UPDATE", L"DELETE"
};

// Имена полей (1С и SQL)
static std::vector<std::wstring> g_fieldNamesList = {
    L"Код", L"Наименование", L"Отдел", L"Оклад",
    L"ID", L"Name", L"Department", L"Salary"
};



// Отладочная функция для вывода информации о раскраске слов
void DebugColorizeInfo(const std::wstring& text, bool is1C) {
    OutputDebugString(L"\n========== COLORIZE DEBUG ==========\n");
    OutputDebugString((L"Текст: " + text + L"\n").c_str());
    OutputDebugString((L"Язык: " + std::wstring(is1C ? L"1С" : L"SQL") + L"\n").c_str());

    SyntaxColors& colors = is1C ? g_colors1C : g_colorsSQL;
    std::vector<std::wstring>& keywords = is1C ? g_keywords1C : g_keywordsSQL;

    OutputDebugString(L"\n--- Цвета ---\n");
    wchar_t colorBuf[256];
    wsprintf(colorBuf, L"KEYWORD (команды): RGB(%d,%d,%d) - ОРАНЖЕВЫЙ\n",
        GetRValue(colors.keyword), GetGValue(colors.keyword), GetBValue(colors.keyword));
    OutputDebugString(colorBuf);
    wsprintf(colorBuf, L"FIELD (поля): RGB(%d,%d,%d) - ЖЁЛТЫЙ\n",
        GetRValue(colors.field), GetGValue(colors.field), GetBValue(colors.field));
    OutputDebugString(colorBuf);
    wsprintf(colorBuf, L"TABLE (таблицы): RGB(%d,%d,%d) - ФИОЛЕТОВЫЙ\n",
        GetRValue(colors.table), GetGValue(colors.table), GetBValue(colors.table));
    OutputDebugString(colorBuf);
    wsprintf(colorBuf, L"PARAM (параметры): RGB(%d,%d,%d) - СЕРЕБРИСТЫЙ\n",
        GetRValue(colors.param), GetGValue(colors.param), GetBValue(colors.param));
    OutputDebugString(colorBuf);
    wsprintf(colorBuf, L"TEXT (обычный): RGB(%d,%d,%d) - СВЕТЛО-СЕРЫЙ\n",
        GetRValue(colors.text), GetGValue(colors.text), GetBValue(colors.text));
    OutputDebugString(colorBuf);

    OutputDebugString(L"\n--- Ключевые слова ---\n");
    for (const auto& kw : keywords) {
        OutputDebugString((kw + L"\n").c_str());
    }

    OutputDebugString(L"\n--- Разбор слов ---\n");

    size_t pos = 0;
    while (pos < text.length()) {
        while (pos < text.length() && (text[pos] == L' ' || text[pos] == L'\r' || text[pos] == L'\n' ||
            text[pos] == L'\t' || text[pos] == L',' || text[pos] == L';')) {
            pos++;
        }

        if (pos >= text.length()) break;

        size_t end = pos;
        while (end < text.length() && text[end] != L' ' && text[end] != L'\r' && text[end] != L'\n' &&
            text[end] != L'\t' && text[end] != L',' && text[end] != L';' && text[end] != L'(' && text[end] != L')') {
            end++;
        }

        if (end == pos) {
            pos++;
            continue;
        }

        std::wstring word = text.substr(pos, end - pos);

        auto toUpperRussian = [](const std::wstring& str) -> std::wstring {
            std::wstring result = str;
            for (wchar_t& c : result) {
                if (c >= L'а' && c <= L'я') c = c - L'а' + L'А';
                else if (c == L'ё') c = L'Ё';
                else if (c >= L'a' && c <= L'z') c = c - L'a' + L'A';
            }
            return result;
            };
        std::wstring wordUpper = toUpperRussian(word);

        std::wstring wordClean = wordUpper;
        if (!wordClean.empty() && wordClean.back() == L'.') {
            wordClean.pop_back();
        }

        // Проверка типов
        bool isKeyword = false;
        std::wstring matchedKeyword;
        for (const auto& kw : keywords) {
            std::wstring kwUpper = kw;
            for (auto& c : kwUpper) c = towupper(c);
            if (wordClean == kwUpper) {
                isKeyword = true;
                matchedKeyword = kw;
                break;
            }
        }

        bool isField = false;
        for (const auto& field : g_fieldNamesList) {
            if (word == field) {
                isField = true;
                break;
            }
        }

        bool isTable = false;
        if (is1C) {
            if (wordUpper.find(L"СПРАВОЧНИК.") == 0) {
                isTable = true;
            }
        }
        else {
            for (const auto& table : { L"Employees", L"Products", L"Orders" }) {
                if (word == table) {
                    isTable = true;
                    break;
                }
            }
        }

        bool isParam = false;
        if ((word.length() >= 2 && word.front() == L'"' && word.back() == L'"') ||
            (word.length() >= 2 && word.front() == L'\'' && word.back() == L'\'')) {
            isParam = true;
        }
        else {
            bool isNumber = true;
            for (wchar_t c : word) {
                if (!iswdigit(c) && c != L'.' && c != L'-' && c != L'*') {
                    isNumber = false;
                    break;
                }
            }
            if (isNumber && !word.empty()) {
                isParam = true;
            }
        }

        // Вывод результата 
        std::wstring typeStr;
        if (isKeyword) typeStr = L"КЛЮЧЕВОЕ СЛОВО (" + matchedKeyword + L") -> ОРАНЖЕВЫЙ";
        else if (isField) typeStr = L"ПОЛЕ -> ЖЁЛТЫЙ";
        else if (isTable) typeStr = L"ТАБЛИЦА -> ФИОЛЕТОВЫЙ";
        else if (isParam) typeStr = L"ПАРАМЕТР -> СЕРЕБРИСТЫЙ";
        else typeStr = L"ОБЫЧНЫЙ ТЕКСТ -> СВЕТЛО-СЕРЫЙ";

        wchar_t wordBuf[512];
        wsprintf(wordBuf, L"Слово: '%s' -> %s\n", word.c_str(), typeStr.c_str());
        OutputDebugString(wordBuf);

        pos = end;
    }

    OutputDebugString(L"========== END DEBUG ==========\n\n");
}

// Отладочная функция для анализа раскраски текста
void DebugColoredTextAnalysis(const std::wstring& text, bool is1C) {
    OutputDebugString(L"\n========== АНАЛИЗ РАСКРАСКИ ТЕКСТА ==========\n");
    OutputDebugString((L"Исходный текст: \"" + text + L"\"\n").c_str());
    OutputDebugString((L"Язык: " + std::wstring(is1C ? L"1С" : L"SQL") + L"\n").c_str());

    SyntaxColors& colors = is1C ? g_colors1C : g_colorsSQL;
    std::vector<std::wstring>& keywords = is1C ? g_keywords1C : g_keywordsSQL;

    OutputDebugString(L"\n--- Цветовая схема ---\n");
    wchar_t buf[256];
    wsprintf(buf, L"КЛЮЧЕВЫЕ СЛОВА: RGB(%d,%d,%d) ОРАНЖЕВЫЙ\n",
        GetRValue(colors.keyword), GetGValue(colors.keyword), GetBValue(colors.keyword));
    OutputDebugString(buf);
    wsprintf(buf, L"ПОЛЯ: RGB(%d,%d,%d) ЖЁЛТЫЙ\n",
        GetRValue(colors.field), GetGValue(colors.field), GetBValue(colors.field));
    OutputDebugString(buf);
    wsprintf(buf, L"ТАБЛИЦЫ: RGB(%d,%d,%d) ФИОЛЕТОВЫЙ\n",
        GetRValue(colors.table), GetGValue(colors.table), GetBValue(colors.table));
    OutputDebugString(buf);
    wsprintf(buf, L"ПАРАМЕТРЫ: RGB(%d,%d,%d) СЕРЕБРИСТЫЙ\n",
        GetRValue(colors.param), GetGValue(colors.param), GetBValue(colors.param));
    OutputDebugString(buf);
    wsprintf(buf, L"ОБЫЧНЫЙ ТЕКСТ: RGB(%d,%d,%d) СВЕТЛО-СЕРЫЙ\n",
        GetRValue(colors.text), GetGValue(colors.text), GetBValue(colors.text));
    OutputDebugString(buf);

    OutputDebugString(L"\n--- Список ключевых слов ---\n");
    for (const auto& kw : keywords) {
        OutputDebugString((L"  " + kw + L"\n").c_str());
    }

    OutputDebugString(L"\n--- ПОСЛОВНЫЙ РАЗБОР ---\n");

    // Функция для преобразования в верхний регистр с поддержкой русских букв
    auto toUpperRussian = [](const std::wstring& str) -> std::wstring {
        std::wstring result = str;
        for (wchar_t& c : result) {
            if (c >= L'а' && c <= L'я') c = c - L'а' + L'А';
            else if (c == L'ё') c = L'Ё';
            else if (c >= L'a' && c <= L'z') c = c - L'a' + L'A';
        }
        return result;
        };

    size_t pos = 0;
    int wordIndex = 0;

    while (pos < text.length()) {
        // Пропускаем разделители
        while (pos < text.length() && (text[pos] == L' ' || text[pos] == L'\r' || text[pos] == L'\n' ||
            text[pos] == L'\t' || text[pos] == L',' || text[pos] == L';' || text[pos] == L'(' || text[pos] == L')')) {
            pos++;
        }

        if (pos >= text.length()) break;

        size_t end = pos;
        while (end < text.length() && text[end] != L' ' && text[end] != L'\r' && text[end] != L'\n' &&
            text[end] != L'\t' && text[end] != L',' && text[end] != L';' && text[end] != L'(' && text[end] != L')') {
            end++;
        }

        if (end == pos) {
            pos++;
            continue;
        }

        std::wstring word = text.substr(pos, end - pos);
        std::wstring wordUpper = toUpperRussian(word);

        // Определяем тип слова
        std::wstring wordType = L"НЕИЗВЕСТНО";
        COLORREF assignedColor = colors.text;

        // Проверка на ключевое слово
        bool isKeyword = false;
        for (const auto& kw : keywords) {
            std::wstring kwUpper = toUpperRussian(kw);
            if (wordUpper == kwUpper) {
                isKeyword = true;
                assignedColor = colors.keyword;
                wordType = L"КЛЮЧЕВОЕ СЛОВО";
                break;
            }
        }

        // Проверка на таблицу (только для 1С)
        bool isTable = false;
        if (!isKeyword && is1C) {
            if (wordUpper.find(L"СПРАВОЧНИК") != std::wstring::npos) {
                isTable = true;
                assignedColor = colors.table;
                wordType = L"ТАБЛИЦА (СПРАВОЧНИК)";
            }
        }

        // Проверка на поле
        bool isField = false;
        if (!isKeyword && !isTable) {
            for (const auto& field : g_fieldNamesList) {
                if (word == field) {
                    isField = true;
                    assignedColor = colors.field;
                    wordType = L"ПОЛЕ";
                    break;
                }
            }
        }

        // Проверка на параметр
        bool isParam = false;
        if (!isKeyword && !isTable && !isField) {
            if ((word.length() >= 2 && word.front() == L'"' && word.back() == L'"') ||
                (word.length() >= 2 && word.front() == L'\'' && word.back() == L'\'')) {
                isParam = true;
                assignedColor = colors.param;
                wordType = L"ПАРАМЕТР (СТРОКА)";
            }
            else {
                bool isNumber = true;
                for (wchar_t c : word) {
                    if (!iswdigit(c) && c != L'.' && c != L'-' && c != L'*') {
                        isNumber = false;
                        break;
                    }
                }
                if (isNumber && !word.empty()) {
                    isParam = true;
                    assignedColor = colors.param;
                    wordType = L"ПАРАМЕТР (ЧИСЛО)";
                }
            }
        }

        // Если ничего не подошло - обычный текст
        if (!isKeyword && !isTable && !isField && !isParam) {
            wordType = L"ОБЫЧНЫЙ ТЕКСТ";
            assignedColor = colors.text;
        }

        // Выводим результат
        wchar_t result[1024];
        wsprintf(result, L"[%d] Слово: '%s' -> %s\n    Цвет: RGB(%d,%d,%d)\n    Длина: %d, Позиция: %d\n",
            wordIndex, word.c_str(), wordType.c_str(),
            GetRValue(assignedColor), GetGValue(assignedColor), GetBValue(assignedColor),
            (int)word.length(), (int)pos);
        OutputDebugString(result);

        // Дополнительная информация для отладки
        if (word == L"Справочник.Сотрудники" || word == L"Справочник" || word == L"Сотрудники") {
            OutputDebugString(L"    *** ВНИМАНИЕ: Обнаружено ключевое слово справочника! ***\n");
            OutputDebugString((L"    wordUpper = '" + wordUpper + L"'\n").c_str());
            if (wordUpper.find(L"СПРАВОЧНИК") != std::wstring::npos) {
                OutputDebugString(L"    Найдено 'СПРАВОЧНИК' в слове\n");
            }
            if (wordUpper.find(L"СОТРУДНИКИ") != std::wstring::npos) {
                OutputDebugString(L"    Найдено 'СОТРУДНИКИ' в слове\n");
            }
        }

        pos = end;
        wordIndex++;
    }

    OutputDebugString(L"========== КОНЕЦ АНАЛИЗА ==========\n\n");
}








// Функция раскраски текста в RichEdit     DebugColorizeInfo(text, is1C);

void ColorizeRichEdit(HWND hRichEdit, const std::wstring& text, bool is1C) {
    DebugColorizeInfo(text, is1C);
    DebugColoredTextAnalysis(text, is1C);
    if (!hRichEdit || !IsWindow(hRichEdit)) return;

    // Просто устанавливаем текст
    SetWindowTextW(hRichEdit, text.c_str());

    // Устанавливаем серебристый цвет для всего текста
    CHARFORMAT2W cf;
    ZeroMemory(&cf, sizeof(cf));
    cf.cbSize = sizeof(cf);
    cf.dwMask = CFM_COLOR;
    cf.crTextColor = RGB(192, 192, 192);  // Серебристый

    SendMessageW(hRichEdit, EM_SETCHARFORMAT, SCF_ALL, (LPARAM)&cf);
}



















std::vector<bool> g_commandUsed;
HBRUSH hBrushActive = nullptr;
HBRUSH hBrushInactive = nullptr;
HBRUSH hBrushHover = nullptr;

// Добавьте после других глобальных переменных
bool g_isResizingNode = false;
VisualNode* g_resizingNode = nullptr;
int g_resizeStartWidth = 0;
POINT g_resizeStartPoint;

extern bool isAuthorized;
extern User currentUser;

// В глобальные переменные добавьте:
float g_zoom = 1.0f;
const float MIN_ZOOM = 0.5f;
const float MAX_ZOOM = 2.0f;

int g_hoveredConnection = -1;  // Индекс подсвеченного соединения (-1 если нет)

// Добавьте после других глобальных переменных
std::wstring g_customBlockResult;
bool g_customBlockConfirmed = false;
LRESULT CALLBACK VisualQueryProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK ConstructorWindowProc(HWND, UINT, WPARAM, LPARAM);
// Функция для рисования нода
// Функция для рисования нода (исправленная с масштабированием)
// 
// 
// 
// Функция для рисования нода (исправленная - не меняем pin.rect)

// Добавьте функцию для проверки, находится ли точка на линии
// В IsPointOnLine - добавьте принудительную инициализацию
// 
// Функция для расчёта ширины текста в пикселях
// Функция для получения ширины текста в пикселях

// Добавьте эту функцию после других глобальных функций

// Добавление сообщения в лог
void AddLogMessage(LogLevel level, const std::wstring& text, int nodeId, int pinIndex) {
    // тело
    // Получаем текущее время
    SYSTEMTIME st;
    GetLocalTime(&st);
    wchar_t timeBuf[16];
    wsprintf(timeBuf, L"[%02d:%02d:%02d] ", st.wHour, st.wMinute, st.wSecond);

    LogMessage msg;
    msg.level = level;
    msg.text = timeBuf + text;
    msg.nodeId = nodeId;
    msg.pinIndex = pinIndex;

    // Добавляем в вектор
    g_currentLogs.push_back(msg);

    // Обновляем панель логов, если она существует VisualQueryProc 
    if (g_hLogPanel && IsWindow(g_hLogPanel)) {
        // Перерисовываем панель
        InvalidateRect(g_hLogPanel, NULL, TRUE);
        // Автопрокрутка вниз (если нужно)
        SendMessage(g_hLogPanel, WM_VSCROLL, SB_BOTTOM, 0);
    }

    // Выводим в OutputDebugString для отладки
    wchar_t dbg[1024];
    wsprintf(dbg, L"%s\n", msg.text.c_str());
    OutputDebugString(dbg);
}

// Очистка логов
void ClearLogs() {
    g_currentLogs.clear();
    if (g_hLogPanel && IsWindow(g_hLogPanel)) {
        InvalidateRect(g_hLogPanel, NULL, TRUE);
    }
}

std::wstring GetRussianFieldName(const std::wstring& englishField) {
    if (englishField == L"ID") return L"Код";
    if (englishField == L"Name") return L"Наименование";
    if (englishField == L"Department") return L"Отдел";
    if (englishField == L"Salary") return L"Оклад";
    return englishField;
}

// Функция для получения полного 1С-имени поля WM_COMMAND 
std::wstring GetFull1CFieldName(const std::wstring& englishField) {
    std::wstring russianName = GetRussianFieldName(englishField);
    return L"Справочник.Сотрудники." + russianName;
}

int GetTextWidth(HDC hdc, const std::wstring& text, int fontSize) {
    HFONT hFont = CreateFont(fontSize, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
        DEFAULT_PITCH, L"Arial");
    HGDIOBJ oldFont = SelectObject(hdc, hFont);

    SIZE textSize;
    GetTextExtentPoint32W(hdc, text.c_str(), text.length(), &textSize);

    SelectObject(hdc, oldFont);
    DeleteObject(hFont);

    return textSize.cx;
}

// 
// Добавьте эту функцию

void SyncNodeRect(VisualNode& node) {
    node.rect.right = node.rect.left + node.width;
    node.rect.bottom = node.rect.top + node.height;

    // Пины по центру блока по вертикали
    int pinY = node.rect.top + (node.height / 2) - PIN_RADIUS;

    for (auto& pin : node.pins) {
        if (pin.type == NodePin::Input) {
            pin.rect.left = node.rect.left - PIN_RADIUS;
            pin.rect.right = node.rect.left + PIN_RADIUS;
        }
        else {
            pin.rect.left = node.rect.right - PIN_RADIUS;
            pin.rect.right = node.rect.right + PIN_RADIUS;
        }
        pin.rect.top = pinY;
        pin.rect.bottom = pinY + PIN_RADIUS * 2;
    }
}

// Добавьте эту функцию ПЕРЕД ShowCustomBlockNameDialog
LRESULT CALLBACK CustomBlockNameDialogProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_COMMAND:
        if (LOWORD(wParam) == 1) { // OK
            HWND hEdit = GetDlgItem(hDlg, 100);
            wchar_t buffer[256];
            GetWindowTextW(hEdit, buffer, 256);
            g_customBlockResult = buffer;
            g_customBlockConfirmed = true;
            DestroyWindow(hDlg);
            return TRUE;
        }
        else if (LOWORD(wParam) == 2) { // Cancel
            g_customBlockConfirmed = false;
            DestroyWindow(hDlg);
            return TRUE;
        }
        break;

    case WM_CLOSE:
        g_customBlockConfirmed = false;
        DestroyWindow(hDlg);
        return TRUE;
    }
    return DefWindowProc(hDlg, msg, wParam, lParam);
}

std::wstring Normalize1CIdentifier(const std::wstring& input) {
    std::wstring result = input;

    // 1. Удаляем префикс "Справочник.Сотрудники."
    size_t pos = 0;
    std::wstring searchPattern = L"Справочник.Сотрудники.";
    while ((pos = result.find(searchPattern, pos)) != std::wstring::npos) {
        result.replace(pos, searchPattern.length(), L"");
        pos += 1;
    }

    // 2. Удаляем "КАК ..." (для SELECT)
    size_t kakPos = result.find(L"КАК");
    if (kakPos != std::wstring::npos) {
        result = result.substr(0, kakPos);
    }

    // 3. Удаляем лишние пробелы
    while (!result.empty() && result.front() == L' ') result.erase(0, 1);
    while (!result.empty() && result.back() == L' ') result.pop_back();

    // 4. Приводим к верхнему регистру
    for (auto& c : result) {
        if (c >= L'а' && c <= L'я') c = c - L'а' + L'А';
        else if (c == L'ё') c = L'Ё';
        else if (c >= L'a' && c <= L'z') c = c - L'a' + L'A';
    }

    // 5. Заменяем двойные кавычки на одинарные (для значений)
    for (auto& c : result) {
        if (c == L'"') c = L'\'';
    }

    // 6. Заменяем операторы сравнения
   pos = 0;
    while ((pos = result.find(L"==", pos)) != std::wstring::npos) {
        result.replace(pos, 2, L"=");
        pos += 1;
    }
    pos = 0;
    while ((pos = result.find(L"!=", pos)) != std::wstring::npos) {
        result.replace(pos, 2, L"<>");
        pos += 1;
    }

    return result;
}

// Добавьте функцию для проверки, находится ли точка на линии
bool IsPointOnLine(const NodeConnection& conn, POINT point, float& distance) {
    VisualNode* sourceNode = nullptr;
    VisualNode* targetNode = nullptr;

    for (auto& node : g_visualNodes) {
        if (node.id == conn.sourceNodeId) sourceNode = &node;
        if (node.id == conn.targetNodeId) targetNode = &node;
    }

    if (!sourceNode || !targetNode ||
        conn.sourcePinIndex >= sourceNode->pins.size() ||
        conn.targetPinIndex >= targetNode->pins.size()) {
        distance = 9999.0f;
        return false;
    }

    const NodePin& sourcePin = sourceNode->pins[conn.sourcePinIndex];
    const NodePin& targetPin = targetNode->pins[conn.targetPinIndex];

    POINT sourcePoint = {
        (LONG)((sourcePin.rect.left + sourcePin.rect.right) / 2 * g_zoom),
        (LONG)((sourcePin.rect.top + sourcePin.rect.bottom) / 2 * g_zoom)
    };
    POINT targetPoint = {
        (LONG)((targetPin.rect.left + targetPin.rect.right) / 2 * g_zoom),
        (LONG)((targetPin.rect.top + targetPin.rect.bottom) / 2 * g_zoom)
    };

    int offset = (int)(50 * g_zoom);
    float minDist = 9999.0f;

    for (int i = 0; i <= 30; i++) {
        float t = i / 30.0f;

        float x = (1 - t) * (1 - t) * (1 - t) * sourcePoint.x +
            3 * (1 - t) * (1 - t) * t * (sourcePoint.x + offset) +
            3 * (1 - t) * t * t * (targetPoint.x - offset) +
            t * t * t * targetPoint.x;
        float y = (1 - t) * (1 - t) * (1 - t) * sourcePoint.y +
            3 * (1 - t) * (1 - t) * t * sourcePoint.y +
            3 * (1 - t) * t * t * targetPoint.y +
            t * t * t * targetPoint.y;

        float dx = (float)point.x - x;
        float dy = (float)point.y - y;
        float dist = sqrt(dx * dx + dy * dy);

        if (dist < minDist) {
            minDist = dist;
        }
    }

    distance = minDist;
    return minDist < 40.0f;
}
std::wstring NormalizeCondition(const std::wstring& cond) {
    std::wstring result = cond;
    // Удаляем все пробелы и переносы
    result.erase(std::remove_if(result.begin(), result.end(), ::isspace), result.end());
    // Приводим к верхнему регистру
    for (auto& c : result) c = towupper(c);
    // Заменяем операторы
    if (result.find(L"==") != std::wstring::npos) {
        size_t pos = result.find(L"==");
        result.replace(pos, 2, L"=");
    }
    if (result.find(L"!=") != std::wstring::npos) {
        size_t pos = result.find(L"!=");
        result.replace(pos, 2, L"<>");
    }
    return result;
}
// Добавьте перед VisualQueryProc
void SetBlockColorsForTask(int taskID, int complexityID) {
    // Можно настроить под свои задачи
    switch (taskID) {
    case 1:
        g_currentBlockColors = BlockColors(RGB(70, 70, 200), RGB(255, 255, 255), RGB(255, 200, 0));
        break;
    case 2:
        g_currentBlockColors = BlockColors(RGB(200, 70, 70), RGB(255, 255, 255), RGB(0, 200, 255));
        break;
    case 3:
        g_currentBlockColors = BlockColors(RGB(70, 200, 70), RGB(255, 255, 255), RGB(255, 100, 100));
        break;
    default:
        g_currentBlockColors = BlockColors(RGB(80, 80, 80), RGB(255, 255, 255), RGB(255, 165, 0));
        break;
    }
}

// Добавьте перед VisualQueryProc
// Добавьте перед VisualQueryProc
bool ShowCustomBlockNameDialog(HWND hParent, std::wstring& result) {
    // Просто устанавливаем имя по умолчанию без диалога
    result = L"Custom Block";
    OutputDebugString(L"=== Кастом блок создан с именем Custom Block ===\n");
    return true;
}



// Функция для получения ширины текста в пикселях (без HDC)
int GetTextWidthFromString(const std::wstring& text, int fontSize, float zoom) {
    HDC hdc = GetDC(NULL);
    HFONT hFont = CreateFont(fontSize * zoom, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
        DEFAULT_PITCH, L"Arial");
    HGDIOBJ oldFont = SelectObject(hdc, hFont);

    SIZE textSize;
    GetTextExtentPoint32W(hdc, text.c_str(), text.length(), &textSize);

    SelectObject(hdc, oldFont);
    DeleteObject(hFont);
    ReleaseDC(NULL, hdc);

    return textSize.cx;
}


// Функция для рисования нода (исправленная с кнопкой редактирования)
// Функция для рисования нода (исправленная с масштабированием и настраиваемыми цветами)
void DrawNode(HDC hdc, VisualNode& node) {

    // Временная отладка - добавьте в начало DrawNode
    if (node.command == L"END") {
        OutputDebugString(L"DrawNode: END блок найден!\n");
    }
    else if (node.command == L"ВЫБРАТЬ*") {
        OutputDebugString(L"DrawNode: ВЫБРАТЬ* блок найден!\n");
    }
    else {
        wchar_t dbg[256];
        wsprintf(dbg, L"DrawNode: другой блок, command = %s\n", node.command.c_str());
        OutputDebugString(dbg);
    }

    // Масштабируем прямоугольник нода
    RECT scaledRect = {
        (LONG)(node.rect.left * g_zoom),
        (LONG)(node.rect.top * g_zoom),
        (LONG)((node.rect.left + node.width) * g_zoom),
        (LONG)((node.rect.top + node.height) * g_zoom)
    };

    // Масштабируем размеры
    int scaledFontSize = (int)(10 * g_zoom);
    if (scaledFontSize < 6) scaledFontSize = 6;

    // Определяем тип блока
    bool isCommand = (node.command == L"ВЫБРАТЬ" || node.command == L"ИЗ" ||
        node.command == L"ГДЕ" || node.command == L"СОРТИРОВАТЬ ПО" ||
        node.command == L"СОРТИРОВАТЬ ПО ВОЗР" ||  // ← ДОБАВИТЬ
        node.command == L"СОРТИРОВАТЬ ПО УБЫВ" ||  // ← ДОБАВИТЬ
        node.command == L"ОГРАНИЧИТЬ" || node.command == L"ОБЪЕДИНИТЬ");
    bool isCustom = (node.command == L"Кастом Блок");
    bool isField = !isCommand && !isCustom && !node.command.empty();
    // Проверка, является ли блок справочником
    bool isTable = (node.command == L"Employees" || node.command == L"Products" || node.command == L"Orders");
    // Выбираем цвета для фона, рамки и текста
    COLORREF bgColor;
    COLORREF borderColor;
    COLORREF textColor;



    if (node.command == L"ВЫБРАТЬ*") {
        // Стартовый блок: светло-фиолетовый фон, чёрный текст
        bgColor = node.isSelected ? RGB(180, 150, 220) : RGB(200, 170, 230);
        borderColor = RGB(0, 200, 255);
        textColor = RGB(0, 0, 0);  // Чёрный текст
    }
    else if (node.command == L"END") {
        // Завершающий блок: светло-зелёный фон, чёрный текст
        bgColor = node.isSelected ? RGB(100, 200, 100) : RGB(150, 220, 150);
        borderColor = RGB(0, 200, 100);
        textColor = RGB(0, 0, 0);
    }
    else if (isCustom) {
        // Кастом блоки: серый фон, белый текст
        bgColor = node.isSelected ? RGB(120, 120, 120) : RGB(80, 80, 80);
        borderColor = RGB(255, 165, 0);
        textColor = RGB(255, 255, 255);  // Белый текст
    }

    else if (isCommand) {
        // Команды: светло-жёлтый фон, чёрный текст, оранжевая рамка
        if (node.isSelected) {
            bgColor = RGB(255, 220, 100);  // Ярче при выделении
        }
        else {
            bgColor = RGB(255, 240, 180);  // Светло-жёлтый
        }
        borderColor = RGB(255, 165, 0);  // Оранжевая рамка
        textColor = RGB(0, 0, 0);  // Чёрный текст
    }
    else if (isTable) {
        // Справочники: красный фон, белый текст
        bgColor = node.isSelected ? RGB(200, 70, 70) : RGB(180, 50, 50);
        borderColor = RGB(255, 200, 100);
        textColor = RGB(255, 255, 255);
    }
    else { // Поле (и другие блоки)
        bgColor = node.isSelected ? RGB(70, 70, 200) : RGB(50, 100, 200);
        borderColor = RGB(255, 165, 0);
        textColor = RGB(255, 255, 255);
    }

    // Рисуем фон блока
    HBRUSH hBrush = CreateSolidBrush(bgColor);
    HPEN hPen = CreatePen(PS_SOLID, (int)(2 * g_zoom), borderColor);
    HGDIOBJ oldBrush = SelectObject(hdc, hBrush);
    HGDIOBJ oldPen = SelectObject(hdc, hPen);
    RoundRect(hdc, scaledRect.left, scaledRect.top, scaledRect.right, scaledRect.bottom,
        (int)(8 * g_zoom), (int)(8 * g_zoom));
    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(hBrush);
    DeleteObject(hPen);

    // Рисуем заголовок
    if (!node.isEditing) {
        std::wstring displayText;

        // Определяем текст для отображения
        if (isCustom) {
            displayText = node.customText.empty() ? L"Кастом Блок" : node.customText;
        }
        else if (isCommand) {
            displayText = node.text.empty() ? node.command : node.text;
        }
        else { // Поле
            displayText = node.command;
            if (displayText.empty()) displayText = node.text;
            if (displayText.empty()) displayText = L"Поле";
        }

        SetTextColor(hdc, textColor);
        SetBkMode(hdc, TRANSPARENT);

        // Доступная ширина для текста (ширина блока минус отступы)
        int availableWidth = (node.width - 20) * g_zoom;
        if (availableWidth < 20) availableWidth = 20;

        // Подбираем оптимальный размер шрифта
        int fontSize = 12;  // начинаем с максимального
        int textWidth = GetTextWidth(hdc, displayText, fontSize * g_zoom);

        // Уменьшаем шрифт, пока текст не поместится
        while (textWidth > availableWidth && fontSize > 8) {
            fontSize--;
            textWidth = GetTextWidth(hdc, displayText, fontSize * g_zoom);
        }

        // Создаём финальный шрифт
        HFONT hFont = CreateFont(fontSize * g_zoom, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
            DEFAULT_PITCH, L"Arial");
        HGDIOBJ oldFont = SelectObject(hdc, hFont);

        // Центрируем текст в блоке
        RECT titleRect = scaledRect;
        titleRect.left += 8;
        titleRect.right -= 8;
        titleRect.top += 4;
        titleRect.bottom -= 4;

        DrawTextW(hdc, displayText.c_str(), -1, &titleRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        SelectObject(hdc, oldFont);
        DeleteObject(hFont);
    }



    // Рисуем пины (остаётся без изменений)
    for (size_t i = 0; i < node.pins.size(); ++i) {
        const NodePin& pin = node.pins[i];

        RECT scaledPinRect = {
            (LONG)(pin.rect.left * g_zoom),
            (LONG)(pin.rect.top * g_zoom),
            (LONG)(pin.rect.right * g_zoom),
            (LONG)(pin.rect.bottom * g_zoom)
        };

        bool hasConnection = false;
        for (const auto& conn : g_nodeConnections) {
            if (pin.type == NodePin::Input) {
                if (conn.targetNodeId == node.id && conn.targetPinIndex == pin.pinIndex) {
                    hasConnection = true;
                    break;
                }
            }
            else {
                if (conn.sourceNodeId == node.id && conn.sourcePinIndex == pin.pinIndex) {
                    hasConnection = true;
                    break;
                }
            }
        }

        COLORREF pinColor = hasConnection ? RGB(80, 220, 80) : RGB(220, 80, 80);

        HBRUSH pinBrush = CreateSolidBrush(pinColor);
        SelectObject(hdc, pinBrush);
        Ellipse(hdc, scaledPinRect.left, scaledPinRect.top, scaledPinRect.right, scaledPinRect.bottom);
        DeleteObject(pinBrush);

        HPEN hPinBorder = CreatePen(PS_SOLID, 1, RGB(255, 255, 255));
        HGDIOBJ oldPinBorder = SelectObject(hdc, hPinBorder);
        Ellipse(hdc, scaledPinRect.left, scaledPinRect.top, scaledPinRect.right, scaledPinRect.bottom);
        SelectObject(hdc, oldPinBorder);
        DeleteObject(hPinBorder);

        SetTextColor(hdc, RGB(255, 255, 255));
        SetBkMode(hdc, TRANSPARENT);

        HFONT pinFont = CreateFont((int)(7 * g_zoom), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
            DEFAULT_PITCH, L"Arial");
        HGDIOBJ oldPinFont = SelectObject(hdc, pinFont);

        std::wstring pinText;
        if (pin.type == NodePin::Input) {
            pinText = L"in";
            RECT pinTextRect = {
                scaledPinRect.right + (int)(3 * g_zoom),
                scaledPinRect.top,
                scaledPinRect.right + (int)(20 * g_zoom),
                scaledPinRect.bottom
            };
            DrawTextW(hdc, pinText.c_str(), -1, &pinTextRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        }
        else {
            if (isField) {
                pinText = L"val";
            }
            else {
                pinText = L"out";
            }
            RECT pinTextRect = {
                scaledPinRect.left - (int)(25 * g_zoom),
                scaledPinRect.top,
                scaledPinRect.left - (int)(3 * g_zoom),
                scaledPinRect.bottom
            };
            DrawTextW(hdc, pinText.c_str(), -1, &pinTextRect, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
        }

        SelectObject(hdc, oldPinFont);
        DeleteObject(pinFont);
    }

    // Рисуем рамку выделения и подсказку
    if (node.isSelected) {
        HPEN hSelectedPen = CreatePen(PS_SOLID, (int)(2 * g_zoom), RGB(255, 255, 0));
        HGDIOBJ oldSelectedPen = SelectObject(hdc, hSelectedPen);
        HGDIOBJ oldSelectedBrush = SelectObject(hdc, GetStockObject(NULL_BRUSH));

        RoundRect(hdc, scaledRect.left, scaledRect.top, scaledRect.right, scaledRect.bottom,
            (int)(8 * g_zoom), (int)(8 * g_zoom));

        SelectObject(hdc, oldSelectedPen);
        SelectObject(hdc, oldSelectedBrush);
        DeleteObject(hSelectedPen);

        std::wstring hintText;
        if (node.command == L"Кастом Блок") {
            hintText = L"E-изменить | R-удалить";
        }
        else if (node.command == L"ВЫБРАТЬ*") {
            hintText = L"Старт (Неудаляемый)";
        }
        else if (node.command == L"END") {
            hintText = L"Конец (Неудаляемый)";
        }
        else {
            hintText = L"R-удалить";
        }

        HFONT hintFont = CreateFont((int)(10 * g_zoom), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH, L"Arial");
        HGDIOBJ oldHintFont = SelectObject(hdc, hintFont);

        SetTextColor(hdc, RGB(255, 255, 0));
        SetBkMode(hdc, TRANSPARENT);

        RECT hintRect = scaledRect;
        hintRect.top = scaledRect.bottom + 2;
        hintRect.bottom = hintRect.top + (int)(15 * g_zoom);

        DrawTextW(hdc, hintText.c_str(), -1, &hintRect, DT_CENTER | DT_TOP);

        SelectObject(hdc, oldHintFont);
        DeleteObject(hintFont);
    }
}

// Функция для рисования всех соединений
// Функция для рисования всех соединений (исправленная)
// Функция для рисования всех соединений (исправленная)
void DrawConnections(HDC hdc) {
    for (size_t idx = 0; idx < g_nodeConnections.size(); ++idx) {
        const auto& conn = g_nodeConnections[idx];

        VisualNode* sourceNode = nullptr;
        VisualNode* targetNode = nullptr;

        for (auto& node : g_visualNodes) {
            if (node.id == conn.sourceNodeId) sourceNode = &node;
            if (node.id == conn.targetNodeId) targetNode = &node;
        }

        if (sourceNode && targetNode &&
            conn.sourcePinIndex < sourceNode->pins.size() &&
            conn.targetPinIndex < targetNode->pins.size()) {

            const NodePin& sourcePin = sourceNode->pins[conn.sourcePinIndex];
            const NodePin& targetPin = targetNode->pins[conn.targetPinIndex];

            POINT sourceOriginalCenter = {
                (sourcePin.rect.left + sourcePin.rect.right) / 2,
                (sourcePin.rect.top + sourcePin.rect.bottom) / 2
            };
            POINT targetOriginalCenter = {
                (targetPin.rect.left + targetPin.rect.right) / 2,
                (targetPin.rect.top + targetPin.rect.bottom) / 2
            };

            POINT sourcePoint = {
                (LONG)(sourceOriginalCenter.x * g_zoom),
                (LONG)(sourceOriginalCenter.y * g_zoom)
            };
            POINT targetPoint = {
                (LONG)(targetOriginalCenter.x * g_zoom),
                (LONG)(targetOriginalCenter.y * g_zoom)
            };

            int offset = (int)(50 * g_zoom);

            // Выбираем цвет линии
            COLORREF lineColor;
            int lineWidth;
            if (g_hoveredConnection == (int)idx) {
                lineColor = RGB(255, 200, 0);  // Жёлтый при наведении
                lineWidth = (int)(3 * g_zoom);
            }
            else {
                lineColor = RGB(100, 255, 100);  // Зелёный
                lineWidth = (int)(2 * g_zoom);
            }

            HPEN hPen = CreatePen(PS_SOLID, lineWidth, lineColor);
            HGDIOBJ oldPen = SelectObject(hdc, hPen);

            // Рисуем кривую Безье
            POINT points[4];
            points[0] = sourcePoint;
            points[1].x = sourcePoint.x + offset;
            points[1].y = sourcePoint.y;
            points[2].x = targetPoint.x - offset;
            points[2].y = targetPoint.y;
            points[3] = targetPoint;

            PolyBezier(hdc, points, 4);

            SelectObject(hdc, oldPen);
            DeleteObject(hPen);
        }
    }
}

// ========== ТРАНСЛЯЦИЯ В SQL ==========
std::wstring TranslateToSQL() {
    OutputDebugString(L"TranslateToSQL: НАЧАЛО\n");

    std::wstring sql;

    static bool isTranslating = false;
    if (isTranslating) {
        OutputDebugString(L"TranslateToSQL: РЕКУРСИЯ! Выход\n");
        return L"";
    }
    isTranslating = true;

    try {
        VisualNode* startNode = nullptr;
        for (auto& node : g_visualNodes) {
            if (node.command == L"ВЫБРАТЬ*") {
                startNode = &node;
                break;
            }
        }

        if (!startNode) {
            AddLogMessage(LogLevel::LOG_ERROR, L"❌ Не найден блок ВЫБРАТЬ*", -1, -1);
            isTranslating = false;
            return L"";
        }

        // ========== 1. СОБИРАЕМ МОДИФИКАТОРЫ (в отдельном проходе) ==========
        bool hasFirst = false;
        bool hasLast = false;
        bool hasDistinct = false;
        int limitValue = 0;

        // Проходим по всем соединениям от START
        for (const auto& conn : g_nodeConnections) {
            if (conn.sourceNodeId == startNode->id) {
                for (const auto& node : g_visualNodes) {
                    if (node.id == conn.targetNodeId) {
                        std::wstring cmd = node.command;

                        if (cmd == L"РАЗЛИЧНЫЕ") {
                            hasDistinct = true;
                            OutputDebugString(L"  ✅ Найден модификатор РАЗЛИЧНЫЕ\n");
                        }
                        else if (cmd == L"ПЕРВЫЕ") {
                            hasFirst = true;
                            OutputDebugString(L"  ✅ Найден модификатор ПЕРВЫЕ\n");

                            // Ищем число, подключенное к ПЕРВЫЕ
                            for (const auto& conn2 : g_nodeConnections) {
                                if (conn2.sourceNodeId == node.id) {
                                    for (const auto& numNode : g_visualNodes) {
                                        if (numNode.id == conn2.targetNodeId) {
                                            std::wstring numText = numNode.text.empty() ? numNode.command : numNode.text;
                                            limitValue = _wtoi(numText.c_str());
                                            OutputDebugString((L"  ✅ Число для ПЕРВЫЕ: " + std::to_wstring(limitValue) + L"\n").c_str());
                                            break;
                                        }
                                    }
                                    break;
                                }
                            }
                        }
                        else if (cmd == L"ПОСЛЕДНИЕ") {
                            hasLast = true;
                            OutputDebugString(L"  ✅ Найден модификатор ПОСЛЕДНИЕ\n");

                            // Ищем число, подключенное к ПОСЛЕДНИЕ
                            for (const auto& conn2 : g_nodeConnections) {
                                if (conn2.sourceNodeId == node.id) {
                                    for (const auto& numNode : g_visualNodes) {
                                        if (numNode.id == conn2.targetNodeId) {
                                            std::wstring numText = numNode.text.empty() ? numNode.command : numNode.text;
                                            limitValue = _wtoi(numText.c_str());
                                            OutputDebugString((L"  ✅ Число для ПОСЛЕДНИЕ: " + std::to_wstring(limitValue) + L"\n").c_str());
                                            break;
                                        }
                                    }
                                    break;
                                }
                            }
                        }
                    }
                }
            }
        }

        // Запоминаем ID модификаторов, чтобы пропустить их при сборе полей
        std::set<int> skipNodeIds;
        for (const auto& node : g_visualNodes) {
            if (node.command == L"ПЕРВЫЕ" || node.command == L"ПОСЛЕДНИЕ" || node.command == L"РАЗЛИЧНЫЕ") {
                skipNodeIds.insert(node.id);
                OutputDebugString((L"  Пропускаем модификатор ID=" + std::to_wstring(node.id) + L"\n").c_str());
            }
        }

        // ========== 2. СОБИРАЕМ ПОЛЯ (пропуская модификаторы и числа) ==========
        std::vector<std::wstring> selectFields;
        std::set<int> visitedNodes;

        // Функция для проверки, является ли блок числовым
        auto isNumberBlock = [](const VisualNode& node) -> bool {
            // Проверяем команду
            if (node.command == L"ЧИСЛО") return true;

            // Проверяем текст
            if (!node.text.empty()) {
                bool allDigits = true;
                for (wchar_t c : node.text) {
                    if (!iswdigit(c)) { allDigits = false; break; }
                }
                if (allDigits) return true;
            }

            // Проверяем command
            if (!node.command.empty()) {
                bool allDigits = true;
                for (wchar_t c : node.command) {
                    if (!iswdigit(c)) { allDigits = false; break; }
                }
                if (allDigits) return true;
            }

            return false;
            };

        std::function<void(int)> collectFields = [&](int nodeId) {
            if (visitedNodes.count(nodeId)) return;
            visitedNodes.insert(nodeId);

            for (const auto& conn : g_nodeConnections) {
                if (conn.sourceNodeId == nodeId) {
                    for (const auto& node : g_visualNodes) {
                        if (node.id == conn.targetNodeId) {
                            // Пропускаем модификаторы
                            if (skipNodeIds.count(node.id)) {
                                collectFields(node.id);
                                continue;
                            }

                            // ← НОВАЯ ПРОВЕРКА: пропускаем числовые блоки
                            if (isNumberBlock(node)) {
                                OutputDebugString(L"  ⏭️ Пропускаем числовой блок, не добавляем в SELECT\n");
                                collectFields(node.id);  // идём дальше по цепочке
                                continue;  // НЕ добавляем в selectFields!
                            }

                            if (node.command == L"ИЗ") return;
                            if (node.command == L"END") continue;

                            std::wstring text = node.command.empty() ? node.text : node.command;
                            if (node.command == L"Кастом Блок") {
                                text = node.customText.empty() ? node.text : node.customText;
                            }

                            auto translateField = [](const std::wstring& russianField) -> std::wstring {
                                if (russianField.find(L"Код") != std::wstring::npos) return L"ID";
                                if (russianField.find(L"Наименование") != std::wstring::npos) return L"Name";
                                if (russianField.find(L"Отдел") != std::wstring::npos) return L"Department";
                                if (russianField.find(L"Оклад") != std::wstring::npos) return L"Salary";
                                return russianField;
                                };

                            selectFields.push_back(translateField(text));
                            collectFields(node.id);
                        }
                    }
                }
            }
            };

        collectFields(startNode->id);

        collectFields(startNode->id);

        // ========== 3. СБОР FROM, WHERE, ORDER BY ==========
        std::wstring fromTable;
        std::wstring whereCondition;
        std::wstring orderBy;
        bool hasFrom = false;

        visitedNodes.clear();
        std::function<void(int)> processRest = [&](int nodeId) {
            if (visitedNodes.count(nodeId)) return;
            visitedNodes.insert(nodeId);

            for (const auto& conn : g_nodeConnections) {
                if (conn.sourceNodeId == nodeId) {
                    for (const auto& node : g_visualNodes) {
                        if (node.id == conn.targetNodeId) {
                            if (skipNodeIds.count(node.id)) {
                                processRest(node.id);
                                continue;
                            }
                            if (node.command == L"END") continue;

                            if (node.command == L"ИЗ") {
                                hasFrom = true;
                                for (const auto& nextConn : g_nodeConnections) {
                                    if (nextConn.sourceNodeId == node.id) {
                                        for (const auto& tableNode : g_visualNodes) {
                                            if (tableNode.id == nextConn.targetNodeId) {
                                                if (tableNode.command.find(L"Сотрудники") != std::wstring::npos ||
                                                    tableNode.command == L"Employees") {
                                                    fromTable = L"Employees";
                                                }
                                                break;
                                            }
                                        }
                                        break;
                                    }
                                }
                                processRest(node.id);
                                continue;
                            }

                            if (node.command == L"ГДЕ") {
                                std::wstring condition;
                                for (const auto& nextConn : g_nodeConnections) {
                                    if (nextConn.sourceNodeId == node.id) {
                                        for (const auto& condNode : g_visualNodes) {
                                            if (condNode.id == nextConn.targetNodeId) {
                                                std::wstring txt = condNode.command.empty() ? condNode.text : condNode.command;
                                                if (condNode.command == L"Кастом Блок") {
                                                    txt = condNode.customText.empty() ? condNode.text : condNode.customText;
                                                }
                                                condition += txt + L" ";
                                            }
                                        }
                                    }
                                }
                                if (!condition.empty()) {
                                    if (condition.back() == L' ') condition.pop_back();
                                    whereCondition = condition;
                                }
                                processRest(node.id);
                                continue;
                            }

                            // Обработка СОРТИРОВАТЬ ПО ВОЗР (ASC)
                            if (node.command == L"СОРТИРОВАТЬ ПО ВОЗР") {
                                for (const auto& nextConn : g_nodeConnections) {
                                    if (nextConn.sourceNodeId == node.id) {
                                        for (const auto& sortNode : g_visualNodes) {
                                            if (sortNode.id == nextConn.targetNodeId) {
                                                std::wstring field = sortNode.command;
                                                if (field.find(L"Справочник.Сотрудники.") == 0) {
                                                    field = field.substr(22);
                                                }
                                                if (field == L"Код") field = L"ID";
                                                else if (field == L"Наименование") field = L"Name";
                                                else if (field == L"Отдел") field = L"Department";
                                                else if (field == L"Оклад") field = L"Salary";

                                                orderBy = L"ORDER BY " + field + L" ASC";
                                                break;
                                            }
                                        }
                                        break;
                                    }
                                }
                                processRest(node.id);
                                continue;
                            }

                            // Обработка СОРТИРОВАТЬ ПО УБЫВ (DESC)
                            if (node.command == L"СОРТИРОВАТЬ ПО УБЫВ") {
                                for (const auto& nextConn : g_nodeConnections) {
                                    if (nextConn.sourceNodeId == node.id) {
                                        for (const auto& sortNode : g_visualNodes) {
                                            if (sortNode.id == nextConn.targetNodeId) {
                                                std::wstring field = sortNode.command;
                                                if (field.find(L"Справочник.Сотрудники.") == 0) {
                                                    field = field.substr(22);
                                                }
                                                if (field == L"Код") field = L"ID";
                                                else if (field == L"Наименование") field = L"Name";
                                                else if (field == L"Отдел") field = L"Department";
                                                else if (field == L"Оклад") field = L"Salary";

                                                orderBy = L"ORDER BY " + field + L" DESC";
                                                break;
                                            }
                                        }
                                        break;
                                    }
                                }
                                processRest(node.id);
                                continue;
                            }

                            // Обычная сортировка
                            if (node.command == L"СОРТИРОВАТЬ ПО") {
                                for (const auto& nextConn : g_nodeConnections) {
                                    if (nextConn.sourceNodeId == node.id) {
                                        for (const auto& sortNode : g_visualNodes) {
                                            if (sortNode.id == nextConn.targetNodeId) {
                                                std::wstring field = sortNode.command;
                                                if (field.find(L"Справочник.Сотрудники.") == 0) {
                                                    field = field.substr(22);
                                                }
                                                if (field == L"Код") field = L"ID";
                                                else if (field == L"Наименование") field = L"Name";
                                                else if (field == L"Отдел") field = L"Department";
                                                else if (field == L"Оклад") field = L"Salary";

                                                orderBy = L"ORDER BY " + field;
                                                break;
                                            }
                                        }
                                        break;
                                    }
                                }
                                processRest(node.id);
                                continue;
                            }

                            processRest(node.id);
                        }
                    }
                }
            }
            };

        processRest(startNode->id);

        // ========== 4. ФОРМИРУЕМ SQL ==========
        sql = L"SELECT ";

        if (hasDistinct) {
            sql += L"DISTINCT ";
        }

        // НЕ ДОБАВЛЯЙТЕ TOP/ПЕРВЫЕ В SELECT!
        if (selectFields.empty()) {
            sql += L"*";
        }
        else {
            for (size_t i = 0; i < selectFields.size(); ++i) {
                if (i > 0) sql += L", ";
                sql += selectFields[i];
            }
        }
        sql += L"\r\n";

        // FROM
        if (fromTable.empty()) {
            AddLogMessage(LogLevel::LOG_ERROR, L"❌ Не указана таблица!", -1, -1);
            isTranslating = false;
            return L"";
        }
        sql += L"FROM " + fromTable + L"\r\n";

        // WHERE
        if (!whereCondition.empty()) {
            sql += L"WHERE " + whereCondition + L"\r\n";
        }

        // ORDER BY (ДО LIMIT!)
        if (!orderBy.empty()) {
            sql += orderBy + L"\r\n";
        }

        // LIMIT - ТОЛЬКО В КОНЦЕ! (для SQLite)
        if ((hasFirst || hasLast) && limitValue > 0) {
            sql += L"LIMIT " + std::to_wstring(limitValue) + L"\r\n";
        }

        sql += L";";

        OutputDebugString(L"TranslateToSQL: запрос сгенерирован:\n");
        OutputDebugString(sql.c_str());
        OutputDebugString(L"\n");

        AddLogMessage(LogLevel::LOG_INFO, L"✅ SQL запрос сгенерирован", -1, -1);
        AddLogMessage(LogLevel::LOG_INFO, sql, -1, -1);
    }
    catch (const std::exception& e) {
        OutputDebugString(L"TranslateToSQL: ИСКЛЮЧЕНИЕ!\n");
        isTranslating = false;
        return L"";
    }

    isTranslating = false;
    return sql;
}



std::wstring GetOriginal1CQuery() {
    std::wstring query;

    OutputDebugString(L"=== GetOriginal1CQuery START ===\n");

    // Находим блок ВЫБРАТЬ*
    VisualNode* startNode = nullptr;
    for (auto& node : g_visualNodes) {
        if (node.command == L"ВЫБРАТЬ*") {
            startNode = &node;
            break;
        }
    }

    if (!startNode) {
        OutputDebugString(L"GetOriginal1CQuery: startNode НЕ НАЙДЕН!\n");
        return L"";
    }

    // ========== 1. СОБИРАЕМ МОДИФИКАТОРЫ ==========
    std::wstring modifierText;
    std::wstring distinctText;
    std::set<int> skipNodeIds;  // ← ТОЛЬКО ЭТО ДОБАВИТЬ

    for (const auto& conn : g_nodeConnections) {
        if (conn.sourceNodeId == startNode->id) {
            for (const auto& node : g_visualNodes) {
                if (node.id == conn.targetNodeId) {
                    std::wstring cmd = node.command;

                    if (cmd == L"РАЗЛИЧНЫЕ") {
                        distinctText = L"РАЗЛИЧНЫЕ";
                        skipNodeIds.insert(node.id);
                    }
                    else if (cmd == L"ПЕРВЫЕ") {
                        modifierText = L"ПЕРВЫЕ";
                        skipNodeIds.insert(node.id);

                        for (const auto& conn2 : g_nodeConnections) {
                            if (conn2.sourceNodeId == node.id) {
                                for (const auto& numNode : g_visualNodes) {
                                    if (numNode.id == conn2.targetNodeId) {
                                        std::wstring numText = numNode.text.empty() ? numNode.command : numNode.text;
                                        bool isNumber = true;
                                        for (wchar_t c : numText) {
                                            if (!iswdigit(c)) {
                                                isNumber = false;
                                                break;
                                            }
                                        }
                                        if (isNumber && !numText.empty()) {
                                            modifierText += L" " + numText;
                                            skipNodeIds.insert(numNode.id);  // ← ЗАПОМИНАЕМ ЧИСЛОВОЙ БЛОК
                                        }
                                        break;
                                    }
                                }
                                break;
                            }
                        }
                    }
                    else if (cmd == L"ПОСЛЕДНИЕ") {
                        modifierText = L"ПОСЛЕДНИЕ";
                        skipNodeIds.insert(node.id);

                        for (const auto& conn2 : g_nodeConnections) {
                            if (conn2.sourceNodeId == node.id) {
                                for (const auto& numNode : g_visualNodes) {
                                    if (numNode.id == conn2.targetNodeId) {
                                        std::wstring numText = numNode.text.empty() ? numNode.command : numNode.text;
                                        bool isNumber = true;
                                        for (wchar_t c : numText) {
                                            if (!iswdigit(c)) {
                                                isNumber = false;
                                                break;
                                            }
                                        }
                                        if (isNumber && !numText.empty()) {
                                            modifierText += L" " + numText;
                                            skipNodeIds.insert(numNode.id);  // ← ЗАПОМИНАЕМ ЧИСЛОВОЙ БЛОК
                                        }
                                        break;
                                    }
                                }
                                break;
                            }
                        }
                    }
                }
            }
        }
    }

    // ========== 2. ВЫБРАТЬ С МОДИФИКАТОРАМИ ==========
    query += L"ВЫБРАТЬ";
    if (!distinctText.empty()) query += L" " + distinctText;
    if (!modifierText.empty()) query += L" " + modifierText;
    query += L"\r\n";

    // ========== 3. СОБИРАЕМ ПОЛЯ (ПРОПУСКАЯ skipNodeIds) ==========
    std::vector<std::wstring> selectFields;
    std::set<int> visitedNodes;

    std::function<void(int)> collectFields = [&](int nodeId) {
        if (visitedNodes.count(nodeId)) return;
        visitedNodes.insert(nodeId);

        for (const auto& conn : g_nodeConnections) {
            if (conn.sourceNodeId == nodeId) {
                for (const auto& node : g_visualNodes) {
                    if (node.id == conn.targetNodeId) {
                        // ← ПРОПУСКАЕМ БЛОКИ ИЗ skipNodeIds
                        if (skipNodeIds.count(node.id)) {
                            collectFields(node.id);
                            continue;
                        }

                        if (node.command == L"ИЗ") return;
                        if (node.command == L"END") continue;

                        std::wstring fieldName = node.text.empty() ? node.command : node.text;
                        if (fieldName.find(L"Справочник.Сотрудники.") == 0) {
                            fieldName = fieldName.substr(22);
                        }

                        if (!fieldName.empty()) {
                            selectFields.push_back(fieldName);
                        }
                        collectFields(node.id);
                    }
                }
            }
        }
        };

    collectFields(startNode->id);

    if (selectFields.empty()) {
        query += L"    *\r\n";
    }
    else {
        for (size_t i = 0; i < selectFields.size(); ++i) {
            query += L"    " + selectFields[i];
            if (i < selectFields.size() - 1) query += L",\r\n";
            else query += L"\r\n";
        }
    }

    // ========== 4. ИЗ ==========
    VisualNode* fromNode = nullptr;
    for (auto& node : g_visualNodes) {
        if (node.command == L"ИЗ") {
            fromNode = &node;
            break;
        }
    }

    if (!fromNode) {
        query += L"ИЗ\r\n    -- НЕТ БЛОКА ИЗ --\r\n";
    }
    else {
        query += L"ИЗ\r\n";
        bool foundTable = false;
        for (const auto& conn : g_nodeConnections) {
            if (conn.sourceNodeId == fromNode->id) {
                for (const auto& node : g_visualNodes) {
                    if (node.id == conn.targetNodeId) {
                        if (node.command.find(L"Справочник.") == 0 ||
                            node.command == L"Employees" ||
                            node.command == L"Products" ||
                            node.command == L"Orders") {
                            std::wstring tableName = node.command;
                            if (tableName == L"Employees") tableName = L"Справочник.Сотрудники";
                            else if (tableName == L"Products") tableName = L"Справочник.Товары";
                            else if (tableName == L"Orders") tableName = L"Справочник.Заказы";
                            query += L"    " + tableName + L"\r\n";
                            foundTable = true;
                            break;
                        }
                    }
                }
                if (foundTable) break;
            }
        }
        if (!foundTable) query += L"    -- НЕТ ТАБЛИЦЫ --\r\n";
    }

    // ========== 5. ОБРАБОТКА ГДЕ (если есть) ==========
    VisualNode* whereNode = nullptr;
    for (auto& node : g_visualNodes) {
        if (node.command == L"ГДЕ") {
            whereNode = &node;
            break;
        }
    }

    if (whereNode) {
        // Проверяем, есть ли подключения к ГДЕ
        bool hasConnections = false;
        for (const auto& conn : g_nodeConnections) {
            if (conn.sourceNodeId == whereNode->id) {
                hasConnections = true;
                break;
            }
        }

        if (hasConnections) {
            query += L"ГДЕ\r\n";

            std::wstring condition;
            std::set<int> visitedWhereNodes;

            std::function<void(int)> collectCondition = [&](int nodeId) {
                if (visitedWhereNodes.count(nodeId)) return;
                visitedWhereNodes.insert(nodeId);

                for (const auto& conn : g_nodeConnections) {
                    if (conn.sourceNodeId == nodeId) {
                        for (const auto& n : g_visualNodes) {
                            if (n.id == conn.targetNodeId && n.command != L"END") {
                                std::wstring txt = n.command.empty() ? n.text : n.command;

                                // Преобразуем операторы
                                if (txt == L"==") txt = L"=";
                                else if (txt == L"!=") txt = L"<>";
                                else if (txt == L"И") txt = L"И";
                                else if (txt == L"ИЛИ") txt = L"ИЛИ";

                                condition += txt + L" ";
                                collectCondition(n.id);
                            }
                        }
                    }
                }
                };

            collectCondition(whereNode->id);

            if (!condition.empty()) {
                if (condition.back() == L' ') condition.pop_back();
                query += L"    " + condition + L"\r\n";
            }
        }
    }

    // ========== 6. ОБРАБОТКА СОРТИРОВКА ПО (если есть) ==========
    // ========== 6. ОБРАБОТКА СОРТИРОВКИ ==========
// Ищем ЛЮБОЙ блок сортировки
    VisualNode* orderNode = nullptr;
    for (auto& node : g_visualNodes) {
        if (node.command == L"СОРТИРОВАТЬ ПО" ||
            node.command == L"УПОРЯДОЧИТЬ ПО ВОЗРАСТ" ||   // ← ДОБАВИТЬ
            node.command == L"УПОРЯДОЧИТЬ ПО УБЫВ") {      // ← ДОБАВИТЬ
            orderNode = &node;
            break;
        }
    }

    if (orderNode) {
        bool hasConnections = false;
        for (const auto& conn : g_nodeConnections) {
            if (conn.sourceNodeId == orderNode->id) {
                hasConnections = true;
                break;
            }
        }

        if (hasConnections) {
            // Определяем тип сортировки и пишем правильное ключевое слово
            if (orderNode->command == L"СОРТИРОВАТЬ ПО ВОЗР") {
                query += L"УПОРЯДОЧИТЬ ПО\r\n";
            }
            else if (orderNode->command == L"СОРТИРОВАТЬ ПО УБЫВ") {
                query += L"УПОРЯДОЧИТЬ ПО УБЫВ\r\n";
            }
            else {
                query += L"СОРТИРОВАТЬ ПО\r\n";
            }

            // Собираем поле, по которому сортируем
            for (const auto& conn : g_nodeConnections) {
                if (conn.sourceNodeId == orderNode->id) {
                    for (const auto& sortNode : g_visualNodes) {
                        if (sortNode.id == conn.targetNodeId) {
                            std::wstring field = sortNode.command;
                            // Очищаем поле от префиксов
                            if (field.find(L"Справочник.Сотрудники.") == 0) {
                                field = field.substr(22);
                            }
                            query += L"    " + field + L"\r\n";
                            break;
                        }
                    }
                    break;
                }
            }
        }
    }

    // ========== 7. ОБРАБОТКА ОГРАНИЧИТЬ (если есть и нет модификатора ПЕРВЫЕ/ПОСЛЕДНИЕ) ==========
    // Если уже есть модификатор ПЕРВЫЕ/ПОСЛЕДНИЕ, то ОГРАНИЧИТЬ не добавляем (дублирование)
    if (modifierText.empty()) {
        VisualNode* limitNode = nullptr;
        for (auto& node : g_visualNodes) {
            if (node.command == L"ОГРАНИЧИТЬ") {
                limitNode = &node;
                break;
            }
        }

        if (limitNode) {
            bool hasConnections = false;
            for (const auto& conn : g_nodeConnections) {
                if (conn.sourceNodeId == limitNode->id) {
                    hasConnections = true;
                    break;
                }
            }

            if (hasConnections) {
                for (const auto& conn : g_nodeConnections) {
                    if (conn.sourceNodeId == limitNode->id) {
                        for (const auto& limitValueNode : g_visualNodes) {
                            if (limitValueNode.id == conn.targetNodeId) {
                                std::wstring limitValue = limitValueNode.text;
                                if (!limitValue.empty()) {
                                    query += L"ОГРАНИЧИТЬ " + limitValue + L"\r\n";
                                }
                                break;
                            }
                        }
                        break;
                    }
                }
            }
        }
    }

    OutputDebugString((L"GetOriginal1CQuery возвращает:\n" + query + L"\n").c_str());

    return query;
}












std::wstring GetShortFieldName(const std::wstring& fullName) {
    // Убираем префикс "Справочник.Сотрудники."
    size_t lastDot = fullName.find_last_of(L'.');
    std::wstring shortName = (lastDot != std::wstring::npos) ? fullName.substr(lastDot + 1) : fullName;

    // Если в эталоне "ID AS Код", а у нас "Код" — нужно сопоставить
    if (shortName == L"Код") return L"ID AS Код";
    if (shortName == L"Наименование") return L"Name AS Наименование";
    if (shortName == L"Отдел") return L"Department AS Отдел";
    if (shortName == L"Оклад") return L"Salary AS Оклад";

    return shortName;
}

// ========== СРАВНЕНИЕ С ЭТАЛОНОМ ==========

// Проверка структуры запроса (наличие лишних/отсутствующих команд)
bool ValidateQueryStructure(const std::vector<VisualNode>& nodes,
    int taskID, int complexityID) {

    // Получаем задачу из базы данных
    TaskData task = GetTaskByIDAndComplexity(taskID, complexityID);

    // Определяем, какие команды есть в визуальной схеме
    bool hasWhere = false;
    bool hasOrderBy = false;
    bool hasLimit = false;

    for (const auto& node : nodes) {
        if (node.command == L"ГДЕ") hasWhere = true;
        if (node.command == L"СОРТИРОВАТЬ ПО") hasOrderBy = true;
        if (node.command == L"ОГРАНИЧИТЬ") hasLimit = true;
    }

    // ========== ПРОВЕРКА ГДЕ ==========
    // Проверяем, есть ли в эталонном запросе секция WHERE
    bool whereRequiredInTask = false;

    // Ищем "ГДЕ" в эталонном запросе 1С
    if (!task.query1C.empty()) {
        std::wstring queryUpper = task.query1C;
        for (auto& c : queryUpper) c = towupper(c);
        whereRequiredInTask = (queryUpper.find(L"ГДЕ") != std::wstring::npos);
    }

    if (hasWhere && !whereRequiredInTask) {
        AddLogMessage(LogLevel::LOG_ERROR,
            L"❌ Ошибка: в запросе присутствует блок ГДЕ, но он не требуется для решения задачи!\n"
            L"   Удалите этот блок (выделите и нажмите R).",
            -1, -1);
        return false;
    }
    if (!hasWhere && whereRequiredInTask) {
        AddLogMessage(LogLevel::LOG_ERROR,
            L"❌ Ошибка: отсутствует блок ГДЕ, который требуется для решения задачи!\n"
            L"   Добавьте блок ГДЕ через правую кнопку мыши.",
            -1, -1);
        return false;
    }

    // ========== ПРОВЕРКА СОРТИРОВКИ ==========
    bool orderRequiredInTask = false;
    if (!task.query1C.empty()) {
        std::wstring queryUpper = task.query1C;
        for (auto& c : queryUpper) c = towupper(c);
        orderRequiredInTask = (queryUpper.find(L"СОРТИРОВАТЬ ПО") != std::wstring::npos ||
            queryUpper.find(L"УПОРЯДОЧИТЬ ПО") != std::wstring::npos);
    }

    if (hasOrderBy && !orderRequiredInTask) {
        AddLogMessage(LogLevel::LOG_ERROR,
            L"❌ Ошибка: в запросе присутствует блок СОРТИРОВАТЬ ПО, но он не требуется для решения задачи!\n"
            L"   Удалите этот блок (выделите и нажмите R).",
            -1, -1);
        return false;
    }

    // ========== ПРОВЕРКА ЛИМИТА ==========
    bool limitRequiredInTask = false;
    if (!task.query1C.empty()) {
        std::wstring queryUpper = task.query1C;
        for (auto& c : queryUpper) c = towupper(c);
        limitRequiredInTask = (queryUpper.find(L"ОГРАНИЧИТЬ") != std::wstring::npos);
    }

    if (hasLimit && !limitRequiredInTask) {
        AddLogMessage(LogLevel::LOG_ERROR,
            L"❌ Ошибка: в запросе присутствует блок ОГРАНИЧИТЬ, но он не требуется для решения задачи!\n"
            L"   Удалите этот блок (выделите и нажмите R).",
            -1, -1);
        return false;
    }

    return true;
}





int CompareWithReference(const std::vector<std::wstring>& userFields,
    const std::vector<std::wstring>& expectedFields) {
    if (expectedFields.empty()) return 100;

    // Убираем дубликаты
    std::set<std::wstring> uniqueUserFields;
    for (const auto& field : userFields) {
        uniqueUserFields.insert(GetShortFieldName(field));
    }

    // ⭐ НОВАЯ ПРОВЕРКА: если полей больше, чем нужно - штраф!
    if (uniqueUserFields.size() > expectedFields.size()) {
        // Считаем совпадения
        int matched = 0;
        for (const auto& userField : uniqueUserFields) {
            for (const auto& expField : expectedFields) {
                if (userField == expField) {
                    matched++;
                    break;
                }
            }
        }
        // Штраф: (совпадения / ожидаемые) * 100 - штраф за лишние поля
        int percent = (matched * 100) / expectedFields.size();
        // Штраф: минус 10% за каждое лишнее поле
        int extraCount = uniqueUserFields.size() - expectedFields.size();
        percent = percent - (extraCount * 10);
        return max(0, min(percent, 100));
    }

    int matched = 0;
    for (const auto& userField : uniqueUserFields) {
        for (const auto& expField : expectedFields) {
            if (userField == expField) {
                matched++;
                break;
            }
        }
    }

    int percent = (matched * 100) / expectedFields.size();
    return min(percent, 100);
}



// ========== ТРАНСЛЯЦИЯ В SQL ==========
// Вспомогательная функция для преобразования vector<wstring> в строку
std::wstring VectorToWstring(const std::vector<std::wstring>& vec) {
    std::wstring result;
    for (size_t i = 0; i < vec.size(); ++i) {
        if (i > 0) result += L", ";
        result += vec[i];
    }
    return result.empty() ? L"(пусто)" : result;
}

// Добавьте функцию проверки запроса
bool CheckQuery(const std::wstring& query, HWND hParentWnd) {
    if (query.empty()) {
        MessageBox(hParentWnd, L"Запрос пуст!", L"Ошибка", MB_ICONWARNING);
        return false;
    }

    // Преобразуем wstring в UTF-8 для SQLite
    std::string queryUtf8 = WstringToUtf8(query);

    sqlite3* db = nullptr;
    sqlite3_open("MainDataBase.db", &db);

    if (!db) {
        MessageBox(hParentWnd, L"Не удалось открыть базу данных", L"Ошибка", MB_ICONERROR);
        return false;
    }

    sqlite3_stmt* stmt = nullptr;
    int result = sqlite3_prepare_v2(db, queryUtf8.c_str(), -1, &stmt, nullptr);

    bool success = false;
    if (result == SQLITE_OK) {
        MessageBox(hParentWnd, L"Запрос синтаксически верен!", L"Успех", MB_ICONINFORMATION);
        success = true;

        // Выполняем запрос и показываем результат
        std::wstring resultText;
        int colCount = sqlite3_column_count(stmt);

        // Заголовки
        for (int i = 0; i < colCount; i++) {
            if (i > 0) resultText += L" | ";
            resultText += Utf8ToWstring(sqlite3_column_name(stmt, i));
        }
        resultText += L"\r\n";
        resultText += std::wstring(resultText.length(), L'-') + L"\r\n";

        // Данные
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            for (int i = 0; i < colCount; i++) {
                if (i > 0) resultText += L" | ";
                const void* text = sqlite3_column_text16(stmt, i);
                if (text) {
                    resultText += reinterpret_cast<const wchar_t*>(text);
                }
                else {
                    resultText += L"NULL";
                }
            }
            resultText += L"\r\n";
        }

        if (!resultText.empty()) {
            MessageBox(hParentWnd, resultText.c_str(), L"Результат запроса", MB_OK | MB_ICONINFORMATION);
        }
    }
    else {
        const char* errMsg = sqlite3_errmsg(db);
        std::wstring errorMsg = L"Ошибка запроса:\n" + Utf8ToWstring(errMsg);
        MessageBox(hParentWnd, errorMsg.c_str(), L"Ошибка", MB_ICONERROR);
    }

    sqlite3_finalize(stmt);
    sqlite3_close(db);

    return success;
}

// Функция для проверки, можно ли создать соединение (ДОБАВЬТЕ эту функцию)
// Функция для проверки, можно ли создать соединение (обновлённая)
bool CanConnect(const NodeConnection& connection) {
    // Находим исходный и целевой пины
    const NodePin* sourcePin = nullptr;
    const NodePin* targetPin = nullptr;
    VisualNode* sourceNodePtr = nullptr;
    VisualNode* targetNodePtr = nullptr;



    for (auto& node : g_visualNodes) {
        if (node.id == connection.sourceNodeId && connection.sourcePinIndex < node.pins.size()) {
            sourcePin = &node.pins[connection.sourcePinIndex];
            sourceNodePtr = &node;
        }
        if (node.id == connection.targetNodeId && connection.targetPinIndex < node.pins.size()) {
            targetPin = &node.pins[connection.targetPinIndex];
            targetNodePtr = &node;
        }
    }

    if (!sourcePin || !targetPin) return false;

    // Можно соединять только выход -> вход
    if (sourcePin->type != NodePin::Output || targetPin->type != NodePin::Input) {
        return false;
    }

    // Нельзя соединить блок с самим собой
    if (connection.sourceNodeId == connection.targetNodeId) return false;

    // ========== НОВАЯ ПРОВЕРКА: ЗАПРЕЩАЕМ ПОВТОРНОЕ ПОДКЛЮЧЕНИЕ ТОГО ЖЕ ПОЛЯ ==========
    // Если исходный блок - ВЫБРАТЬ*, проверяем, не подключено ли уже такое же поле
    if (sourceNodePtr && sourceNodePtr->command == L"ВЫБРАТЬ*") {
        for (const auto& existingConn : g_nodeConnections) {
            if (existingConn.sourceNodeId == connection.sourceNodeId) {
                for (const auto& existingNode : g_visualNodes) {
                    if (existingNode.id == existingConn.targetNodeId) {
                        // Если уже есть соединение к блоку с такой же командой (полем)
                        if (existingNode.command == targetNodePtr->command) {
                            OutputDebugString(L"❌ Запрещено: такое поле уже подключено к ВЫБРАТЬ*\n");
                            return false;
                        }
                    }
                }
            }
        }
    }

    // Проверяем, не существует ли уже такого соединения
    for (const auto& conn : g_nodeConnections) {
        if (conn.sourceNodeId == connection.sourceNodeId &&
            conn.sourcePinIndex == connection.sourcePinIndex &&
            conn.targetNodeId == connection.targetNodeId &&
            conn.targetPinIndex == connection.targetPinIndex) {
            return false;
        }
    }

    // Проверяем, не используется ли уже выходной пин
    for (const auto& conn : g_nodeConnections) {
        if (conn.sourceNodeId == connection.sourceNodeId &&
            conn.sourcePinIndex == connection.sourcePinIndex) {
            return false;
        }
    }

    // Проверяем, не используется ли уже входной пин
    for (const auto& conn : g_nodeConnections) {
        if (conn.targetNodeId == connection.targetNodeId &&
            conn.targetPinIndex == connection.targetPinIndex) {
            return false;
        }
    }
    // ДОБАВЬТЕ отладочный вывод
    OutputDebugString(L"=== CanConnect проверка ===\n");
    wchar_t debug[512];
    wsprintf(debug, L"Source: %d, Target: %d\n",
        connection.sourceNodeId, connection.targetNodeId);
    OutputDebugString(debug);

    return true;
}

// Добавьте эту функцию перед VisualQueryProc
void ShowCustomBlockEdit(HWND hWnd, VisualNode& node, POINT worldPos) {
    if (node.hEdit && IsWindow(node.hEdit)) {
        DestroyWindow(node.hEdit);
        node.hEdit = nullptr;
    }

    RECT scaledRect = {
        (LONG)(node.rect.left * g_zoom),
        (LONG)(node.rect.top * g_zoom),
        (LONG)(node.rect.right * g_zoom),
        (LONG)(node.rect.bottom * g_zoom)
    };

    RECT editRect = {
        scaledRect.left + (int)(10 * g_zoom),
        scaledRect.top + (int)(35 * g_zoom),
        scaledRect.right - (int)(10 * g_zoom),
        scaledRect.bottom - (int)(5 * g_zoom)
    };

    node.hEdit = CreateWindowEx(
        WS_EX_CLIENTEDGE,
        L"EDIT",
        node.customText.empty() ? L"Кастом Блок" : node.customText.c_str(),
        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
        editRect.left, editRect.top,
        editRect.right - editRect.left,
        editRect.bottom - editRect.top,
        hWnd, nullptr, hInstance, nullptr
    );

    SendMessage(node.hEdit, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
    SetFocus(node.hEdit);
    node.isEditing = true;
    SendMessage(node.hEdit, EM_SETSEL, 0, -1);

    InvalidateRect(hWnd, NULL, TRUE);
}

static DWORD lastClickTime = 0;
static POINT lastClickPos = { 0, 0 };
static bool waitingForDoubleClick = false;
static UINT_PTR doubleClickTimer = 0;

// ========== ФУНКЦИИ ДЛЯ РАБОТЫ С ЛОГАМИ ==========

// ========== ФУНКЦИИ ВАЛИДАЦИИ 1С ==========

// Проверка, является ли блок командой 1С
bool Is1CCommand(const std::wstring& command) {
    return (command == L"ВЫБРАТЬ" || command == L"ВЫБРАТЬ*" ||
        command == L"ИЗ" || command == L"ГДЕ" ||
        command == L"СОРТИРОВАТЬ ПО" || command == L"ОГРАНИЧИТЬ" ||
        command == L"ОБЪЕДИНИТЬ" || command == L"END");
}

// Проверка, является ли блок полем
bool IsField(const std::wstring& command) {
    // Проверяем как английские названия (для обратной совместимости)
    if (command.find(L"Справочник.") == 0) {
        return true;
    }
    if (command == L"ID" || command == L"Name" ||
        command == L"Department" || command == L"Salary") {
        return true;
    }
    // Проверяем полные 1С-имена
    if (command == L"Справочник.Сотрудники.Код" ||
        command == L"Справочник.Сотрудники.Наименование" ||
        command == L"Справочник.Сотрудники.Отдел" ||
        command == L"Справочник.Сотрудники.Оклад") {
        return true;
    }
    return false;
}













// Основная функция валидации 1С-синтаксиса 
static ValidationResult Validate1CQuery() {
    ValidationResult result;
    result.is1CValid = true;

    if (g_visualNodes.empty()) {
        AddLogMessage(LogLevel::LOG_ERROR, L"❌ Визуальный конструктор пуст", -1, -1);
        result.is1CValid = false;
        return result;
    }

    // Защита от слишком большого количества узлов
    if (g_visualNodes.size() > 200) {
        AddLogMessage(LogLevel::LOG_ERROR, L"❌ Слишком много блоков", -1, -1);
        result.is1CValid = false;
        return result;
    }

    // 1. Находим стартовый блок ВЫБРАТЬ*
    VisualNode* startNode = nullptr;
    VisualNode* endNode = nullptr;
    VisualNode* fromNode = nullptr;
    VisualNode* whereNode = nullptr;

    for (auto& node : g_visualNodes) {
        if (node.command == L"ВЫБРАТЬ*") startNode = &node;
        if (node.command == L"END") endNode = &node;
        if (node.command == L"ИЗ") fromNode = &node;
        if (node.command == L"ГДЕ") whereNode = &node;
    }

    // 2. Проверка наличия обязательных блоков
    if (!startNode) {
        AddLogMessage(LogLevel::LOG_ERROR, L"❌ Ошибка: отсутствует стартовый блок ВЫБРАТЬ*", -1, -1);
        result.is1CValid = false;
    }
    else {
        AddLogMessage(LogLevel::LOG_INFO, L"✅ Блок ВЫБРАТЬ* найден", startNode->id, -1);
    }

    if (!endNode) {
        AddLogMessage(LogLevel::LOG_ERROR, L"❌ Ошибка: отсутствует завершающий блок END", -1, -1);
        result.is1CValid = false;
    }
    else {
        AddLogMessage(LogLevel::LOG_INFO, L"✅ Блок END найден", endNode->id, -1);
    }

    if (!fromNode) {
        AddLogMessage(LogLevel::LOG_ERROR, L"❌ Ошибка: отсутствует блок ИЗ", -1, -1);
        result.is1CValid = false;
    }
    else {
        AddLogMessage(LogLevel::LOG_INFO, L"✅ Блок ИЗ найден", fromNode->id, -1);
    }

    // 3. Проверка соединений блока ВЫБРАТЬ*
    if (startNode) {
        bool hasOutputConnection = false;
        for (const auto& conn : g_nodeConnections) {
            if (conn.sourceNodeId == startNode->id) {
                hasOutputConnection = true;
                // Проверяем, что соединено с полем или командой
                for (const auto& targetNode : g_visualNodes) {
                    if (targetNode.id == conn.targetNodeId) {
                        if (IsField(targetNode.command)) {
                            AddLogMessage(LogLevel::LOG_INFO,
                                L"Поле '" + targetNode.command + L"' подключено к ВЫБРАТЬ*",
                                targetNode.id, -1);
                            result.userFields.push_back(targetNode.command);
                        }
                        else if (targetNode.command == L"ИЗ") {
                            AddLogMessage(LogLevel::LOG_INFO, L"ВЫБРАТЬ* → ИЗ", targetNode.id, -1);
                        }
                        else {
                            AddLogMessage(LogLevel::LOG_WARNING,
                                L"⚠️ К ВЫБРАТЬ* подключён нестандартный блок: " + targetNode.command,
                                targetNode.id, -1);
                        }
                    }
                }
            }
        }

        if (!hasOutputConnection && g_visualNodes.size() > 2) {
            AddLogMessage(LogLevel::LOG_WARNING,
                L"⚠️ Блок ВЫБРАТЬ* не имеет выходных соединений. Запрос будет пустым.",
                startNode->id, -1);
        }
    }

    // ========== ВСТАВЬТЕ НОВЫЙ КОД ЗДЕСЬ ==========
  // 3. Проверка соединений блока ВЫБРАТЬ* (РЕКУРСИВНАЯ ВЕРСИЯ)
    if (startNode) {
        // Рекурсивный сбор полей для валидации
        std::set<int> visitedNodes;

        std::function<void(int)> collectFieldsForValidation = [&](int nodeId) {
            if (visitedNodes.count(nodeId)) return;
            visitedNodes.insert(nodeId);

            for (const auto& conn : g_nodeConnections) {
                if (conn.sourceNodeId == nodeId) {
                    for (const auto& node : g_visualNodes) {
                        if (node.id == conn.targetNodeId) {
                            if (node.command == L"ИЗ") return;
                            if (node.command == L"END") continue;

                            if (IsField(node.command)) {
                                AddLogMessage(LogLevel::LOG_INFO,
                                    L"Поле '" + node.command + L"' подключено к ВЫБРАТЬ* (рекурсивно)",
                                    node.id, -1);
                                result.userFields.push_back(node.command);
                            }
                            collectFieldsForValidation(node.id);
                        }
                    }
                }
            }
            };

        collectFieldsForValidation(startNode->id);

        if (result.userFields.empty() && g_visualNodes.size() > 2) {
            AddLogMessage(LogLevel::LOG_WARNING,
                L"⚠️ Блок ВЫБРАТЬ* не имеет выходных соединений. Запрос будет пустым.",
                startNode->id, -1);
        }
    }

    // 4. Проверка блока ИЗ WM_COMMAND 
    if (fromNode) {
        bool hasInputConnection = false;
        bool hasOutputConnection = false;

        for (const auto& conn : g_nodeConnections) {
            if (conn.targetNodeId == fromNode->id) hasInputConnection = true;
            if (conn.sourceNodeId == fromNode->id) hasOutputConnection = true;
        }

        if (!hasInputConnection) {
            AddLogMessage(LogLevel::LOG_ERROR,
                L"❌ Блок ИЗ не имеет входного соединения (должен быть соединён с ВЫБРАТЬ*)",
                fromNode->id, -1);
            result.is1CValid = false;
        }

        if (!hasOutputConnection) {
            AddLogMessage(LogLevel::LOG_WARNING,
                L"⚠️ Блок ИЗ не имеет выходного соединения (куда передавать данные?)",
                fromNode->id, -1);
        }
        else {
            AddLogMessage(LogLevel::LOG_INFO, L"✅ Блок ИЗ имеет выходное соединение", fromNode->id, -1);
        }
    }

    // 5. Проверка блока ГДЕ (если есть) WM_DRAWITEM
    if (whereNode) {
        bool hasInputConnection = false;
        int conditionCount = 0;

        for (const auto& conn : g_nodeConnections) {
            if (conn.targetNodeId == whereNode->id) hasInputConnection = true;
            // Ищем условия, подключенные к ГДЕ
            if (conn.sourceNodeId == whereNode->id) {
                conditionCount++;
            }
        }

        if (!hasInputConnection) {
            AddLogMessage(LogLevel::LOG_WARNING,
                L"⚠️ Блок ГДЕ не имеет входного соединения (от ИЗ)",
                whereNode->id, -1);
        }

        if (conditionCount == 0) {
            AddLogMessage(LogLevel::LOG_WARNING,
                L"⚠️ Блок ГДЕ не содержит условий (подключите поля для фильтрации)",
                whereNode->id, -1);
        }
        else {
            AddLogMessage(LogLevel::LOG_INFO,
                L"✅ Блок ГДЕ содержит " + std::to_wstring(conditionCount) + L" условие(й)",
                whereNode->id, -1);
        }
    }

    // 6. Проверка, что END соединён
    if (endNode) {
        bool hasInputConnection = false;
        for (const auto& conn : g_nodeConnections) {
            if (conn.targetNodeId == endNode->id) {
                hasInputConnection = true;
                break;
            }
        }

        if (!hasInputConnection) {
            AddLogMessage(LogLevel::LOG_WARNING,
                L"⚠️ Блок END не имеет входного соединения (запрос не завершён)",
                endNode->id, -1);
        }
        else {
            AddLogMessage(LogLevel::LOG_INFO, L"✅ Блок END соединён", endNode->id, -1);
        }
    }

    // 7. Проверка на наличие полей в SELECT
    if (result.userFields.empty() && startNode) {
        AddLogMessage(LogLevel::LOG_WARNING,
            L"⚠️ В запросе не выбрано ни одного поля (будет SELECT *)",
            startNode->id, -1);
    }

    return result;
}


// Функция проверки, есть ли путь от startNode до endNode
bool HasPathToEnd(int startId, int endId) {
    if (startId == endId) return true;

    std::set<int> visited;
    std::function<bool(int)> dfs = [&](int nodeId) -> bool {
        if (nodeId == endId) return true;
        if (visited.count(nodeId)) return false;
        visited.insert(nodeId);

        for (const auto& conn : g_nodeConnections) {
            if (conn.sourceNodeId == nodeId) {
                if (dfs(conn.targetNodeId)) return true;
            }
        }
        return false;
        };

    return dfs(startId);
}

// Функция проверки, все ли блоки подключены в цепочку WM_DRAWITEM
// Функция проверки, все ли блоки подключены в цепочку
bool AreAllNodesConnectedInChain() {
    int startId = -1, endId = -1;

    for (const auto& node : g_visualNodes) {
        if (node.command == L"ВЫБРАТЬ*") startId = node.id;
        else if (node.command == L"END") endId = node.id;
    }

    if (startId == -1 || endId == -1) {
        OutputDebugString(L"❌ Нет START или END блока\n");
        return false;
    }

    bool hasPath = HasPathToEnd(startId, endId);

    wchar_t debug[256];
    wsprintf(debug, L"AreAllNodesConnectedInChain: hasPath=%d\n", hasPath);
    OutputDebugString(debug);

    return hasPath;
}
// Обновление состояния кнопки "Проверить"
// Обновление состояния кнопки "Проверить"
void UpdateCompileButtonState() {
    if (!hCenterButtonCompile) return;

    bool canCompile = AreAllNodesConnectedInChain();
    EnableWindow(hCenterButtonCompile, canCompile);

    // Перерисовываем кнопку
    InvalidateRect(hCenterButtonCompile, NULL, TRUE);
    UpdateWindow(hCenterButtonCompile);

    // ↓↓↓ ВОТ ЭТИ 4 СТРОКИ НАДО УБРАТЬ ИЛИ ЗАКОММЕНТИРОВАТЬ ↓↓↓
    // Перерисовываем родительское окно (чтобы обновить панель логов)
    // HWND hParent = GetParent(hCenterButtonCompile);
    // if (hParent) {
    //     InvalidateRect(hParent, NULL, TRUE);
    // }
}





// Процедура окна визуального конструктора
// Процедура окна визуального конструктора (исправленная) WM_KEYDOWN
LRESULT CALLBACK VisualQueryProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    static int customIndex = -1;  // ← ДОБАВЬТЕ ЭТУ СТРОКУ
    static HBRUSH hBackgroundBrush = nullptr;
    static bool isConnecting = false;
    static NodeConnection tempConnection;
    static POINT tempConnectionStart;
    static POINT tempConnectionEnd;
    static bool isDraggingNode = false;
    static VisualNode* draggedNode = nullptr;
    static POINT dragOffset;

    switch (msg) {
        // В WM_CREATE добавьте: WM_COMMAND 

    case WM_CREATE: {

        SetWindowLongPtr(hWnd, GWLP_USERDATA, (LONG_PTR)hInstance);

        hBackgroundBrush = CreateSolidBrush(RGB(35, 35, 40));
        SetClassLongPtr(hWnd, GCL_STYLE, GetClassLongPtr(hWnd, GCL_STYLE) | CS_HREDRAW | CS_VREDRAW);

        // Убираем WS_EX_LAYERED
        LONG_PTR exStyle = GetWindowLongPtr(hWnd, GWL_EXSTYLE);
        exStyle &= ~WS_EX_LAYERED;
        SetWindowLongPtr(hWnd, GWL_EXSTYLE, exStyle);

        // Убираем SetLayeredWindowAttributes
        // SetLayeredWindowAttributes(hWnd, 0, 255, LWA_ALPHA);

        // Включаем отслеживание выхода мыши WM_CTLCOLOREDIT GetWindowLongPtr WM_KEYDOWN WM_LBUTTONDOWN 
        TRACKMOUSEEVENT tme;
        tme.cbSize = sizeof(TRACKMOUSEEVENT);
        tme.dwFlags = TME_LEAVE;
        tme.hwndTrack = hWnd;
        TrackMouseEvent(&tme);

        // Устанавливаем фокус на окно для получения клавиш
        SetFocus(hWnd);
        SetWindowTextW(hWnd, L"Визуальный конструктор (выделите блок и нажмите R для удаления)");

        // НАХОДИМ ИНДЕКС КАСТОМНОГО БЛОКА
        for (int i = 0; i < (int)g_sqlCommands.size(); ++i) {
            if (g_sqlCommands[i] == L"Кастом Блок") {
                customIndex = i;
                OutputDebugString(L"✅ Найден индекс кастомного блока: ");
                wchar_t buf[32];
                wsprintf(buf, L"%d\n", customIndex);
                OutputDebugString(buf);
                break;
            }
        }


        return 0;
    }

    case WM_SETFOCUS:
        OutputDebugString(L"=== VisualQueryProc получил фокус ===\n");
        return 0;

    case WM_KILLFOCUS:
        OutputDebugString(L"=== VisualQueryProc потерял фокус ===\n");
        return 0;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);

        RECT rect;
        GetClientRect(hWnd, &rect);

        // Создаём буфер для двойной буферизации
        HDC hdcMem = CreateCompatibleDC(hdc);
        HBITMAP hbmMem = CreateCompatibleBitmap(hdc, rect.right, rect.bottom);
        HGDIOBJ hOldMem = SelectObject(hdcMem, hbmMem);

        // Рисуем в буфер
        FillRect(hdcMem, &rect, hBackgroundBrush);

        // Рисуем сетку
        HPEN hGridPen = CreatePen(PS_SOLID, 1, RGB(50, 50, 55));
        HGDIOBJ oldPen = SelectObject(hdcMem, hGridPen);

        int gridSize = 50;
        int startX = (g_canvasOffset.x % gridSize + gridSize) % gridSize;
        int startY = (g_canvasOffset.y % gridSize + gridSize) % gridSize;

        for (int x = startX; x < rect.right; x += gridSize) {
            MoveToEx(hdcMem, x, 0, NULL);
            LineTo(hdcMem, x, rect.bottom);
        }

        for (int y = startY; y < rect.bottom; y += gridSize) {
            MoveToEx(hdcMem, 0, y, NULL);
            LineTo(hdcMem, rect.right, y);
        }

        SelectObject(hdcMem, oldPen);
        DeleteObject(hGridPen);

        SaveDC(hdcMem);
        SetViewportOrgEx(hdcMem, g_canvasOffset.x, g_canvasOffset.y, NULL);

        // Рисуем соединения и ноды
        DrawConnections(hdcMem);

        if (isConnecting) {
            HPEN hTempPen = CreatePen(PS_DASH, 2, RGB(255, 200, 100));
            SelectObject(hdcMem, hTempPen);
            MoveToEx(hdcMem, tempConnectionStart.x, tempConnectionStart.y, NULL);
            LineTo(hdcMem, tempConnectionEnd.x, tempConnectionEnd.y);
            DeleteObject(hTempPen);
        }

        for (auto& node : g_visualNodes) {
            DrawNode(hdcMem, node);
        }

        RestoreDC(hdcMem, -1);

        // Копируем буфер на экран
        BitBlt(hdc, 0, 0, rect.right, rect.bottom, hdcMem, 0, 0, SRCCOPY);

        // Очищаем
        SelectObject(hdcMem, hOldMem);
        DeleteObject(hbmMem);
        DeleteDC(hdcMem);

        EndPaint(hWnd, &ps);
        return 0;
    }

    case WM_ERASEBKGND:
        return 1;  // подавляем стирание фона WM_COMMAND 

    case WM_LBUTTONDOWN: {
        POINT mousePos = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
        POINT worldPos = { mousePos.x - g_canvasOffset.x, mousePos.y - g_canvasOffset.y };

        // Стало:
        static ULONGLONG lastClickTime = 0;
        static POINT lastClickPos = { 0, 0 };
        ULONGLONG currentTime = GetTickCount64();

        bool isDoubleClick = (currentTime - lastClickTime < GetDoubleClickTime() &&
            abs(mousePos.x - lastClickPos.x) < GetSystemMetrics(SM_CXDOUBLECLK) &&
            abs(mousePos.y - lastClickPos.y) < GetSystemMetrics(SM_CYDOUBLECLK));

        if (isDoubleClick) {
            OutputDebugString(L"DOUBLE CLICK DETECTED!\n");

            // Двойной клик по кастом блоку для редактирования
            for (auto& node : g_visualNodes) {
                RECT scaledRect = {
                    (LONG)(node.rect.left * g_zoom),
                    (LONG)(node.rect.top * g_zoom),
                    (LONG)((node.rect.left + node.width) * g_zoom),
                    (LONG)((node.rect.top + node.height) * g_zoom)
                };

                if (node.command == L"Кастом Блок" && PtInRect(&scaledRect, worldPos)) {
                    if (node.hEdit && IsWindow(node.hEdit)) {
                        DestroyWindow(node.hEdit);
                        node.hEdit = nullptr;
                    }

                    RECT clientRect = {
                        (LONG)(node.rect.left * g_zoom) + g_canvasOffset.x,
                        (LONG)(node.rect.top * g_zoom) + g_canvasOffset.y,
                        (LONG)((node.rect.left + node.width) * g_zoom) + g_canvasOffset.x,
                        (LONG)((node.rect.top + node.height) * g_zoom) + g_canvasOffset.y
                    };

                    RECT editRect = {
                        clientRect.left + (int)(10 * g_zoom),
                        clientRect.top + (int)(35 * g_zoom),
                        clientRect.right - (int)(10 * g_zoom),
                        clientRect.bottom - (int)(5 * g_zoom)
                    };

                    

                    // В VisualQueryProc, при создании EDIT
                    HINSTANCE hInst = (HINSTANCE)GetWindowLongPtr(hWnd, GWLP_USERDATA);
                    if (!hInst) {
                        hInst = GetModuleHandle(NULL); // или ваш глобальный hInstance WM_COMMAND
                    }

                    node.hEdit = CreateWindowEx(
                        WS_EX_CLIENTEDGE,
                        L"EDIT",
                        node.customText.empty() ? L"Кастом Блок" : node.customText.c_str(),
                        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | ES_WANTRETURN,
                        editRect.left, editRect.top,
                        editRect.right - editRect.left,
                        editRect.bottom - editRect.top,
                        hWnd, nullptr, hInst, nullptr  // ← используем hInst
                    );

                    HFONT hFont = CreateFont(
                        (int)(12 * g_zoom), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                        DEFAULT_QUALITY, DEFAULT_PITCH, L"Arial"
                    );
                    SendMessage(node.hEdit, WM_SETFONT, (WPARAM)hFont, TRUE);
                    DeleteObject(hFont);

                    SetFocus(node.hEdit);
                    node.isEditing = true;
                    SendMessage(node.hEdit, EM_SETSEL, 0, -1);

                    InvalidateRect(hWnd, NULL, TRUE);
                    lastClickTime = 0;
                    return 0;
                }
            }

            // Удаление линии по двойному клику
            if (g_hoveredConnection != -1 && g_hoveredConnection < (int)g_nodeConnections.size()) {
                g_nodeConnections.erase(g_nodeConnections.begin() + g_hoveredConnection);
                g_hoveredConnection = -1;
                InvalidateRect(hWnd, NULL, TRUE);
                UpdateCompileButtonState();  // ← ДОБАВИТЬ ЭТУ СТРОКУ
                lastClickTime = 0;
                return 0;
            }

            lastClickTime = 0;
            return 0;
        }

        lastClickTime = currentTime;
        lastClickPos = mousePos;

        float invZoom = 1.0f / g_zoom;
        POINT originalPos = {
            (LONG)(worldPos.x * invZoom),
            (LONG)(worldPos.y * invZoom)
        };

        // ========== 1. ПРОВЕРЯЕМ ПИНЫ ========== WM_COMMAND 
        for (auto& node : g_visualNodes) {
            for (size_t i = 0; i < node.pins.size(); ++i) {
                RECT scaledPinRect = {
                    (LONG)(node.pins[i].rect.left * g_zoom),
                    (LONG)(node.pins[i].rect.top * g_zoom),
                    (LONG)(node.pins[i].rect.right * g_zoom),
                    (LONG)(node.pins[i].rect.bottom * g_zoom)
                };
                if (node.pins[i].type == NodePin::Output && PtInRect(&scaledPinRect, worldPos)) {
                    OutputDebugString(L"ПИН НАЙДЕН! Начинаем соединение...\n");
                    isConnecting = true;
                    tempConnection.sourceNodeId = node.id;
                    tempConnection.sourcePinIndex = i;
                    tempConnectionStart = worldPos;
                    tempConnectionEnd = worldPos;
                    SetCapture(hWnd);
                    return 0;
                }
            }
        }

        // ========== 2. ПРОВЕРЯЕМ ПЕРЕТАСКИВАНИЕ НОДОВ ==========
        for (auto& node : g_visualNodes) {
            RECT scaledRect = {
                (LONG)(node.rect.left * g_zoom),
                (LONG)(node.rect.top * g_zoom),
                (LONG)((node.rect.left + node.width) * g_zoom),
                (LONG)((node.rect.top + node.height) * g_zoom)
            };

            if (PtInRect(&scaledRect, worldPos)) {
                for (auto& n : g_visualNodes) {
                    n.isSelected = false;
                }
                node.isSelected = true;
                SetFocus(hWnd);
                isDraggingNode = true;
                draggedNode = &node;
                dragOffset.x = originalPos.x - node.rect.left;
                dragOffset.y = originalPos.y - node.rect.top;
                SetCapture(hWnd);
                InvalidateRect(hWnd, NULL, TRUE);
                return 0;
            }
        }

        // Снимаем выделение
        for (auto& node : g_visualNodes) {
            node.isSelected = false;
        }

        // ========== 3. ПЕРЕТАСКИВАНИЕ КАНВАСА ==========
        g_isDraggingCanvas = true;
        SetFocus(hWnd);
        g_lastMousePos = mousePos;
        SetCapture(hWnd);
        InvalidateRect(hWnd, NULL, TRUE);
        return 0;
    }



case WM_MOUSEMOVE: {
    POINT mousePos = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
    POINT worldPos = { mousePos.x - g_canvasOffset.x, mousePos.y - g_canvasOffset.y };

    // ========== ПОДСВЕТКА ЛИНИЙ ==========
    int newHovered = -1;
    float minDist = 9999.0f;

    for (size_t i = 0; i < g_nodeConnections.size(); ++i) {
        float dist;
        if (IsPointOnLine(g_nodeConnections[i], worldPos, dist)) {
            if (dist < minDist) {
                minDist = dist;
                newHovered = (int)i;
            }
        }
    }

    if (g_hoveredConnection != newHovered) {
        g_hoveredConnection = newHovered;
        InvalidateRect(hWnd, NULL, TRUE);
    }

    // Меняем курсор при наведении на линию
    if (g_hoveredConnection != -1) {
        SetCursor(LoadCursor(NULL, IDC_HAND));
    }

    // ========== ПЕРЕТАСКИВАНИЕ НОДА ==========
    if (isDraggingNode && draggedNode) {
        float invZoom = 1.0f / g_zoom;
        POINT originalPos = {
            (LONG)(worldPos.x * invZoom),
            (LONG)(worldPos.y * invZoom)
        };

        draggedNode->rect.left = originalPos.x - dragOffset.x;
        draggedNode->rect.top = originalPos.y - dragOffset.y;
        SyncNodeRect(*draggedNode);

        InvalidateRect(hWnd, NULL, TRUE);
    }
    // ========== ПЕРЕТАСКИВАНИЕ КАНВАСА ==========
    else if (g_isDraggingCanvas) {
        g_canvasOffset.x += mousePos.x - g_lastMousePos.x;
        g_canvasOffset.y += mousePos.y - g_lastMousePos.y;
        g_lastMousePos = mousePos;

        // Обновляем позиции всех полей редактирования
        for (auto& node : g_visualNodes) {
            if (node.hEdit && IsWindow(node.hEdit) && node.isEditing) {
                RECT clientRect = {
                    (LONG)(node.rect.left * g_zoom) + g_canvasOffset.x,
                    (LONG)(node.rect.top * g_zoom) + g_canvasOffset.y,
                    (LONG)((node.rect.left + node.width) * g_zoom) + g_canvasOffset.x,
                    (LONG)((node.rect.top + node.height) * g_zoom) + g_canvasOffset.y
                };

                int blockWidth = clientRect.right - clientRect.left;
                int blockHeight = clientRect.bottom - clientRect.top;
                int editWidth = blockWidth - 10;
                int editHeight = blockHeight - 10;

                SetWindowPos(node.hEdit, NULL,
                    clientRect.left + (blockWidth - editWidth) / 2,
                    clientRect.top + (blockHeight - editHeight) / 2,
                    editWidth, editHeight,
                    SWP_NOZORDER | SWP_NOACTIVATE);
            }
        }

        InvalidateRect(hWnd, NULL, TRUE);
    }
    // ========== СОЗДАНИЕ СОЕДИНЕНИЯ ==========
    else if (isConnecting) {
        tempConnectionEnd = { mousePos.x - g_canvasOffset.x, mousePos.y - g_canvasOffset.y };
        InvalidateRect(hWnd, NULL, TRUE);
    }

    static int lastHoveredNode = -1;
    int currentHoveredNode = -1;

    for (const auto& node : g_visualNodes) {
        RECT scaledRect = {
            (LONG)(node.rect.left * g_zoom),
            (LONG)(node.rect.top * g_zoom),
            (LONG)((node.rect.left + node.width) * g_zoom),
            (LONG)((node.rect.top + node.height) * g_zoom)
        };

        if (PtInRect(&scaledRect, worldPos)) {
            currentHoveredNode = node.id;
            break;
        }
    }

    // Если наведение изменилось
    if (currentHoveredNode != lastHoveredNode) {
        lastHoveredNode = currentHoveredNode;

        // Ищем ошибки, связанные с этим блоком
        std::wstring tooltipText;
        for (const auto& log : g_currentLogs) {
            if (log.nodeId == currentHoveredNode) {
                if (!tooltipText.empty()) tooltipText += L"\n";
                tooltipText += log.text;
            }
        }

        if (!tooltipText.empty()) {
            // Создаём тултип
            TOOLINFO ti = { 0 };
            ti.cbSize = sizeof(TOOLINFO);
            ti.uFlags = TTF_IDISHWND | TTF_SUBCLASS;
            ti.hwnd = hWnd;
            ti.uId = (UINT_PTR)hWnd;
            ti.lpszText = (LPWSTR)tooltipText.c_str();

            // Упрощённо: показываем MessageBox на секунду (для теста)
            // В реальном коде используйте TOOLTIP
        }
    }

    return 0;
}
   



     case WM_MOUSELEAVE: {
        if (g_hoveredConnection != -1) {
            g_hoveredConnection = -1;
            InvalidateRect(hWnd, NULL, TRUE);
        }
        break;
    }

                      

     case WM_LBUTTONUP: {
         if (isDraggingNode) {
             isDraggingNode = false;
             draggedNode = nullptr;
         }

         if (isConnecting) {
             POINT mousePos = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
             POINT worldPos = { mousePos.x - g_canvasOffset.x, mousePos.y - g_canvasOffset.y };

             // Ищем входной пин для соединения
             for (auto& node : g_visualNodes) {
                 for (size_t i = 0; i < node.pins.size(); ++i) {
                     RECT scaledPinRect = {
                         (LONG)(node.pins[i].rect.left * g_zoom),
                         (LONG)(node.pins[i].rect.top * g_zoom),
                         (LONG)(node.pins[i].rect.right * g_zoom),
                         (LONG)(node.pins[i].rect.bottom * g_zoom)
                     };
                     if (node.pins[i].type == NodePin::Input && PtInRect(&scaledPinRect, worldPos)) {
                         NodeConnection newConn;
                         newConn.sourceNodeId = tempConnection.sourceNodeId;
                         newConn.sourcePinIndex = tempConnection.sourcePinIndex;
                         newConn.targetNodeId = node.id;
                         newConn.targetPinIndex = i;

                         if (CanConnect(newConn)) {
                             newConn.id = g_nextNodeId++;
                             g_nodeConnections.push_back(newConn);
                             UpdateCompileButtonState();
                         }
                         break;
                     }
                 }
             }

             isConnecting = false;
             InvalidateRect(hWnd, NULL, TRUE);
         }

         g_isDraggingCanvas = false;
         ReleaseCapture();
         return 0;
     }

     case WM_CTLCOLOREDIT: {
         HDC hdcEdit = (HDC)wParam;
         HWND hwndEdit = (HWND)lParam;

         for (auto& node : g_visualNodes) {
             if (node.hEdit == hwndEdit && node.isEditing) {
                 SetTextColor(hdcEdit, RGB(255, 255, 0));
                 SetBkMode(hdcEdit, TRANSPARENT);
                 // ВОЗВРАЩАЕМ КИСТЬ ДЛЯ ФОНА (НЕ NULL!)
                 static HBRUSH hBrushEdit = CreateSolidBrush(RGB(80, 80, 80));
                 return (INT_PTR)hBrushEdit;
             }
         }
         return DefWindowProc(hWnd, msg, wParam, lParam);
     }

    case WM_MOUSEWHEEL: {
        // Проверяем, зажат ли Ctrl
    // Проверяем, зажат ли Ctrl
        if (GetKeyState(VK_CONTROL) & 0x8000) {
            // ПОЛУЧАЕМ ПОЗИЦИЮ МЫШИ
            POINT mousePos = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
            POINT worldPos = { mousePos.x - g_canvasOffset.x, mousePos.y - g_canvasOffset.y };

            // ПРОВЕРЯЕМ, НЕ НАВЕДЕН ЛИ КУРСОР НА ПИН
            bool isOverPin = false;
            for (auto& node : g_visualNodes) {
                for (auto& pin : node.pins) {
                    RECT scaledPinRect = {
                        (LONG)(pin.rect.left * g_zoom),
                        (LONG)(pin.rect.top * g_zoom),
                        (LONG)(pin.rect.right * g_zoom),
                        (LONG)(pin.rect.bottom * g_zoom)
                    };
                    if (PtInRect(&scaledPinRect, worldPos)) {
                        isOverPin = true;
                        break;
                    }
                }
                if (isOverPin) break;
            }

            // ТОЛЬКО ЕСЛИ НЕ НАД ПИНОМ, МЕНЯЕМ ШИРИНУ
            if (!isOverPin) {
                int selectedIndex = -1;
                for (size_t i = 0; i < g_visualNodes.size(); ++i) {
                    if (g_visualNodes[i].isSelected) {
                        selectedIndex = i;
                        break;
                    }
                }

                if (selectedIndex != -1) {
                    VisualNode& node = g_visualNodes[selectedIndex];
                    int delta = GET_WHEEL_DELTA_WPARAM(wParam);
                    int widthChange = (delta > 0) ? 10 : -10;
                    int newWidth = node.width + widthChange;

                    if (newWidth < 50) newWidth = 50;
                    if (newWidth > 200) newWidth = 200;

                    if (newWidth != node.width) {
                        node.width = newWidth;
                        SyncNodeRect(node);
                        InvalidateRect(hWnd, NULL, TRUE);
                    }
                    return 0;
                }
            }
            // Если над пином - ничего не делаем, пусть обрабатывается как обычный клик
        }
        else {
            // Обычный зум (без Ctrl)
            int delta = GET_WHEEL_DELTA_WPARAM(wParam);
            float zoomDelta = (delta > 0) ? 0.1f : -0.1f;
            float newZoom = g_zoom + zoomDelta;

            if (newZoom >= MIN_ZOOM && newZoom <= MAX_ZOOM) {
                POINT mousePos = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };

                POINT worldPosBefore = {
                    (int)((mousePos.x - g_canvasOffset.x) / g_zoom),
                    (int)((mousePos.y - g_canvasOffset.y) / g_zoom)
                };

                g_zoom = newZoom;

                POINT worldPosAfter = {
                    (int)((mousePos.x - g_canvasOffset.x) / g_zoom),
                    (int)((mousePos.y - g_canvasOffset.y) / g_zoom)
                };

                g_canvasOffset.x += (int)((worldPosAfter.x - worldPosBefore.x) * g_zoom);
                g_canvasOffset.y += (int)((worldPosAfter.y - worldPosBefore.y) * g_zoom);

                // Обновляем поля редактирования
                for (auto& node : g_visualNodes) {
                    if (node.hEdit && IsWindow(node.hEdit) && node.isEditing) {
                        RECT clientRect = {
                            (LONG)(node.rect.left * g_zoom) + g_canvasOffset.x,
                            (LONG)(node.rect.top * g_zoom) + g_canvasOffset.y,
                            (LONG)(node.rect.right * g_zoom) + g_canvasOffset.x,
                            (LONG)(node.rect.bottom * g_zoom) + g_canvasOffset.y
                        };

                        int blockWidth = clientRect.right - clientRect.left;
                        int blockHeight = clientRect.bottom - clientRect.top;
                        int editWidth = blockWidth - 10;
                        int editHeight = blockHeight - 10;

                        SetWindowPos(node.hEdit, NULL,
                            clientRect.left + (blockWidth - editWidth) / 2,
                            clientRect.top + (blockHeight - editHeight) / 2,
                            editWidth, editHeight,
                            SWP_NOZORDER | SWP_NOACTIVATE);

                        HFONT hFont = CreateFont(
                            (int)(18 * g_zoom), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                            DEFAULT_QUALITY, DEFAULT_PITCH, L"Arial"
                        );
                        SendMessage(node.hEdit, WM_SETFONT, (WPARAM)hFont, TRUE);
                        DeleteObject(hFont);
                    }
                }

                InvalidateRect(hWnd, NULL, TRUE);
            }
        }
        // В конце WM_RBUTTONDOWN, перед return 0; добавьте:
        OutputDebugString(L"=== МЕНЮ СОЗДАНО ===\n");
        wchar_t debugMenu[256];
        wsprintf(debugMenu, L"Всего команд в g_sqlCommands: %d\n", (int)g_sqlCommands.size());
        OutputDebugString(debugMenu);

        return 0;
    }

    
case WM_RBUTTONDOWN: {
    POINT mousePos = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
    POINT screenPos = mousePos;
    ClientToScreen(hWnd, &screenPos);

    SetFocus(hWnd);

    // Сохраняем позицию для создания блока
    POINT worldPos = { mousePos.x - g_canvasOffset.x, mousePos.y - g_canvasOffset.y };
    SetWindowLongPtr(hWnd, GWLP_USERDATA, (LONG_PTR)new POINT(worldPos));

    // Создаём главное меню
    HMENU hMainMenu = CreatePopupMenu();

    // ========== КАТЕГОРИЯ 1: ВСЕ КОМАНДЫ ИЗ g_sqlCommands (КРОМЕ КАСТОМНОГО) ==========
    HMENU hCommandsMenu = CreatePopupMenu();
    AppendMenuW(hCommandsMenu, MF_STRING | MF_DISABLED | MF_GRAYED, 0, L"━━━━━━━ 1С КОМАНДЫ ━━━━━━━");

    // Проходим по ВСЕМ командам из g_sqlCommands, пропуская "Кастом Блок"
    for (int i = 0; i < (int)g_sqlCommands.size(); ++i) {
        const std::wstring& cmd = g_sqlCommands[i];

        // Пропускаем кастомный блок - он будет в отдельной категории
        if (cmd == L"Кастом Блок") continue;

        // Выбираем эмодзи для разных типов команд
        std::wstring emoji;
        if (cmd == L"ВЫБРАТЬ" || cmd == L"ВЫБРАТЬ РАЗЛИЧНЫЕ" ||
            cmd == L"ВЫБРАТЬ ПЕРВЫЕ" || cmd == L"ВЫБРАТЬ ПОСЛЕДНИЕ") {
            emoji = L"🔍 ";
        }
        else if (cmd == L"ИЗ") {
            emoji = L"📁 ";
        }
        else if (cmd == L"ГДЕ") {
            emoji = L"🔧 ";
        }
        else if (cmd == L"СОРТИРОВАТЬ ПО" || cmd == L"УПОРЯДОЧИТЬ ПО ВОЗРАСТ" ||
            cmd == L"УПОРЯДОЧИТЬ ПО УБЫВ") {
            emoji = L"📊 ";
        }
        else if (cmd == L"ОГРАНИЧИТЬ") {
            emoji = L"✂️ ";
        }
        else if (cmd == L"ОБЪЕДИНИТЬ" || cmd == L"ОБЪЕДИНИТЬ ВСЕ" ||
            cmd == L"ПЕРЕСЕЧЕНИЕ" || cmd == L"РАЗНОСТЬ") {
            emoji = L"🔄 ";
        }
        else if (cmd.find(L"СОЕДИНЕНИЕ") != std::wstring::npos) {
            emoji = L"🔗 ";
        }
        else if (cmd == L"ГРУППИРОВАТЬ ПО") {
            emoji = L"📦 ";
        }
        else if (cmd == L"ИМЕЮЩИЕ") {
            emoji = L"🎯 ";
        }
        else if (cmd == L"ПОДЗАПРОС") {
            emoji = L"📦 ";
        }
        else {
            emoji = L"▸ ";
        }

        AppendMenuW(hCommandsMenu, MF_STRING, IDC_CONSTRUCTOR_START + i, (emoji + cmd).c_str());
    }

    AppendMenuW(hMainMenu, MF_POPUP, (UINT_PTR)hCommandsMenu, L"▸ 1. 1С КОМАНДЫ ◂");

    // ========== КАТЕГОРИЯ 2: КАСТОМНЫЙ БЛОК (ОТДЕЛЬНО) ==========
    HMENU hCustomMenu = CreatePopupMenu();
    AppendMenuW(hCustomMenu, MF_STRING | MF_DISABLED | MF_GRAYED, 0, L"━━━━━━━ КАСТОМНЫЙ ━━━━━━━");

    // Находим индекс кастомного блока в g_sqlCommands
    int customIndex = -1;
    for (int i = 0; i < (int)g_sqlCommands.size(); ++i) {
        if (g_sqlCommands[i] == L"Кастом Блок") {
            customIndex = i;
            break;
        }
    }
    if (customIndex != -1) {
        AppendMenuW(hCustomMenu, MF_STRING, IDC_CONSTRUCTOR_START + customIndex, L"✨ Создать кастомный блок");
    }

    AppendMenuW(hMainMenu, MF_POPUP, (UINT_PTR)hCustomMenu, L"▸ 2. КАСТОМНЫЙ БЛОК ◂");

    // ========== КАТЕГОРИЯ 3: ПОЛЯ ИЗ g_fieldNames ==========
    HMENU hFieldsMenu = CreatePopupMenu();
    AppendMenuW(hFieldsMenu, MF_STRING | MF_DISABLED | MF_GRAYED, 0, L"━━━━━━━ ПОЛЯ ━━━━━━━");

    for (int i = 0; i < (int)g_fieldNames.size(); ++i) {
        const std::wstring& field = g_fieldNames[i];
        std::wstring displayName = GetRussianFieldName(field);
        std::wstring emoji;

        if (field == L"ID") emoji = L"🔢 ";
        else if (field == L"Name") emoji = L"📝 ";
        else if (field == L"Department") emoji = L"🏢 ";
        else if (field == L"Salary") emoji = L"💰 ";
        else emoji = L"📋 ";

        AppendMenuW(hFieldsMenu, MF_STRING, IDC_FIELD_START + i, (emoji + displayName).c_str());
    }

    AppendMenuW(hMainMenu, MF_POPUP, (UINT_PTR)hFieldsMenu, L"▸ 3. ПОЛЯ ◂");

    // ========== КАТЕГОРИЯ 4: СПРАВОЧНИКИ ==========
    HMENU hTablesMenu = CreatePopupMenu();
    AppendMenuW(hTablesMenu, MF_STRING | MF_DISABLED | MF_GRAYED, 0, L"━━━━━━━ СПРАВОЧНИКИ ━━━━━━━");

    struct TableInfo { std::wstring name; std::wstring display; std::wstring emoji; };
    TableInfo tables[] = {
        {L"Employees", L"Сотрудники", L"👥 "},
        {L"Products", L"Товары", L"📦 "},
        {L"Orders", L"Заказы", L"📋 "}
    };

    for (int i = 0; i < 3; ++i) {
        AppendMenuW(hTablesMenu, MF_STRING, IDC_TABLE_START + i,
            (tables[i].emoji + tables[i].display).c_str());
    }

    AppendMenuW(hMainMenu, MF_POPUP, (UINT_PTR)hTablesMenu, L"▸ 4. СПРАВОЧНИКИ ◂");

    // ========== КАТЕГОРИЯ 5: ДЕЙСТВИЯ ========== 
    HMENU hExtraMenu = CreatePopupMenu();
    AppendMenuW(hExtraMenu, MF_STRING, 9999, L"❌ Удалить выделенный блок (R)");
    AppendMenuW(hExtraMenu, MF_STRING, 9998, L"✏️ Редактировать блок (E)");
    AppendMenuW(hMainMenu, MF_POPUP, (UINT_PTR)hExtraMenu, L"▸ 5. ДЕЙСТВИЯ ◂");

    // ========== НОВАЯ КАТЕГОРИЯ 6: МОДИФИКАТОРЫ ==========
    HMENU hModifiersMenu = CreatePopupMenu();
    AppendMenuW(hModifiersMenu, MF_STRING | MF_DISABLED | MF_GRAYED, 0, L"━━━━━━━ МОДИФИКАТОРЫ ━━━━━━━");
    AppendMenuW(hModifiersMenu, MF_STRING, 7100, L"🔢 ПЕРВЫЕ (модификатор)");
    AppendMenuW(hModifiersMenu, MF_STRING, 7101, L"🔢 ПОСЛЕДНИЕ (модификатор)");
    AppendMenuW(hModifiersMenu, MF_STRING, 7102, L"🔢 РАЗЛИЧНЫЕ (модификатор)");
    AppendMenuW(hModifiersMenu, MF_STRING, 7103, L"🔢 Числовой блок (3, 5, 10...)");
    AppendMenuW(hMainMenu, MF_POPUP, (UINT_PTR)hModifiersMenu, L"▸ 6. МОДИФИКАТОРЫ ◂");

    // В категорию 1С КОМАНДЫ (в цикл for) эти команды уже добавятся автоматически,
// так как они есть в g_sqlCommands. Но если хотите отдельную категорию:

// ========== НОВАЯ КАТЕГОРИЯ 7: СОРТИРОВКА ==========
    HMENU hSortMenu = CreatePopupMenu();
    AppendMenuW(hSortMenu, MF_STRING | MF_DISABLED | MF_GRAYED, 0, L"━━━━━━━ СОРТИРОВКА ━━━━━━━");
    AppendMenuW(hSortMenu, MF_STRING, ID_SORT_ASC, L"📈 СОРТИРОВАТЬ ПО ВОЗРАСТАНИЮ (ASC)");
    AppendMenuW(hSortMenu, MF_STRING, ID_SORT_DESC, L"📉 СОРТИРОВАТЬ ПО УБЫВАНИЮ (DESC)");
    AppendMenuW(hMainMenu, MF_POPUP, (UINT_PTR)hSortMenu, L"▸ 7. СОРТИРОВКА ◂");

    // Отображаем меню
    TrackPopupMenu(hMainMenu, TPM_LEFTALIGN | TPM_RIGHTBUTTON, screenPos.x, screenPos.y, 0, hWnd, NULL);

    // Очищаем меню
    DestroyMenu(hCommandsMenu);
    DestroyMenu(hCustomMenu);
    DestroyMenu(hFieldsMenu);
    DestroyMenu(hTablesMenu);
    DestroyMenu(hExtraMenu);
    DestroyMenu(hMainMenu);

    return 0;
}



case WM_MENUSELECT: {
    int wmId = LOWORD(wParam);
    int flags = HIWORD(wParam);

    if (flags & MF_POPUP) break;

    std::wstring tooltipText;
    int width = 450, height = 60;

    // ========== ПОДСКАЗКИ ДЛЯ КОМАНД 1С (из g_commandHints) ========== WM_COMMAND
    if (wmId >= IDC_CONSTRUCTOR_START && wmId < IDC_CONSTRUCTOR_START + (int)g_sqlCommands.size()) {
        int index = wmId - IDC_CONSTRUCTOR_START;
        if (index >= 0 && index < (int)g_commandHints.size()) {
            tooltipText = g_commandHints[index];
        }
        else {
            tooltipText = L"Команда 1С языка запросов";
        }
        width = 500;
        height = 60;
    }
    // ========== ПОДСКАЗКИ ДЛЯ ПОЛЕЙ ==========
    else if (wmId >= IDC_FIELD_START && wmId < IDC_FIELD_START + (int)g_fieldNames.size()) {
        int index = wmId - IDC_FIELD_START;
        if (index >= 0 && index < (int)g_fieldHints.size()) {
            tooltipText = g_fieldHints[index];
        }
        else {
            tooltipText = L"Поле справочника Сотрудники";
        }
        width = 400;
        height = 50;
    }
    // ========== ПОДСКАЗКА ДЛЯ КАСТОМНОГО БЛОКА ==========
    else if (wmId == IDC_CONSTRUCTOR_START + customIndex) {
        tooltipText = L"✨ Создаёт пользовательский блок. Двойной клик - редактировать имя";
        width = 420;
        height = 45;
    }
    // ========== ПОДСКАЗКИ ДЛЯ СПРАВОЧНИКОВ ==========
    else if (wmId >= IDC_TABLE_START && wmId < IDC_TABLE_START + 3) {
        int index = wmId - IDC_TABLE_START;
        switch (index) {
        case 0: tooltipText = L"👥 Справочник Сотрудники\nСодержит информацию о сотрудниках: ID, Name, Department, Salary"; break;
        case 1: tooltipText = L"📦 Справочник Товары\nСодержит информацию о товарах"; break;
        case 2: tooltipText = L"📋 Документ Заказы\nСодержит информацию о заказах"; break;
        }
        width = 400;
        height = 50;
    }

    // Показываем подсказку (если нужно)
    if (!tooltipText.empty()) {
        // Здесь можно показать Tooltip или обновить панель подсказок
        // Для простоты - выводим в строку состояния (если есть)
        if (hCenterButtonStatus && IsWindow(hCenterButtonStatus)) {
            // Можно временно показать в заголовке окна
            SetWindowTextW(hWnd, tooltipText.c_str());
        }
    }

    break;
}




    case WM_TIMER: {
        HWND hTooltip = (HWND)wParam;
        if (IsWindow(hTooltip)) {
            DestroyWindow(hTooltip);
        }
        KillTimer(hWnd, (UINT_PTR)hTooltip);
        return 0;
    }

    
    case WM_COMMAND: {

        // ↓↓↓ ВСТАВЬТЕ ЭТОТ КОД САМЫМ ПЕРВЫМ ↓↓↓
        int wmId = LOWORD(wParam);
        wchar_t dbgAll[256];
        wsprintf(dbgAll, L"WM_COMMAND: wmId=%d, диапазон команд=%d-%d, диапазон полей=%d-%d\n",
            wmId,
            IDC_CONSTRUCTOR_START, IDC_CONSTRUCTOR_START + (int)g_sqlCommands.size(),
            IDC_FIELD_START, IDC_FIELD_START + (int)g_fieldNames.size());
        OutputDebugString(dbgAll);
        // ↑↑↑ ВСТАВЬТЕ ЭТОТ КОД ↑↑↑

        OutputDebugString(L"WM_COMMAND получен\n");

        if (HIWORD(wParam) == EN_KILLFOCUS) {
            HWND hwndEdit = (HWND)lParam;
            for (auto& node : g_visualNodes) {
                if (node.hEdit == hwndEdit && node.isEditing) {
                    wchar_t buffer[256];
                    GetWindowTextW(node.hEdit, buffer, 256);
                    std::wstring newName = buffer;

                    // ========== ПРОВЕРКА ЗАПРЕЩЁННЫХ ИМЁН ==========
                    bool isForbidden = false;
                    std::wstring forbidReason;

                    if (node.command == L"Кастом Блок") {
                        // Проверка на команды 1С
                        std::vector<std::wstring> forbiddenCommands = {
                            L"ВЫБРАТЬ", L"ИЗ", L"ГДЕ", L"СОРТИРОВАТЬ ПО", L"ОГРАНИЧИТЬ",
                            L"ОБЪЕДИНИТЬ", L"ЛЕВОЕ СОЕДИНЕНИЕ", L"ВНУТРЕННЕЕ СОЕДИНЕНИЕ",
                            L"ПОЛНОЕ СОЕДИНЕНИЕ", L"ГРУППИРОВАТЬ ПО", L"ИМЕЮЩИЕ",
                            L"ПОДЗАПРОС", L"ОБЪЕДИНИТЬ ВСЕ", L"ПЕРЕСЕЧЕНИЕ", L"РАЗНОСТЬ",
                            L"ВЫБРАТЬ РАЗЛИЧНЫЕ", L"ВЫБРАТЬ ПЕРВЫЕ", L"ВЫБРАТЬ ПОСЛЕДНИЕ",
                            L"УПОРЯДОЧИТЬ ПО ВОЗРАСТ", L"УПОРЯДОЧИТЬ ПО УБЫВ", L"ВЫБРАТЬ*", L"END"
                        };

                        for (const auto& cmd : forbiddenCommands) {
                            if (newName == cmd) {
                                isForbidden = true;
                                forbidReason = L"❌ Имя '" + newName + L"' является стандартной командой 1С и не может быть использовано!";
                                break;
                            }
                        }

                        // Проверка на имена полей
                        if (!isForbidden) {
                            std::vector<std::wstring> forbiddenFields = {
                                L"Код", L"Наименование", L"Отдел", L"Оклад",
                                L"ID", L"Name", L"Department", L"Salary"
                            };

                            for (const auto& field : forbiddenFields) {
                                if (newName == field) {
                                    isForbidden = true;
                                    forbidReason = L"❌ Имя '" + newName + L"' совпадает с именем поля справочника и не может быть использовано!";
                                    break;
                                }
                            }
                        }

                        if (newName.empty()) {
                            isForbidden = true;
                            forbidReason = L"❌ Имя блока не может быть пустым!";
                        }
                    }

                    if (isForbidden) {
                        MessageBox(hWnd, forbidReason.c_str(), L"Ошибка переименования", MB_OK | MB_ICONWARNING);
                        AddLogMessage(LogLevel::LOG_WARNING, forbidReason, node.id, -1);
                        // Возвращаем старое имя
                        SetWindowTextW(node.hEdit, node.customText.c_str());
                        return 0;
                    }

                    // Если проверка пройдена - сохраняем
                    node.customText = newName;
                    node.text = newName;

                    DestroyWindow(node.hEdit);
                    node.hEdit = nullptr;
                    node.isEditing = false;
                    InvalidateRect(hWnd, NULL, TRUE);
                    break;
                }
            }
            return 0;
        }

        wmId = LOWORD(wParam);

        wchar_t dbg[256];
        wsprintf(dbg, L"wmId=%d\n", wmId);
        OutputDebugString(dbg);

        POINT mousePos;
        GetCursorPos(&mousePos);
        ScreenToClient(hWnd, &mousePos);
        POINT* pSavedPos = (POINT*)GetWindowLongPtr(hWnd, GWLP_USERDATA);
        POINT worldPos;
        if (pSavedPos) {
            worldPos = *pSavedPos;
            delete pSavedPos;
            SetWindowLongPtr(hWnd, GWLP_USERDATA, 0);
        }
        else {
            worldPos = { mousePos.x - g_canvasOffset.x, mousePos.y - g_canvasOffset.y };
        }

        // ========== 1. СНАЧАЛА ОБРАБАТЫВАЕМ ПОЛЯ ==========
        if (wmId >= IDC_FIELD_START && wmId < IDC_FIELD_START + (int)g_fieldNames.size()) {
            int index = wmId - IDC_FIELD_START;

            if (index >= (int)g_fieldNames.size()) {
                OutputDebugString(L"Ошибка: индекс поля вне диапазона!\n");
                return 0;
            }

            wchar_t debug[256];
            wsprintf(debug, L"Создаём поле: index=%d, name=%s\n", index, g_fieldNames[index].c_str());
            OutputDebugString(debug);

            // Преобразуем английское имя в русское и полное 1С-имя
            std::wstring englishField = g_fieldNames[index];
            std::wstring russianField = GetRussianFieldName(englishField);
            std::wstring full1CField = GetFull1CFieldName(englishField);

            VisualNode newNode;
            newNode.id = g_nextNodeId++;
            newNode.command = full1CField;      // Полное 1С-имя (Справочник.Сотрудники.Код)
            newNode.text = russianField;         // Отображаемое имя (Код)
            newNode.width = NODE_WIDTH;
            newNode.height = NODE_HEIGHT;
            newNode.customText = L"";
            newNode.isEditing = false;
            newNode.hEdit = nullptr;
            newNode.isSelected = false;
            newNode.isDragging = false;
            newNode.hasEditButton = false;
            newNode.editButtonRect = { 0, 0, 0, 0 };

            newNode.rect.left = worldPos.x - newNode.width / 2;
            newNode.rect.right = newNode.rect.left + newNode.width;
            newNode.rect.top = worldPos.y - newNode.height / 2;
            newNode.rect.bottom = newNode.rect.top + newNode.height;

            if (newNode.rect.left < -10000 || newNode.rect.left > 10000 ||
                newNode.rect.top < -10000 || newNode.rect.top > 10000) {
                OutputDebugString(L"Ошибка: некорректные координаты поля!\n");
                return 0;
            }

            int pinY = newNode.rect.top + (newNode.height / 2) - PIN_RADIUS;

            // Входной пин
            NodePin inputPin;
            inputPin.type = NodePin::Input;
            inputPin.name = L"in";
            inputPin.parentNodeId = newNode.id;
            inputPin.pinIndex = 0;
            inputPin.rect.left = newNode.rect.left - PIN_RADIUS;
            inputPin.rect.right = newNode.rect.left + PIN_RADIUS;
            inputPin.rect.top = pinY;
            inputPin.rect.bottom = pinY + PIN_RADIUS * 2;
            newNode.pins.push_back(inputPin);

            // Выходной пин
            NodePin outputPin;
            outputPin.type = NodePin::Output;
            outputPin.name = L"value";
            outputPin.parentNodeId = newNode.id;
            outputPin.pinIndex = 1;
            outputPin.rect.left = newNode.rect.right - PIN_RADIUS;
            outputPin.rect.right = newNode.rect.right + PIN_RADIUS;
            outputPin.rect.top = pinY;
            outputPin.rect.bottom = pinY + PIN_RADIUS * 2;
            newNode.pins.push_back(outputPin);

            g_visualNodes.push_back(newNode);

            wsprintf(debug, L"Поле добавлено: id=%d, text='%s', command='%s'\n",
                newNode.id, newNode.text.c_str(), newNode.command.c_str());
            OutputDebugString(debug);

            InvalidateRect(hWnd, NULL, TRUE);
            return 0;
        }

        // ========== 2. ПОТОМ ОБРАБАТЫВАЕМ КОМАНДЫ ==========
// ========== 2. ОБРАБАТЫВАЕМ КОМАНДЫ (включая кастомный блок) ==========  
        else if (wmId >= IDC_CONSTRUCTOR_START && wmId < IDC_CONSTRUCTOR_START + (int)g_sqlCommands.size()) {
            int index = wmId - IDC_CONSTRUCTOR_START;

            // Берем команду прямо из g_sqlCommands
            std::wstring cmd = g_sqlCommands[index];
            std::wstring displayName = cmd;  // Отображаемое имя = команда

            wchar_t logMsg[512];
            wsprintf(logMsg, L"Создание блока: cmd='%s', index=%d\n", cmd.c_str(), index);
            OutputDebugString(logMsg);

            OutputDebugString(L"=== СОЗДАНИЕ БЛОКА ===\n");
            wchar_t debugCmd[512];
            wsprintf(debugCmd, L"index=%d, cmd='%s', wmId=%d\n", index, cmd.c_str(), wmId);
            OutputDebugString(debugCmd);

            // ========== КАСТОМНЫЙ БЛОК ==========
            if (cmd == L"Кастом Блок") {
                OutputDebugString(L"Начало создания кастом блока\n");

                // Убираем диалог, просто задаём имя по умолчанию
                std::wstring blockName = L"Custom Block";

                // Можно добавить суффикс с номером для уникальности
                static int customBlockCounter = 1;
                blockName += L" " + std::to_wstring(customBlockCounter++);

                int textWidth = GetTextWidthFromString(blockName, 11, 1.0f);
                int blockWidth = textWidth + 40;
                if (blockWidth < 100) blockWidth = 100;
                if (blockWidth > 250) blockWidth = 250;

                VisualNode newNode;
                ZeroMemory(&newNode, sizeof(VisualNode));
                newNode.id = g_nextNodeId++;
                newNode.command = L"Кастом Блок";
                newNode.customText = blockName;
                newNode.text = blockName;
                newNode.width = blockWidth;
                newNode.height = NODE_HEIGHT;

                newNode.rect.left = worldPos.x - newNode.width / 2;
                newNode.rect.right = newNode.rect.left + newNode.width;
                newNode.rect.top = worldPos.y - newNode.height / 2;
                newNode.rect.bottom = newNode.rect.top + newNode.height;

                int pinY = newNode.rect.top + (newNode.height / 2) - PIN_RADIUS;

                NodePin inputPin;
                inputPin.type = NodePin::Input;
                inputPin.name = L"in";
                inputPin.parentNodeId = newNode.id;
                inputPin.pinIndex = 0;
                inputPin.rect.left = newNode.rect.left - PIN_RADIUS;
                inputPin.rect.right = newNode.rect.left + PIN_RADIUS;
                inputPin.rect.top = pinY;
                inputPin.rect.bottom = pinY + PIN_RADIUS * 2;
                newNode.pins.push_back(inputPin);

                NodePin outputPin;
                outputPin.type = NodePin::Output;
                outputPin.name = L"out";
                outputPin.parentNodeId = newNode.id;
                outputPin.pinIndex = 1;
                outputPin.rect.left = newNode.rect.right - PIN_RADIUS;
                outputPin.rect.right = newNode.rect.right + PIN_RADIUS;
                outputPin.rect.top = pinY;
                outputPin.rect.bottom = pinY + PIN_RADIUS * 2;
                newNode.pins.push_back(outputPin);

                g_visualNodes.push_back(newNode);
                OutputDebugString(L"✅ Кастом блок создан\n");
                InvalidateRect(hWnd, NULL, TRUE);
                UpdateCompileButtonState();
                return 0;
            }

            // ========== ОБЫЧНЫЕ БЛОКИ (НЕ кастомные) ==========
            VisualNode newNode;
            newNode.id = g_nextNodeId++;
            newNode.command = cmd;
            newNode.text = displayName;
            newNode.customText = L"";
            newNode.width = NODE_WIDTH;
            newNode.height = NODE_HEIGHT;
            newNode.isEditing = false;
            newNode.hEdit = nullptr;
            newNode.isSelected = false;
            newNode.isDragging = false;
            newNode.hasEditButton = false;
            newNode.editButtonRect = { 0, 0, 0, 0 };

            newNode.rect.left = worldPos.x - newNode.width / 2;
            newNode.rect.right = newNode.rect.left + newNode.width;
            newNode.rect.top = worldPos.y - newNode.height / 2;
            newNode.rect.bottom = newNode.rect.top + newNode.height;

            int pinY = newNode.rect.top + (newNode.height / 2) - PIN_RADIUS;

            // Входной пин
            NodePin inputPin;
            inputPin.type = NodePin::Input;
            inputPin.name = L"in";
            inputPin.parentNodeId = newNode.id;
            inputPin.pinIndex = 0;
            inputPin.rect.left = newNode.rect.left - PIN_RADIUS;
            inputPin.rect.right = newNode.rect.left + PIN_RADIUS;
            inputPin.rect.top = pinY;
            inputPin.rect.bottom = pinY + PIN_RADIUS * 2;
            newNode.pins.push_back(inputPin);

            // Выходной пин
            NodePin outputPin;
            outputPin.type = NodePin::Output;
            outputPin.name = L"out";
            outputPin.parentNodeId = newNode.id;
            outputPin.pinIndex = 1;
            outputPin.rect.left = newNode.rect.right - PIN_RADIUS;
            outputPin.rect.right = newNode.rect.right + PIN_RADIUS;
            outputPin.rect.top = pinY;
            outputPin.rect.bottom = pinY + PIN_RADIUS * 2;
            newNode.pins.push_back(outputPin);

            g_visualNodes.push_back(newNode);

            wsprintf(logMsg, L"✅ Блок создан: id=%d, text='%s'\n", newNode.id, newNode.text.c_str());
            OutputDebugString(logMsg);

            InvalidateRect(hWnd, NULL, TRUE);
            UpdateCompileButtonState();
            return 0;
        }
        // ========== 3. ОБРАБОТКА СПРАВОЧНИКОВ (НОВАЯ) ========== WM_KEYDOWN
        else if (wmId >= IDC_TABLE_START && wmId < IDC_TABLE_START + 10) {
            int index = wmId - IDC_TABLE_START;

            std::wstring tableName;
            std::wstring displayName;

            switch (index) {
            case 0: tableName = L"Справочник.Сотрудники"; displayName = L"Справочник.Сотрудники"; break;
            case 1: tableName = L"Cправочник.Товары"; displayName = L"Справочник.Товары"; break;
            case 2: tableName = L"Справочник.Заказы"; displayName = L"Справочник.Заказы"; break;
            default: return 0;
            }

            VisualNode newNode;
            newNode.id = g_nextNodeId++;
            newNode.command = tableName;      // Для SQL
            newNode.text = displayName;        // Отображаемое имя
            newNode.width = NODE_WIDTH;
            newNode.height = NODE_HEIGHT;
            newNode.customText = L"";

            newNode.rect.left = worldPos.x - newNode.width / 2;
            newNode.rect.right = newNode.rect.left + newNode.width;
            newNode.rect.top = worldPos.y - newNode.height / 2;
            newNode.rect.bottom = newNode.rect.top + newNode.height;

            int pinY = newNode.rect.top + (newNode.height / 2) - PIN_RADIUS;

            // Входной и выходной пины WM_KEYDOWN
            NodePin inputPin;
            inputPin.type = NodePin::Input;
            inputPin.name = L"in";
            inputPin.parentNodeId = newNode.id;
            inputPin.pinIndex = 0;
            inputPin.rect.left = newNode.rect.left - PIN_RADIUS;
            inputPin.rect.right = newNode.rect.left + PIN_RADIUS;
            inputPin.rect.top = pinY;
            inputPin.rect.bottom = pinY + PIN_RADIUS * 2;
            newNode.pins.push_back(inputPin);

            NodePin outputPin;
            outputPin.type = NodePin::Output;
            outputPin.name = L"out";
            outputPin.parentNodeId = newNode.id;
            outputPin.pinIndex = 1;
            outputPin.rect.left = newNode.rect.right - PIN_RADIUS;
            outputPin.rect.right = newNode.rect.right + PIN_RADIUS;
            outputPin.rect.top = pinY;
            outputPin.rect.bottom = pinY + PIN_RADIUS * 2;
            newNode.pins.push_back(outputPin);

            g_visualNodes.push_back(newNode);
            InvalidateRect(hWnd, NULL, TRUE);
            UpdateCompileButtonState();
            return 0;
        }

        // ========== 4. ОБРАБОТКА МОДИФИКАТОРОВ ==========
        else if (wmId == 7100) { // ПЕРВЫЕ
            OutputDebugString(L"✅ Создание блока ПЕРВЫЕ\n");

            VisualNode newNode;
            newNode.id = g_nextNodeId++;
            newNode.command = L"ПЕРВЫЕ";
            newNode.text = L"ПЕРВЫЕ";
            newNode.width = 100;
            newNode.height = NODE_HEIGHT;
            newNode.customText = L"";

            newNode.rect.left = worldPos.x - newNode.width / 2;
            newNode.rect.right = newNode.rect.left + newNode.width;
            newNode.rect.top = worldPos.y - newNode.height / 2;
            newNode.rect.bottom = newNode.rect.top + newNode.height;

            int pinY = newNode.rect.top + (newNode.height / 2) - PIN_RADIUS;

            // Входной пин (от ВЫБРАТЬ*)
            NodePin inputPin;
            inputPin.type = NodePin::Input;
            inputPin.name = L"in";
            inputPin.parentNodeId = newNode.id;
            inputPin.pinIndex = 0;
            inputPin.rect.left = newNode.rect.left - PIN_RADIUS;
            inputPin.rect.right = newNode.rect.left + PIN_RADIUS;
            inputPin.rect.top = pinY;
            inputPin.rect.bottom = pinY + PIN_RADIUS * 2;
            newNode.pins.push_back(inputPin);

            // Выходной пин (к числовому блоку)
            NodePin outputPin;
            outputPin.type = NodePin::Output;
            outputPin.name = L"out";
            outputPin.parentNodeId = newNode.id;
            outputPin.pinIndex = 1;
            outputPin.rect.left = newNode.rect.right - PIN_RADIUS;
            outputPin.rect.right = newNode.rect.right + PIN_RADIUS;
            outputPin.rect.top = pinY;
            outputPin.rect.bottom = pinY + PIN_RADIUS * 2;
            newNode.pins.push_back(outputPin);

            g_visualNodes.push_back(newNode);
            InvalidateRect(hWnd, NULL, TRUE);
            UpdateCompileButtonState();
            return 0;
            }
        else if (wmId == 7101) { // ПОСЛЕДНИЕ
                OutputDebugString(L"✅ Создание блока ПОСЛЕДНИЕ\n");

                VisualNode newNode;
                newNode.id = g_nextNodeId++;
                newNode.command = L"ПОСЛЕДНИЕ";
                newNode.text = L"ПОСЛЕДНИЕ";
                newNode.width = 100;
                newNode.height = NODE_HEIGHT;

                newNode.rect.left = worldPos.x - newNode.width / 2;
                newNode.rect.right = newNode.rect.left + newNode.width;
                newNode.rect.top = worldPos.y - newNode.height / 2;
                newNode.rect.bottom = newNode.rect.top + newNode.height;

                int pinY = newNode.rect.top + (newNode.height / 2) - PIN_RADIUS;

                NodePin inputPin;
                inputPin.type = NodePin::Input;
                inputPin.name = L"in";
                inputPin.parentNodeId = newNode.id;
                inputPin.pinIndex = 0;
                inputPin.rect.left = newNode.rect.left - PIN_RADIUS;
                inputPin.rect.right = newNode.rect.left + PIN_RADIUS;
                inputPin.rect.top = pinY;
                inputPin.rect.bottom = pinY + PIN_RADIUS * 2;
                newNode.pins.push_back(inputPin);

                NodePin outputPin;
                outputPin.type = NodePin::Output;
                outputPin.name = L"out";
                outputPin.parentNodeId = newNode.id;
                outputPin.pinIndex = 1;
                outputPin.rect.left = newNode.rect.right - PIN_RADIUS;
                outputPin.rect.right = newNode.rect.right + PIN_RADIUS;
                outputPin.rect.top = pinY;
                outputPin.rect.bottom = pinY + PIN_RADIUS * 2;
                newNode.pins.push_back(outputPin);

                g_visualNodes.push_back(newNode);
                InvalidateRect(hWnd, NULL, TRUE);
                UpdateCompileButtonState();
                return 0;
                }
        else if (wmId == 7102) { // РАЗЛИЧНЫЕ
                    OutputDebugString(L"✅ Создание блока РАЗЛИЧНЫЕ\n");

                    VisualNode newNode;
                    newNode.id = g_nextNodeId++;
                    newNode.command = L"РАЗЛИЧНЫЕ";
                    newNode.text = L"РАЗЛИЧНЫЕ";
                    newNode.width = 100;
                    newNode.height = NODE_HEIGHT;

                    newNode.rect.left = worldPos.x - newNode.width / 2;
                    newNode.rect.right = newNode.rect.left + newNode.width;
                    newNode.rect.top = worldPos.y - newNode.height / 2;
                    newNode.rect.bottom = newNode.rect.top + newNode.height;

                    int pinY = newNode.rect.top + (newNode.height / 2) - PIN_RADIUS;

                    NodePin inputPin;
                    inputPin.type = NodePin::Input;
                    inputPin.name = L"in";
                    inputPin.parentNodeId = newNode.id;
                    inputPin.pinIndex = 0;
                    inputPin.rect.left = newNode.rect.left - PIN_RADIUS;
                    inputPin.rect.right = newNode.rect.left + PIN_RADIUS;
                    inputPin.rect.top = pinY;
                    inputPin.rect.bottom = pinY + PIN_RADIUS * 2;
                    newNode.pins.push_back(inputPin);

                    NodePin outputPin;
                    outputPin.type = NodePin::Output;
                    outputPin.name = L"out";
                    outputPin.parentNodeId = newNode.id;
                    outputPin.pinIndex = 1;
                    outputPin.rect.left = newNode.rect.right - PIN_RADIUS;
                    outputPin.rect.right = newNode.rect.right + PIN_RADIUS;
                    outputPin.rect.top = pinY;
                    outputPin.rect.bottom = pinY + PIN_RADIUS * 2;
                    newNode.pins.push_back(outputPin);

                    g_visualNodes.push_back(newNode);
                    InvalidateRect(hWnd, NULL, TRUE);
                    UpdateCompileButtonState();
                    return 0;
                    }
        else if (wmId == 7103) { // Числовой блок
                        OutputDebugString(L"✅ Создание числового блока\n");

                        VisualNode newNode;
                        newNode.id = g_nextNodeId++;
                        newNode.command = L"ЧИСЛО";
                        newNode.text = L"3";  // значение по умолчанию
                        newNode.customText = L"3";
                        newNode.width = 60;
                        newNode.height = NODE_HEIGHT;

                        newNode.rect.left = worldPos.x - newNode.width / 2;
                        newNode.rect.right = newNode.rect.left + newNode.width;
                        newNode.rect.top = worldPos.y - newNode.height / 2;
                        newNode.rect.bottom = newNode.rect.top + newNode.height;

                        int pinY = newNode.rect.top + (newNode.height / 2) - PIN_RADIUS;

                        // Входной пин (от ПЕРВЫЕ/ПОСЛЕДНИЕ)
                        NodePin inputPin;
                        inputPin.type = NodePin::Input;
                        inputPin.name = L"in";
                        inputPin.parentNodeId = newNode.id;
                        inputPin.pinIndex = 0;
                        inputPin.rect.left = newNode.rect.left - PIN_RADIUS;
                        inputPin.rect.right = newNode.rect.left + PIN_RADIUS;
                        inputPin.rect.top = pinY;
                        inputPin.rect.bottom = pinY + PIN_RADIUS * 2;
                        newNode.pins.push_back(inputPin);

                        // Выходной пин (значение числа)
                        NodePin outputPin;
                        outputPin.type = NodePin::Output;
                        outputPin.name = L"val";
                        outputPin.parentNodeId = newNode.id;
                        outputPin.pinIndex = 1;
                        outputPin.rect.left = newNode.rect.right - PIN_RADIUS;
                        outputPin.rect.right = newNode.rect.right + PIN_RADIUS;
                        outputPin.rect.top = pinY;
                        outputPin.rect.bottom = pinY + PIN_RADIUS * 2;
                        newNode.pins.push_back(outputPin);

                        // Делаем числовой блок редактируемым (чтобы можно было изменить число)
                        newNode.isEditing = true;
                        newNode.hEdit = nullptr;

                        g_visualNodes.push_back(newNode);
                        InvalidateRect(hWnd, NULL, TRUE);
                        UpdateCompileButtonState();
                        return 0;
                        }

                        // ========== 5. ОБРАБОТКА СОРТИРОВКИ ==========
        else if (wmId == ID_SORT_ASC) {  // ID_SORT_ASC = 7200
            OutputDebugString(L"✅ Создание блока СОРТИРОВАТЬ ПО ВОЗР\n");

            VisualNode newNode;
            newNode.id = g_nextNodeId++;
            newNode.command = L"СОРТИРОВАТЬ ПО ВОЗР";
            newNode.text = L"СОРТИРОВАТЬ ПО ВОЗР";
            newNode.width = NODE_WIDTH;
            newNode.height = NODE_HEIGHT;
            newNode.customText = L"";

            newNode.rect.left = worldPos.x - newNode.width / 2;
            newNode.rect.right = newNode.rect.left + newNode.width;
            newNode.rect.top = worldPos.y - newNode.height / 2;
            newNode.rect.bottom = newNode.rect.top + newNode.height;

            int pinY = newNode.rect.top + (newNode.height / 2) - PIN_RADIUS;

            // Входной пин
            NodePin inputPin;
            inputPin.type = NodePin::Input;
            inputPin.name = L"in";
            inputPin.parentNodeId = newNode.id;
            inputPin.pinIndex = 0;
            inputPin.rect.left = newNode.rect.left - PIN_RADIUS;
            inputPin.rect.right = newNode.rect.left + PIN_RADIUS;
            inputPin.rect.top = pinY;
            inputPin.rect.bottom = pinY + PIN_RADIUS * 2;
            newNode.pins.push_back(inputPin);

            // Выходной пин
            NodePin outputPin;
            outputPin.type = NodePin::Output;
            outputPin.name = L"out";
            outputPin.parentNodeId = newNode.id;
            outputPin.pinIndex = 1;
            outputPin.rect.left = newNode.rect.right - PIN_RADIUS;
            outputPin.rect.right = newNode.rect.right + PIN_RADIUS;
            outputPin.rect.top = pinY;
            outputPin.rect.bottom = pinY + PIN_RADIUS * 2;
            newNode.pins.push_back(outputPin);

            g_visualNodes.push_back(newNode);
            InvalidateRect(hWnd, NULL, TRUE);
            UpdateCompileButtonState();
            return 0;
            }
        else if (wmId == ID_SORT_DESC) {  // ID_SORT_DESC = 7201
                OutputDebugString(L"✅ Создание блока СОРТИРОВАТЬ ПО УБЫВ\n");

                VisualNode newNode;
                newNode.id = g_nextNodeId++;
                newNode.command = L"СОРТИРОВАТЬ ПО УБЫВ";
                newNode.text = L"СОРТИРОВАТЬ ПО УБЫВ";
                newNode.width = NODE_WIDTH;
                newNode.height = NODE_HEIGHT;
                newNode.customText = L"";

                newNode.rect.left = worldPos.x - newNode.width / 2;
                newNode.rect.right = newNode.rect.left + newNode.width;
                newNode.rect.top = worldPos.y - newNode.height / 2;
                newNode.rect.bottom = newNode.rect.top + newNode.height;

                int pinY = newNode.rect.top + (newNode.height / 2) - PIN_RADIUS;

                NodePin inputPin;
                inputPin.type = NodePin::Input;
                inputPin.name = L"in";
                inputPin.parentNodeId = newNode.id;
                inputPin.pinIndex = 0;
                inputPin.rect.left = newNode.rect.left - PIN_RADIUS;
                inputPin.rect.right = newNode.rect.left + PIN_RADIUS;
                inputPin.rect.top = pinY;
                inputPin.rect.bottom = pinY + PIN_RADIUS * 2;
                newNode.pins.push_back(inputPin);

                NodePin outputPin;
                outputPin.type = NodePin::Output;
                outputPin.name = L"out";
                outputPin.parentNodeId = newNode.id;
                outputPin.pinIndex = 1;
                outputPin.rect.left = newNode.rect.right - PIN_RADIUS;
                outputPin.rect.right = newNode.rect.right + PIN_RADIUS;
                outputPin.rect.top = pinY;
                outputPin.rect.bottom = pinY + PIN_RADIUS * 2;
                newNode.pins.push_back(outputPin);

                g_visualNodes.push_back(newNode);
                InvalidateRect(hWnd, NULL, TRUE);
                UpdateCompileButtonState();
                return 0;
                }









        return 0;
    }














        // В VisualQueryProc, в обработчике WM_KEYDOWN
        case WM_KEYDOWN: {

    // ========== НОВОЕ: Редактирование кастом блока по клавише E ==========
// ========== Редактирование кастом блока по клавише E ==========
    if (wParam == 'E' || wParam == 'e') {
        int selectedIndex = -1;
        for (size_t i = 0; i < g_visualNodes.size(); ++i) {
            if (g_visualNodes[i].isSelected && g_visualNodes[i].command == L"Кастом Блок") {
                selectedIndex = i;
                break;
            }
        }

        if (selectedIndex != -1) {
            VisualNode& node = g_visualNodes[selectedIndex];

            if (node.hEdit && IsWindow(node.hEdit)) {
                DestroyWindow(node.hEdit);
                node.hEdit = nullptr;
            }

            // Перерисовка чтобы стереть старый текст
            InvalidateRect(hWnd, NULL, TRUE);
            UpdateWindow(hWnd);

            RECT clientRect = {
                (LONG)(node.rect.left * g_zoom) + g_canvasOffset.x,
                (LONG)(node.rect.top * g_zoom) + g_canvasOffset.y,
                (LONG)(node.rect.right * g_zoom) + g_canvasOffset.x,
                (LONG)(node.rect.bottom * g_zoom) + g_canvasOffset.y
            };

            int blockWidth = clientRect.right - clientRect.left;
            int blockHeight = clientRect.bottom - clientRect.top;

            // Поле на 80% от размера блока
            int editWidth = (int)(blockWidth * 0.8);
            int editHeight = (int)(blockHeight * 0.6);

            // Центрируем поле по центру блока
            RECT editRect = {
                clientRect.left + (blockWidth - editWidth) / 2,   // центр по X
                clientRect.top + (blockHeight - editHeight) / 2,  // центр по Y
                clientRect.left + (blockWidth - editWidth) / 2 + editWidth,
                clientRect.top + (blockHeight - editHeight) / 2 + editHeight
            };

            // Создаём поле с центрированием текста
            node.hEdit = CreateWindowEx(
                0,  // без рамки
                L"EDIT",
                node.customText.c_str(),
                WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | ES_CENTER,
                editRect.left, editRect.top,
                editRect.right - editRect.left,
                editRect.bottom - editRect.top,
                hWnd, NULL, hInstance, NULL
            );

            SendMessage(node.hEdit, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
            SetFocus(node.hEdit);
            node.isEditing = true;
            SendMessage(node.hEdit, EM_SETSEL, 0, -1);

            InvalidateRect(hWnd, NULL, TRUE);
            return 0;
        }
    }

    // Удаление выделенного блока только по клавише R (регистронезависимо)
    if (wParam == 'R' || wParam == 'r') {
        // Ищем выделенный нод
        int selectedIndex = -1;
        for (size_t i = 0; i < g_visualNodes.size(); ++i) {
            if (g_visualNodes[i].isSelected) {
                selectedIndex = i;
                break;
            }
        }

        if (selectedIndex != -1) {
            // ========== ДОБАВЬТЕ ЭТУ ПРОВЕРКУ ==========
            if (g_visualNodes[selectedIndex].command == L"ВЫБРАТЬ*") {
                OutputDebugString(L"Нельзя удалить специальный блок ВЫБРАТЬ*!\n");
                return 0;
            }
            else if (g_visualNodes[selectedIndex].command == L"END") {
                OutputDebugString(L"Нельзя удалить специальный блок END!\n");
                return 0;
            }

            int nodeId = g_visualNodes[selectedIndex].id;

            // Удаляем все соединения, связанные с этим нодом
            for (auto it = g_nodeConnections.begin(); it != g_nodeConnections.end(); ) {
                if (it->sourceNodeId == nodeId || it->targetNodeId == nodeId) {
                    it = g_nodeConnections.erase(it);
                }
                else {
                    ++it;
                }
            }

            // Закрываем поле редактирования, если оно открыто
            if (g_visualNodes[selectedIndex].hEdit && IsWindow(g_visualNodes[selectedIndex].hEdit)) {
                DestroyWindow(g_visualNodes[selectedIndex].hEdit);
            }

            // Удаляем нод
            g_visualNodes.erase(g_visualNodes.begin() + selectedIndex);

            InvalidateRect(hWnd, NULL, TRUE);
            UpdateCompileButtonState();  // ← ДОБАВЬТЕ ЭТУ СТРОКУ
            return 0;
        }
    }

    // Существующий код для ESC
    if (wParam == VK_ESCAPE) {
        HWND hwndFocus = GetFocus();
        for (auto& node : g_visualNodes) {
            if (node.hEdit == hwndFocus && node.isEditing) {
                DestroyWindow(node.hEdit);
                node.hEdit = nullptr;
                node.isEditing = false;
                InvalidateRect(hWnd, NULL, TRUE);
                return 0;
            }
        }
    }
     
    // Существующий код для ENTER ЛЕВОЕ СОЕДИНЕНИЕ
// Существующий код для ENTER С ПРОВЕРКОЙ ЗАПРЕЩЁННЫХ ИМЁН
    if (wParam == VK_RETURN) {
        HWND hwndFocus = GetFocus();
        for (auto& node : g_visualNodes) {
            if (node.hEdit == hwndFocus && node.isEditing) {
                wchar_t buffer[256];
                GetWindowTextW(node.hEdit, buffer, 256);
                std::wstring newName = buffer;

                // ========== ПРОВЕРКА ЗАПРЕЩЁННЫХ ИМЁН ТОЛЬКО ДЛЯ КАСТОМНЫХ БЛОКОВ ==========
                if (node.command == L"Кастом Блок") {
                    bool isForbidden = false;
                    std::wstring forbidReason;

                    // 1. Проверка на команды 1С
                    std::vector<std::wstring> forbiddenCommands = {
                        L"ВЫБРАТЬ", L"ИЗ", L"ГДЕ", L"СОРТИРОВАТЬ ПО", L"ОГРАНИЧИТЬ",
                        L"ОБЪЕДИНИТЬ", L"ЛЕВОЕ СОЕДИНЕНИЕ", L"ВНУТРЕННЕЕ СОЕДИНЕНИЕ",
                        L"ПОЛНОЕ СОЕДИНЕНИЕ", L"ГРУППИРОВАТЬ ПО", L"ИМЕЮЩИЕ",
                        L"ПОДЗАПРОС", L"ОБЪЕДИНИТЬ ВСЕ", L"ПЕРЕСЕЧЕНИЕ", L"РАЗНОСТЬ",
                        L"ВЫБРАТЬ РАЗЛИЧНЫЕ", L"ВЫБРАТЬ ПЕРВЫЕ", L"ВЫБРАТЬ ПОСЛЕДНИЕ",
                        L"УПОРЯДОЧИТЬ ПО ВОЗРАСТ", L"УПОРЯДОЧИТЬ ПО УБЫВ", L"ВЫБРАТЬ*", L"END"
                    };

                    for (const auto& cmd : forbiddenCommands) {
                        if (newName == cmd) {
                            isForbidden = true;
                            forbidReason = L"❌ Имя '" + newName + L"' является стандартной командой 1С и не может быть использовано!";
                            break;
                        }
                    }

                    // 2. Проверка на имена полей
                    if (!isForbidden) {
                        std::vector<std::wstring> forbiddenFields = {
                            L"Код", L"Наименование", L"Отдел", L"Оклад",
                            L"ID", L"Name", L"Department", L"Salary"
                        };

                        for (const auto& field : forbiddenFields) {
                            if (newName == field) {
                                isForbidden = true;
                                forbidReason = L"❌ Имя '" + newName + L"' совпадает с именем поля справочника и не может быть использовано!";
                                break;
                            }
                        }
                    }

                    // 3. Проверка на пустое имя
                    if (!isForbidden && newName.empty()) {
                        isForbidden = true;
                        forbidReason = L"❌ Имя блока не может быть пустым!";
                    }

                    // Если имя запрещено - показываем ошибку и не сохраняем
                    if (isForbidden) {
                        MessageBox(hWnd, forbidReason.c_str(), L"Ошибка переименования", MB_OK | MB_ICONWARNING);
                        AddLogMessage(LogLevel::LOG_WARNING, forbidReason, node.id, -1);
                        // Возвращаем старое имя в поле редактирования
                        SetWindowTextW(node.hEdit, node.customText.c_str());
                        SendMessage(node.hEdit, EM_SETSEL, 0, -1);
                        return 0;
                    }
                }

                // Если проверка пройдена или это не кастомный блок - сохраняем
                node.customText = newName;
                node.text = newName;

                DestroyWindow(node.hEdit);
                node.hEdit = nullptr;
                node.isEditing = false;
                InvalidateRect(hWnd, NULL, TRUE);
                return 0;
            }
        }
    }
    
    
    
    break;
}

    // В WM_DESTROY добавьте:
    case WM_DESTROY:
    for (auto& node : g_visualNodes) {
        if (node.hEdit && IsWindow(node.hEdit)) {
            DestroyWindow(node.hEdit);
        }
    }
    if (hBackgroundBrush) DeleteObject(hBackgroundBrush);
    g_visualNodes.clear();
    g_nodeConnections.clear();
    return 0;

    default:
        return DefWindowProc(hWnd, msg, wParam, lParam);
    }
    return 0;
}

int LogicalToPhysicalIndex(const std::wstring& text, int logicalPos) {
    if (logicalPos <= 0) return 0;
    if (logicalPos >= (int)text.length()) return (int)text.length();

    int physPos = 0;
    int logCount = 0;

    for (size_t i = 0; i < text.length(); ++i) {
        if (text[i] == L'\r' && i + 1 < text.length() && text[i + 1] == L'\n') {
            if (logCount == logicalPos) {
                return physPos;
            }
            logCount++;
            i++;
        }
        else {
            if (logCount == logicalPos) {
                return physPos;
            }
            logCount++;
        }
        physPos++;
    }
    return (int)text.length();
}

void ApplyRoundedCorners(HWND hWnd, int radius) {
    RECT rect;
    GetClientRect(hWnd, &rect);
    int width = rect.right - rect.left;
    int height = rect.bottom - rect.top;
    HRGN hRgn = CreateRoundRectRgn(0, 0, width, height, radius, radius);
    SetWindowRgn(hWnd, hRgn, TRUE);
}

std::wstring GetTaskStatusText() {
    TaskData task = GetTaskByIDAndComplexity(g_currentTaskID, g_currentComplexityID);
    if (task.completed != 0)
        return L"Задача решена!";
    else
        return L"Задача не решена!!";
}

void SetHelpUsed(int taskID, int complexityID) {
    sqlite3* db;
    if (sqlite3_open("MainDataBase.db", &db) != SQLITE_OK) {
        std::cout << "❌ Не удалось открыть базу данных в SetHelpUsed\n";
        return;
    }

    const char* table = nullptr;
    switch (complexityID) {
    case 1: table = "TasksOne"; break;
    case 2: table = "TasksTwo"; break;
    case 3: table = "TasksThree"; break;
    case 4: table = "TasksFour"; break;
    default:
        sqlite3_close(db);
        return;
    }

    std::string sql = "UPDATE " + std::string(table) + " SET Help = 1 WHERE ID = ?";
    sqlite3_stmt* stmt;

    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        std::cout << "❌ Ошибка подготовки запроса: " << sqlite3_errmsg(db) << "\n";
        sqlite3_close(db);
        return;
    }

    sqlite3_bind_int(stmt, 1, taskID);
    int result = sqlite3_step(stmt);
    if (result == SQLITE_DONE) {
        std::cout << "✅ Успешно обновлено Help = 1 для задачи " << taskID << " (сложность " << complexityID << ")\n";
    }
    else {
        std::cout << "❌ Ошибка выполнения: " << sqlite3_errmsg(db) << " (код: " << result << ")\n";
    }

    sqlite3_finalize(stmt);
    sqlite3_close(db);
}

void UpdateLevelButton() {
    if (!hCenterButtonLevel) return;

    std::wstringstream ss;
    ss << L"Раздел " << g_currentComplexityID
        << L". Уровень " << g_currentTaskID;

    SetWindowText(hCenterButtonLevel, ss.str().c_str());
}

// ========== СИНХРОНИЗАЦИЯ ВИДИМОСТИ ПОЛЯ ВВОДА И КНОПКИ "ПРОЙТИ" ==========
void SyncAnswerControlsVisibility() {
    if (!hAnswerEdit || !hPassButton) return;

    bool completed = false;
    if (isAuthorized && currentUser.userID > 0) {
        completed = IsTaskCompletedByUser(currentUser.userID, g_currentTaskID, g_currentComplexityID);
    }

    ShowWindow(hAnswerEdit, completed ? SW_HIDE : SW_SHOW);
    ShowWindow(hPassButton, completed ? SW_HIDE : SW_SHOW);

    wchar_t debug[256];
    wsprintf(debug, L"🔵 SyncAnswerControlsVisibility: completed=%d, hAnswerEdit SHOW=%d, hPassButton SHOW=%d\n",
        completed, !completed, !completed);
    OutputDebugString(debug);
}

void UpdateStatusButton() {
    if (hCenterButtonStatus && IsWindow(hCenterButtonStatus)) {
        bool completed = false;
        if (isAuthorized && currentUser.userID > 0) {
            completed = IsTaskCompletedByUser(currentUser.userID, g_currentTaskID, g_currentComplexityID);
        }

        if (completed) {
            SetWindowText(hCenterButtonStatus, L"Статус: Выполнена ✓");
            SyncAnswerControlsVisibility();  // ← теперь работает
        }
        else {
            SetWindowText(hCenterButtonStatus, L"Статус: Выполняется ...");
            SyncAnswerControlsVisibility();  // ← теперь работает
        }
    }
    InvalidateRect(hCenterButtonStatus, NULL, TRUE);
    UpdateWindow(hCenterButtonStatus);
}

LRESULT CALLBACK HelpWindowProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    static HWND hEdit;
    static HWND hBtnUse;
    static HWND hBtnCancel;
    static HBRUSH hGrayBrush;
    static HBRUSH hOrangeBrush;

    switch (msg) {
    case WM_CREATE: {
        ApplyRoundedCorners(hWnd, 20);
        SetWindowLong(hWnd, GWL_EXSTYLE, GetWindowLong(hWnd, GWL_EXSTYLE) | WS_EX_LAYERED);
        SetLayeredWindowAttributes(hWnd, 0, 255, LWA_ALPHA);

        LPCREATESTRUCT lpcs = (LPCREATESTRUCT)lParam;
        LONG_PTR userData = (LONG_PTR)lpcs->lpCreateParams;
        if (userData == 0) {
            MessageBox(hWnd, L"Ошибка: не переданы ID задачи!", L"Ошибка", MB_ICONERROR);
            return -1;
        }

        int taskID = (int)(userData / 1000);
        int complexityID = (int)(userData % 1000);
        TaskData task = GetTaskByIDAndComplexity(taskID, complexityID);

        RECT r;
        GetClientRect(hWnd, &r);

        hGrayBrush = CreateSolidBrush(RGB(192, 192, 192));
        hOrangeBrush = CreateSolidBrush(RGB(255, 165, 0));

        hEdit = CreateWindowEx(WS_EX_CLIENTEDGE, L"EDIT", L"",
            WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL,
            20, 20, r.right - 40, r.bottom - 120,
            hWnd, nullptr, hInstance, nullptr);

        hBtnUse = CreateWindow(L"BUTTON", L"Использовать",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            r.right / 2 - 150, r.bottom - 70, 120, 30,
            hWnd, (HMENU)ID_HELP_USE, hInstance, nullptr);

        hBtnCancel = CreateWindow(L"BUTTON", L"Отмена",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            r.right / 2 + 30, r.bottom - 70, 120, 30,
            hWnd, (HMENU)ID_HELP_CANCEL, hInstance, nullptr);

        SetWindowLongPtr(hWnd, GWLP_USERDATA, userData);

        if (task.Help == 1) {
            SetWindowText(hEdit, task.HelpText.c_str());
            SetWindowText(hBtnUse, L"Использовано");
            EnableWindow(hBtnUse, FALSE);
        }

        

        else {
            SetWindowText(hEdit, task.HelpText.c_str());
        }
        return 0;
    }

    case WM_ERASEBKGND:
        return 1;

    case WM_CTLCOLORBTN: {
        HDC hdc = (HDC)wParam;
        HWND hwndCtl = (HWND)lParam;
        if (hwndCtl == hBtnUse || hwndCtl == hBtnCancel) {
            SetBkColor(hdc, RGB(255, 165, 0));
            SetTextColor(hdc, RGB(255, 255, 255));
            return (LRESULT)hOrangeBrush;
        }
        break;
    }

    case WM_CTLCOLOREDIT: {
        HDC hdc = (HDC)wParam;
        HWND hwndCtl = (HWND)lParam;
        if (hwndCtl == hEdit) {
            SetBkColor(hdc, RGB(192, 192, 192));
            SetTextColor(hdc, RGB(0, 0, 0));
            return (LRESULT)hGrayBrush;
        }
        break;
    }

    case WM_COMMAND: {
        switch (LOWORD(wParam)) {
        case ID_HELP_CANCEL:
            DestroyWindow(hWnd);
            return 0;
        case ID_HELP_USE: {
            LONG_PTR userData = GetWindowLongPtr(hWnd, GWLP_USERDATA);
            int taskID = (int)(userData / 1000);
            int complexityID = (int)(userData % 1000);
            SetHelpUsed(taskID, complexityID);
            HWND hBtn = GetDlgItem(hWnd, ID_HELP_USE);
            SetWindowText(hBtn, L"Использовано");
            EnableWindow(hBtn, FALSE);
            UpdateTaskWindow(hCenterEdit);
            return 0;
        }
        }
        break;
    }

    case WM_CLOSE:
        DestroyWindow(hWnd);
        return 0;

    case WM_DESTROY:
        if (hGrayBrush) DeleteObject(hGrayBrush);
        if (hOrangeBrush) DeleteObject(hOrangeBrush);
        return 0;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);
        RECT r;
        GetClientRect(hWnd, &r);
        if (hGrayBrush) FillRect(hdc, &r, hGrayBrush);
        HPEN hPen = CreatePen(PS_SOLID, 2, RGB(255, 165, 0));
        HGDIOBJ hOldPen = SelectObject(hdc, hPen);
        Rectangle(hdc, 0, 0, r.right, r.bottom);
        SelectObject(hdc, hOldPen);
        DeleteObject(hPen);
        EndPaint(hWnd, &ps);
        return 0;
    }

    default:
        return DefWindowProc(hWnd, msg, wParam, lParam);
    }
    return 0;
}

void ShowHelpWindow(HWND hParent, int taskID, int complexityID) {
    static bool registered = false;
    if (!registered) {
        WNDCLASS wc = {};
        wc.lpfnWndProc = HelpWindowProc;
        wc.hInstance = hInstance;
        wc.lpszClassName = L"HelpWindowClass";
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.hbrBackground = nullptr;
        RegisterClass(&wc);
        registered = true;
    }

    int width = 500;
    int height = 300;
    int screenWidth = GetSystemMetrics(SM_CXSCREEN);
    int screenHeight = GetSystemMetrics(SM_CYSCREEN);
    int posX = (screenWidth - width) / 2;
    int posY = (screenHeight - height) / 2;

    HWND hWnd = CreateWindowEx(WS_EX_TOPMOST, L"HelpWindowClass", L"Подсказка",
        WS_POPUP | WS_VISIBLE | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
        posX, posY, width, height, hParent, nullptr, hInstance,
        (LPVOID)((LONG_PTR)(taskID * 1000 + complexityID)));

    if (hWnd) {
        ShowWindow(hWnd, SW_SHOW);
        UpdateWindow(hWnd);
    }
}


void UpdateTaskWindow(HWND hWndEdit) {
    TaskData task = GetTaskByIDAndComplexity(g_currentTaskID, g_currentComplexityID);
    SetWindowText(hWndEdit, task.taskText.c_str());
    if (task.Help == 1)
        SetWindowText(hCenterButtonHelp, L"Использовано");
    else
        SetWindowText(hCenterButtonHelp, L"Подсказка");
}

LRESULT CALLBACK DataWindowProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        ApplyRoundedCorners(hWnd, 20);
        SetWindowLong(hWnd, GWL_EXSTYLE, GetWindowLong(hWnd, GWL_EXSTYLE) | WS_EX_LAYERED);
        SetLayeredWindowAttributes(hWnd, 0, 255, LWA_ALPHA);
        break;
    }
    case WM_SIZE:
        ApplyRoundedCorners(hWnd, 20);
        break;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);
        RECT rect;
        GetClientRect(hWnd, &rect);
        HRGN hRgn = CreateRoundRectRgn(0, 0, rect.right, rect.bottom, 20, 20);
        SelectClipRgn(hdc, hRgn);
        HBRUSH hBrush = CreateSolidBrush(RGB(0, 0, 0));
        FillRect(hdc, &rect, hBrush);
        DeleteObject(hBrush);
        SelectClipRgn(hdc, NULL);
        DeleteObject(hRgn);
        EndPaint(hWnd, &ps);
        return 0;
    }
    case WM_CTLCOLORSTATIC: {
        HDC hdc = (HDC)wParam;
        SetTextColor(hdc, RGB(255, 165, 0));
        SetBkColor(hdc, RGB(0, 0, 0));
        static HBRUSH hBrush = CreateSolidBrush(RGB(0, 0, 0));
        return (INT_PTR)hBrush;
    }
    case WM_CTLCOLOREDIT: {
        HDC hdc = (HDC)wParam;
        SetTextColor(hdc, RGB(255, 255, 255));
        SetBkColor(hdc, RGB(0, 0, 0));
        static HBRUSH hBrush = CreateSolidBrush(RGB(0, 0, 0));
        return (INT_PTR)hBrush;
    }
    case WM_CLOSE:
        if (GetAsyncKeyState(VK_LBUTTON) & 0x8000 || GetAsyncKeyState(VK_RBUTTON) & 0x8000) return 0;
        DestroyWindow(hWnd);
        break;
    case WM_DESTROY:
        return 0;
    }
    return DefWindowProc(hWnd, msg, wParam, lParam);
}

std::wstring repeat(wchar_t c, int n) {
    return std::wstring(n, c);
}

std::wstring TruncateString(const std::wstring& str, size_t maxWidth) {
    if (str.length() <= maxWidth) return str;
    return str.substr(0, maxWidth - 3) + L"...";
}

std::wstring FormatEmployeesTable() {
    sqlite3* db;
    if (sqlite3_open("MainDataBase.db", &db) != SQLITE_OK)
        return L"Не удалось открыть базу данных";

    const char* sql = "SELECT ID, Name, Department, Salary FROM Employees";
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        sqlite3_close(db);
        return L"Ошибка подготовки запроса";
    }

    const size_t widthID = 4;
    const size_t widthName = 20;
    const size_t widthDept = 15;
    const size_t widthSalary = 12;

    std::wstringstream ss{};

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        int id = sqlite3_column_int(stmt, 0);
        const void* namePtr = sqlite3_column_text16(stmt, 1);
        std::wstring name = namePtr ? reinterpret_cast<const wchar_t*>(namePtr) : L"";
        const void* deptPtr = sqlite3_column_text16(stmt, 2);
        std::wstring department = deptPtr ? reinterpret_cast<const wchar_t*>(deptPtr) : L"";
        double salary = sqlite3_column_double(stmt, 3);
        std::wstring salaryStr = std::to_wstring(salary);

        name = TruncateString(name, widthName);
        department = TruncateString(department, widthDept);
        if (salaryStr.length() > widthSalary)
            salaryStr = salaryStr.substr(0, widthSalary - 3) + L"...";

        ss << L"ID: " << id << L" | "
            << L"Name: " << name << L" | "
            << L"Dept: " << department << L" | "
            << L"Salary: " << salaryStr << L"\r\n";
    }

    sqlite3_finalize(stmt);
    sqlite3_close(db);
    return ss.str();
}

std::vector<std::wstring> GetColumnNames(sqlite3* db, const std::wstring& tableName) {
    std::vector<std::wstring> columnNames;
    std::string tableNameUtf8 = WstringToUtf8(tableName);
    std::string query = "PRAGMA table_info(" + tableNameUtf8 + ");";
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(db, query.c_str(), -1, &stmt, nullptr) != SQLITE_OK)
        return columnNames;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        const unsigned char* colName = sqlite3_column_text(stmt, 1);
        if (colName) {
            std::string colNameStr(reinterpret_cast<const char*>(colName));
            columnNames.push_back(Utf8ToWstring(colNameStr));
        }
    }
    sqlite3_finalize(stmt);
    return columnNames;
}

HWND CreateDataWindow(HWND hParent) {
    static bool classRegistered = false;
    if (!classRegistered) {
        WNDCLASS wc = { 0 };
        wc.lpfnWndProc = DataWindowProc;
        wc.hInstance = hInstance;
        wc.lpszClassName = L"DataWindowClass";
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.hbrBackground = nullptr;
        RegisterClass(&wc);
        classRegistered = true;
    }

    int screenW = GetSystemMetrics(SM_CXSCREEN);
    int screenH = GetSystemMetrics(SM_CYSCREEN);
    int width = 800;
    int height = 500;
    int posX = (screenW - width) / 2;
    int posY = (screenH - height) / 2;

    HWND hWnd = CreateWindowEx(WS_EX_TOPMOST, L"DataWindowClass", L"Информация о справочнике",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU,
        posX, posY, width, height, hParent, nullptr, hInstance, nullptr);

    if (!hWnd) return nullptr;

    RECT rect;
    GetClientRect(hWnd, &rect);
    int leftWidth = rect.right * 3 / 4;
    int rightWidth = rect.right / 4;

    CreateWindow(L"STATIC", L"Данные справочника", WS_CHILD | WS_VISIBLE | SS_CENTER,
        0, 0, leftWidth, 25, hWnd, nullptr, hInstance, nullptr);
    CreateWindow(L"STATIC", L"Поля справочника", WS_CHILD | WS_VISIBLE | SS_CENTER,
        leftWidth, 0, rightWidth, 25, hWnd, nullptr, hInstance, nullptr);

    HWND hTable = CreateWindowEx(0, L"EDIT", nullptr,
        WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY,
        0, 25, leftWidth, rect.bottom - 25, hWnd, nullptr, hInstance, nullptr);

    HWND hList = CreateWindowEx(0, L"LISTBOX", nullptr,
        WS_CHILD | WS_VISIBLE | LBS_STANDARD,
        leftWidth, 25, rightWidth, rect.bottom - 25, hWnd, nullptr, hInstance, nullptr);

    sqlite3* db = nullptr;
    if (sqlite3_open("MainDataBase.db", &db) != SQLITE_OK) {
        MessageBox(hWnd, L"Не удалось открыть базу данных", L"Ошибка", MB_ICONERROR);
        return nullptr;
    }

    g_fieldNames.clear();
    auto columnNames = GetColumnNames(db, L"Employees");
    for (const auto& colName : columnNames) {
        SendMessage(hList, LB_ADDSTRING, 0, (LPARAM)colName.c_str());
        g_fieldNames.push_back(colName);
    }

    SetWindowText(hTable, FormatEmployeesTable().c_str());
    sqlite3_close(db);

    ShowWindow(hWnd, SW_SHOW);
    UpdateWindow(hWnd);

    return hWnd;
}

void UpdateArrowButtons(HWND hWnd) {
    int maxTaskID = GetMaxTaskID(g_currentComplexityID);
    if (g_currentTaskID <= 1)
        ShowWindow(hCenterButtonPrev, SW_HIDE);
    else
        ShowWindow(hCenterButtonPrev, SW_SHOW);
    if (g_currentTaskID >= maxTaskID)
        ShowWindow(hCenterButtonNext, SW_HIDE);
    else
        ShowWindow(hCenterButtonNext, SW_SHOW);
}

int GetCurrentLevel() {
    return g_currentTaskID;
}

HWND CreateStartWindow(HWND hParent) { ///   
    int screenWidth = GetSystemMetrics(SM_CXSCREEN);
    int screenHeight = GetSystemMetrics(SM_CYSCREEN);

    // ========== РЕГИСТРАЦИЯ StartWindowClass ==========
    if (!g_startWindowClassRegistered) {
        WNDCLASS wc = {};
        wc.lpfnWndProc = StartWndProc;
        wc.hInstance = hInstance;
        wc.lpszClassName = L"StartWindowClass";
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.hbrBackground = nullptr;

        if (RegisterClass(&wc)) {
            g_startWindowClassRegistered = true;
            OutputDebugString(L"✅ StartWindowClass зарегистрирован\n");
        }
        else {
            DWORD err = GetLastError();
            wchar_t errMsg[256];
            wsprintf(errMsg, L"❌ Ошибка регистрации StartWindowClass: %d", err);
            OutputDebugString(errMsg);
            MessageBox(nullptr, errMsg, L"Ошибка", MB_ICONERROR);
            return nullptr;
        }
    }

    // ========== РЕГИСТРАЦИЯ VisualQueryClass ========== inputFieldY 
    if (!g_visualClassRegistered) {
        WNDCLASS wcVisual = {};
        wcVisual.lpfnWndProc = VisualQueryProc;
        wcVisual.hInstance = hInstance;
        wcVisual.lpszClassName = L"VisualQueryClass";
        wcVisual.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wcVisual.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
        wcVisual.style = CS_DBLCLKS | CS_HREDRAW | CS_VREDRAW;

        if (RegisterClass(&wcVisual)) {
            g_visualClassRegistered = true;
            OutputDebugString(L"✅ VisualQueryClass зарегистрирован\n");
        }
        else {
            DWORD err = GetLastError();
            wchar_t errMsg[256];
            wsprintf(errMsg, L"❌ Ошибка регистрации VisualQueryClass: %d", err);
            OutputDebugString(errMsg);
            MessageBox(nullptr, errMsg, L"Ошибка", MB_ICONERROR);
            return nullptr;
        }
    }

    // ========== РЕГИСТРАЦИЯ ConstructorWindowClass ==========
    if (!g_constructorClassRegistered) {
        WNDCLASS wcConstructor = {};
        wcConstructor.lpfnWndProc = ConstructorWindowProc;
        wcConstructor.hInstance = hInstance;
        wcConstructor.lpszClassName = L"ConstructorWindowClass";
        wcConstructor.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wcConstructor.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
        wcConstructor.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;

        if (RegisterClass(&wcConstructor)) {
            g_constructorClassRegistered = true;
            OutputDebugString(L"✅ ConstructorWindowClass зарегистрирован\n");
        }
        else {
            DWORD err = GetLastError();
            wchar_t errMsg[256];
            wsprintf(errMsg, L"❌ Ошибка регистрации ConstructorWindowClass: %d", err);
            OutputDebugString(errMsg);
        }
    }

    // Очищаем данные перед созданием
    g_visualNodes.clear();
    g_nodeConnections.clear();
    g_nextNodeId = 1;
    g_specialSelectId = -1;
    g_canvasOffset = { 0, 0 };
    g_zoom = 1.0f;
    g_hoveredConnection = -1;

    // Создаем окно
    HWND hWnd = CreateWindow(L"StartWindowClass", L"Окно тренажера",
        WS_POPUP | WS_VISIBLE, 0, 0, screenWidth, screenHeight,
        hParent, nullptr, hInstance, nullptr);

    if (!hWnd) {
        MessageBox(nullptr, L"Не удалось создать окно StartWindowClass", L"Ошибка", MB_ICONERROR);
        return nullptr;
    }

    // Инициализация ИИ-помощника
    if (!g_AIAssistant.Initialize(hWnd)) {
        OutputDebugString(L"⚠️ ИИ-помощник не доступен. Установите Ollama.\n");
        // Можно показать сообщение пользователю
    }
    else {
        OutputDebugString(L"✅ ИИ-помощник готов к работе\n");
    }



    RECT rect;
    GetClientRect(hWnd, &rect);
    int centerX = (rect.right - rect.left) / 2;
    int centerY = (rect.bottom - rect.top) / 2;
    int leftPanelX = 20;
    int rightPanelX = VERTICAL_SPLIT_POS + 20;

    // Загружаем поля из базы
    sqlite3* db = nullptr;
    if (sqlite3_open("MainDataBase.db", &db) == SQLITE_OK) {
        g_fieldNames.clear();
        auto columnNames = GetColumnNames(db, L"Employees");
        for (const auto& colName : columnNames) {
            g_fieldNames.push_back(colName);
        }
        sqlite3_close(db);
        SetBlockColorsForTask(g_currentTaskID, g_currentComplexityID);
    }

    // ========== ОЧИЩАЕМ СТАРЫЕ ДАННЫЕ ==========  
    g_visualNodes.clear();
    g_nodeConnections.clear();
    g_nextNodeId = 1;
    g_specialSelectId = -1;

    // =========================================
    // =========================================
    // ПРАВАЯ СЕКЦИЯ
    // =========================================

    RECT rc;
    GetClientRect(hWnd, &rc);
    int clientWidth = rc.right - rc.left;
    int rightPanelWidth = clientWidth / 2;
    rightPanelX = clientWidth / 2;

    int buttonWidth = 50;
    int buttonHeight = 40;
    int gap = 10;
    int topOffset = 100;
    int groupWidth = buttonWidth + gap + 180 + gap + buttonWidth;
    int startX = rightPanelX + (rightPanelWidth - groupWidth) / 2;
    int posY = 20 + topOffset - 50 + 10;

    // Prev
    hCenterButtonPrev = CreateWindow(L"BUTTON", L"<-",
        WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
        startX, posY, buttonWidth, buttonHeight,
        hWnd, (HMENU)ID_PREV_TASK, hInstance, nullptr);

    // Level
    hCenterButtonLevel = CreateWindow(L"BUTTON", L"",
        WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
        startX + buttonWidth + gap, posY, 180, buttonHeight,
        hWnd, (HMENU)5000, hInstance, nullptr);
    UpdateLevelButton();

    // Next
    hCenterButtonNext = CreateWindow(L"BUTTON", L"->",
        WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
        startX + buttonWidth + gap + 180 + gap, posY, buttonWidth, buttonHeight,
        hWnd, (HMENU)ID_NEXT_TASK, hInstance, nullptr);

    // =========================================
// ПРАВАЯ СЕКЦИЯ - ПОЛЕ ЗАДАНИЯ (ПОД КНОПКАМИ НАВИГАЦИИ)
// =========================================
    int taskFieldHeight = 150;
    int taskFieldWidth = rightPanelWidth - 40;
    int taskFieldX = rightPanelX + 20;
    int taskFieldY = posY + buttonHeight + 20;  // Под кнопками навигации

    hCenterEdit = CreateWindowEx(
        WS_EX_CLIENTEDGE,
        L"EDIT",
        nullptr,
        WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_WANTRETURN | ES_AUTOVSCROLL | ES_READONLY,
        taskFieldX, taskFieldY, taskFieldWidth, taskFieldHeight,
        hWnd, nullptr, hInstance, nullptr
    );
    ApplyRoundedCorners(hCenterEdit, 15);

    SendMessage(hCenterEdit, EM_SETBKGNDCOLOR, 0, RGB(0, 0, 0));  // Чёрный фон


    // Устанавливаем шрифт
    HFONT hTaskFont = CreateFontW(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, FIXED_PITCH, L"Consolas");
    SendMessage(hCenterEdit, WM_SETFONT, (WPARAM)hTaskFont, TRUE);

    // ========== ДОБАВЬТЕ ЭТОТ БЛОК ==========
// Создаём шрифт для поля задания (моноширинный, чтобы текст выглядел как код) !!!!!
    hTaskFont = CreateFontW(
        16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, FIXED_PITCH, L"Consolas"
    );
    SendMessage(hCenterEdit, WM_SETFONT, (WPARAM)hTaskFont, TRUE);
    // Не удаляем шрифт, он будет использоваться до закрытия окна
    // =========================================

    UpdateTaskWindow(hCenterEdit);

    // Устанавливаем фон и цвет текста для поля задания
    // Добавьте в WM_CTLCOLOREDIT в StartWndProc:
    // if (hwndEdit == hCenterEdit) {
    //     SetTextColor(hdc, RGB(255, 255, 255));
    //     SetBkColor(hdc, RGB(40, 40, 50));
    //     static HBRUSH hTaskBrush = CreateSolidBrush(RGB(40, 40, 50)); ID_BACK_HOME
    //     return (INT_PTR)hTaskBrush;
    // }




    int offsetY = 200;
    GetClientRect(hWnd, &rc);
    clientWidth = rc.right - rc.left;
    centerX = clientWidth / 2;
    int btnWidth = 180;
    int btnHeight = 40;
    gap = 35;
    int totalWidth = btnWidth * 2 + gap;
    startX = centerX - totalWidth / 2;
    posY = -175 + offsetY;

    // "Главная"
    hCenterButtonHome = CreateWindow(L"BUTTON", L"Главная",
        WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
        startX - 65 + 250, posY, btnWidth, btnHeight,
        hWnd, (HMENU)ID_BACK_HOME, hInstance, nullptr);

    // "Назад"
    hCenterButtonPrevWindow = CreateWindow(L"BUTTON", L"Назад",
        WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
        startX + btnWidth - 5 + 250, posY, btnWidth, btnHeight,
        hWnd, (HMENU)ID_BACK_LEVELS, hInstance, nullptr);

    // =========================================
    // ОБЛАСТЬ ДЛЯ ТЕКСТОВОГО ПОЛЯ И ВИЗУАЛЬНОГО КОНСТРУКТОРА
    // =========================================

    RECT rcMain;
    GetClientRect(hWnd, &rcMain);
    int leftPanelWidth = VERTICAL_SPLIT_POS - 40;

    int navButtonsBottomY = posY + btnHeight + 20;
    taskFieldHeight = 120;

    // =========================================
// ЛЕВАЯ СЕКЦИЯ - ВИЗУАЛЬНЫЙ КОНСТРУКТОР (с отступом от низа)
// =========================================

    int btnHeightForOffset = 45;  // Высота кнопки "Проверить"
    int bottomOffset = btnHeightForOffset + 50;  // Отступ от низа = высота кнопки + 50px

    int visualAreaY = 20;  // Отступ сверху
    int visualAreaHeight = rcMain.bottom - visualAreaY - bottomOffset;  // Вся высота минус отступы

    hVisualQueryArea = CreateWindow(L"STATIC", L"",
        WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN,
        leftPanelX, visualAreaY, leftPanelWidth, visualAreaHeight,
        hWnd, (HMENU)ID_VISUAL_QUERY_AREA, hInstance, nullptr);

    // Создаём дочернее окно визуального конструктора
    hVisualWindow = CreateWindow(L"VisualQueryClass", L"",
        WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN | WS_TABSTOP,
        0, 0, leftPanelWidth, visualAreaHeight,
        hVisualQueryArea, nullptr, hInstance, nullptr);

    // ========== СОЗДАЁМ СПЕЦИАЛЬНЫЙ БЛОК ВЫБРАТЬ* ==========
    VisualNode specialNode = {};  // ← ИСПРАВЛЕНО
    specialNode.id = g_nextNodeId++;
    specialNode.command = L"ВЫБРАТЬ*";
    specialNode.text = L"ВЫБРАТЬ*";
    specialNode.customText = L"";
    specialNode.width = 120;
    specialNode.height = NODE_HEIGHT;
    specialNode.isSelected = false;
    specialNode.isDragging = false;
    specialNode.hasEditButton = false;

    specialNode.rect.left = 50;
    specialNode.rect.right = specialNode.rect.left + specialNode.width;
    specialNode.rect.top = 200;
    specialNode.rect.bottom = specialNode.rect.top + specialNode.height;

    int pinY = specialNode.rect.top + (specialNode.height / 2) - PIN_RADIUS;

    NodePin outputPin;
    outputPin.type = NodePin::Output;
    outputPin.name = L"out";
    outputPin.parentNodeId = specialNode.id;
    outputPin.pinIndex = 0;
    outputPin.rect.left = specialNode.rect.right - PIN_RADIUS;
    outputPin.rect.right = specialNode.rect.right + PIN_RADIUS;
    outputPin.rect.top = pinY;
    outputPin.rect.bottom = pinY + PIN_RADIUS * 2;
    specialNode.pins.push_back(outputPin);

    g_visualNodes.push_back(specialNode);
    g_specialSelectId = specialNode.id;

    // ========== СОЗДАЁМ БЛОК END ==========
    VisualNode endNode = {};  // ← ИСПРАВЛЕНО
    endNode.id = g_nextNodeId++;
    endNode.command = L"END";
    endNode.text = L"END";
    endNode.customText = L"END";
    endNode.width = 80;
    endNode.height = NODE_HEIGHT;
    endNode.isSelected = false;
    endNode.isDragging = false;
    endNode.hasEditButton = false;

    endNode.rect.left = specialNode.rect.right + 300;
    endNode.rect.right = endNode.rect.left + endNode.width;
    endNode.rect.top = specialNode.rect.top;
    endNode.rect.bottom = endNode.rect.top + endNode.height;

    int endPinY = endNode.rect.top + (endNode.height / 2) - PIN_RADIUS;

    NodePin inputPin;
    inputPin.type = NodePin::Input;
    inputPin.name = L"in";
    inputPin.parentNodeId = endNode.id;
    inputPin.pinIndex = 0;
    inputPin.rect.left = endNode.rect.left - PIN_RADIUS;
    inputPin.rect.right = endNode.rect.left + PIN_RADIUS;
    inputPin.rect.top = endPinY;
    inputPin.rect.bottom = endPinY + PIN_RADIUS * 2;
    endNode.pins.push_back(inputPin);

    g_visualNodes.push_back(endNode);

    // НЕМЕДЛЕННО проверяем
    OutputDebugString(L"=== END блок создан ===\n");
    UpdateCompileButtonState();



    // Визуальный конструктор всегда видим
    ShowWindow(hVisualQueryArea, SW_SHOW);

    // =========================================
    // КНОПКИ СТАТУС И КОМПИЛИРОВАТЬ
    // ========================================= StartWndProc

// =========================================
// КНОПКИ СТАТУС И КОМПИЛИРОВАТЬ
// =========================================

// ФИКСИРОВАННАЯ ПОЗИЦИЯ ПОД ПОЛЕМ ЗАДАНИЯ
// =========================================
// КНОПКИ СТАТУС И КОМПИЛИРОВАТЬ
// =========================================

    btnWidth = 150;
    btnHeight = 45;
    int gap_buttons = 15;
    int totalWidth_buttons = btnWidth * 2 + gap_buttons;
    int startX_status = leftPanelX + (leftPanelWidth - totalWidth_buttons) / 2;
    int btnY = visualAreaY + visualAreaHeight + 20;

    // Кнопка "Статус"
    hCenterButtonStatus = CreateWindow(L"BUTTON",
        GetTaskStatusText().c_str(),
        WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
        startX_status, btnY, btnWidth, btnHeight,
        hWnd, (HMENU)6000, hInstance, nullptr);

    // Кнопка "Компилировать"
    hCenterButtonCompile = CreateWindow(L"BUTTON",
        L"Проверить (нет цепочки)",
        WS_CHILD | WS_VISIBLE | BS_OWNERDRAW | WS_DISABLED,
        startX_status + btnWidth + gap_buttons, btnY, btnWidth, btnHeight,
        hWnd, (HMENU)ID_COMPILE, hInstance, nullptr);

    // =========================================
// ПОЛЕ ВВОДА И КНОПКА "ПРОЙТИ" ПОД ИНСТРУКЦИЕЙ
// =========================================

// Находим позицию приветственного поля (infoRect из WM_PAINT)
// Для этого получаем координаты области, где будет рисоваться инструкция
    RECT rcClient;
    GetClientRect(hWnd, &rcClient);

    int rightPanelStartX = VERTICAL_SPLIT_POS + 20;
    rightPanelWidth = rcClient.right - VERTICAL_SPLIT_POS - 40;
    int infoWidth = 340;
    int infoHeight = 400;  // Примерная высота инструкции

    int infoLeft = rightPanelStartX + (rightPanelWidth - infoWidth) / 2;
    int infoTop = 300;  // Та же позиция, что и в WM_PAINT

    // Позиция под инструкцией
    int inputFieldY = infoTop + infoHeight - 75;
    int inputFieldWidth = 200;
    buttonWidth = 100;
    gap = 15;
    totalWidth = inputFieldWidth + gap + buttonWidth;
    int startX_input = infoLeft + (infoWidth - totalWidth) / 2;

    // Текстовое поле для ввода
    hAnswerEdit = CreateWindowEx(
        WS_EX_CLIENTEDGE,
        L"EDIT",
        L"",
        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
        startX_input, inputFieldY, inputFieldWidth, 35,
        hWnd, (HMENU)5002, hInstance, nullptr
    );
    ApplyRoundedCorners(hAnswerEdit, 10);

    // Кнопка "Пройти"
// Кнопка "Пройти"
    hPassButton = CreateWindow(L"BUTTON", L"Пройти",
        WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,  // ← BS_OWNERDRAW вместо BS_PUSHBUTTON
        startX_input + inputFieldWidth + gap, inputFieldY, buttonWidth, 35,
        hWnd, (HMENU)5003, hInstance, nullptr
    );
    ApplyRoundedCorners(hPassButton, 10);

    SyncAnswerControlsVisibility();

    // В CreateStartWindow, после создания кнопок статус/компилировать:

// ========== СОЗДАНИЕ ПАНЕЛИ РЕЗУЛЬТАТОВ ==========
// Определяем позицию: правая секция, под кнопками
    int compileButtonY = visualAreaY + visualAreaHeight + 20;  // ← не используется
    int resultPanelHeight = 200;
    int resultPanelY = compileButtonY + btnHeight + 20;

    HWND hResultPanel = CreateWindow(L"STATIC", L"",
        WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN,
        rightPanelX, resultPanelY, rightPanelWidth, resultPanelHeight,
        hWnd, (HMENU)ID_RESULT_PANEL, hInstance, nullptr);

    // Регистрируем класс для панели результата
    static bool resultPanelRegistered = false;
    if (!resultPanelRegistered) {
        WNDCLASS wc = {};
        wc.lpfnWndProc = ResultPanelProc;
        wc.hInstance = hInstance;
        wc.lpszClassName = L"ResultPanelClass";
        wc.hbrBackground = nullptr;
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        RegisterClass(&wc);
        resultPanelRegistered = true;
    }

    // Создаём дочернее окно для отображения результата
    HWND hResultDisplay = CreateWindow(L"ResultPanelClass", L"",
        WS_CHILD | WS_VISIBLE,
        0, 0, rightPanelWidth, resultPanelHeight,
        hResultPanel, nullptr, hInstance, nullptr);


     
    // ========== СОЗДАНИЕ ПАНЕЛИ ЛОГОВ ========== WM_USER + 1
    int logPanelY = resultPanelY + resultPanelHeight + 10;
    int logPanelHeight = rcMain.bottom - logPanelY - 20;

    HWND hLogPanel = CreateWindow(L"STATIC", L"",
        WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN,
        leftPanelX, logPanelY, leftPanelWidth, logPanelHeight,
        hWnd, (HMENU)ID_LOG_PANEL, hInstance, nullptr);



    // Регистрируем класс для панели логов
    static bool logPanelRegistered = false;
    if (!logPanelRegistered) {
        WNDCLASS wc = {};
        wc.lpfnWndProc = LogPanelProc;
        wc.hInstance = hInstance;
        wc.lpszClassName = L"LogPanelClass";
        wc.hbrBackground = nullptr;
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        RegisterClass(&wc);
        logPanelRegistered = true;
    }
    
    // Создаём дочернее окно для отображения логов
    HWND hLogDisplay = CreateWindow(L"LogPanelClass", L"",
        WS_CHILD | WS_VISIBLE | WS_VSCROLL,
        0, 0, leftPanelWidth, logPanelHeight,
        hLogPanel, nullptr, hInstance, nullptr);

    // После создания hResultDisplay
    if (hResultDisplay) {
        OutputDebugString(L"✅ Панель результата создана\n");
    }
    else {
        OutputDebugString(L"❌ ОШИБКА: панель результата НЕ создана\n");
    }

    // После создания hLogDisplay
    if (hLogDisplay) {
        OutputDebugString(L"✅ Панель логов создана\n");
    }
    else {
        OutputDebugString(L"❌ ОШИБКА: панель логов НЕ создана\n");
    }

    // Сохраняем хендлы в глобальные переменные
    g_hLogPanel = hLogDisplay;

    // Настраиваем шрифт для лучшего вида
    HFONT hFont = CreateFontW(14, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, VARIABLE_PITCH, L"Segoe UI");


    


    ShowWindow(hWnd, SW_SHOW);
    UpdateWindow(hWnd);

    return hWnd;
}

// Функция для создания скругленных кнопок WM_SIZE
void MakeRoundButton1(HWND hBtn, int radius)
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

// ========== ОКОННАЯ ПРОЦЕДУРА ДЛЯ ПАНЕЛИ ЛОГОВ ========== hTableNameLabel  !!!!!

LRESULT CALLBACK LogPanelProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);

        RECT rect;
        GetClientRect(hWnd, &rect);

        // Чёрный фон
        HBRUSH hBlack = CreateSolidBrush(RGB(30, 30, 30));
        FillRect(hdc, &rect, hBlack);
        DeleteObject(hBlack);

        // Создаём шрифт
        HFONT hFont = CreateFont(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, FIXED_PITCH, L"Consolas");
        HFONT oldFont = (HFONT)SelectObject(hdc, hFont);

        SetBkMode(hdc, TRANSPARENT);

        int y = 5;
        for (const auto& log : g_currentLogs) {
            // Выбираем цвет в зависимости от уровня StartWndProc    ID_BACK_HOME
            COLORREF textColor;
            switch (log.level) {
            case LogLevel::LOG_INFO:    textColor = RGB(100, 200, 100); break;
            case LogLevel::LOG_WARNING: textColor = RGB(255, 200, 100); break;
            case LogLevel::LOG_ERROR:   textColor = RGB(255, 100, 100); break;
            default: textColor = RGB(255, 255, 255);
            }

            SetTextColor(hdc, textColor);

            RECT textRect = { 5, y, rect.right - 5, y + 20 };
            DrawTextW(hdc, log.text.c_str(), -1, &textRect, DT_LEFT | DT_TOP);
            y += 18;

            if (y > rect.bottom) break;
        }

        SelectObject(hdc, oldFont);
        DeleteObject(hFont);

        EndPaint(hWnd, &ps);
        return 0;
    }
    case WM_LBUTTONDOWN:
        // Поглощаем клик, чтобы не уходил в родительское окно
        return 0;


    case WM_ERASEBKGND:
        return 1;  // чтобы не мерцало

    default:
        return DefWindowProc(hWnd, msg, wParam, lParam);
    }
}

// ========== ОКОННАЯ ПРОЦЕДУРА ДЛЯ ПАНЕЛИ РЕЗУЛЬТАТА ==========

LRESULT CALLBACK ResultPanelProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    static std::wstring resultText;

    switch (msg) {
    case WM_USER + 100: {
        std::wstring* pNewText = (std::wstring*)lParam;
        if (pNewText) {
            resultText = *pNewText;
            delete pNewText;  // ← ВАЖНО: удаляем!
            InvalidateRect(hWnd, NULL, TRUE);
        }
        return 0;
    }

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);

        RECT rect;
        GetClientRect(hWnd, &rect);

        // Тёмный фон
        HBRUSH hDark = CreateSolidBrush(RGB(40, 40, 45));
        FillRect(hdc, &rect, hDark);
        DeleteObject(hDark);

        // Шрифт
        HFONT hFont = CreateFont(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, FIXED_PITCH, L"Consolas");
        HFONT oldFont = (HFONT)SelectObject(hdc, hFont);

        SetTextColor(hdc, RGB(220, 220, 220));
        SetBkMode(hdc, TRANSPARENT);

        RECT textRect = { 10, 10, rect.right - 10, rect.bottom - 10 };
        DrawTextW(hdc, resultText.c_str(), -1, &textRect, DT_LEFT | DT_TOP);

        SelectObject(hdc, oldFont);
        DeleteObject(hFont);

        EndPaint(hWnd, &ps);
        return 0;
    }

    default:
        return DefWindowProc(hWnd, msg, wParam, lParam);
    }
}


// Потоковая функция для асинхронного вызова ИИ
// Потоковая функция для асинхронного вызова ИИ
DWORD WINAPI AIAssistantThread(LPVOID lpParam) {
    AIResultData* pData = (AIResultData*)lpParam;

    if (!pData) {
        return 1;
    }

    AIAnalysisResult result;
    result.aiProcessed = false;

    try {
        // Выполняем запрос к ИИ
        result = g_AIAssistant.AnalyzeQuery(pData->originalQuery);
    }
    catch (const std::exception& e) {
        result.syntaxErrors = L"Исключение: " + Utf8ToWstring(e.what());
        result.aiProcessed = false;
    }
    catch (...) {
        result.syntaxErrors = L"Неизвестная ошибка при обращении к ИИ";
        result.aiProcessed = false;
    }

    // Копируем результат
    AIResultData* pResult = new AIResultData();
    pResult->result = result;
    pResult->hTargetWnd = pData->hTargetWnd;
    pResult->originalQuery = pData->originalQuery;

    // Отправляем сообщение в UI-поток
    PostMessage(pData->hTargetWnd, WM_AI_RESULT, 0, (LPARAM)pResult);

    delete pData;
    return 0;
}

LRESULT CALLBACK StartWndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
    static HWND hButtonNickname = nullptr;
    static HBRUSH hBrushEdit = nullptr;
    static HBRUSH hBrushButton = nullptr;
    static Image* backgroundImage = nullptr;

    switch (message) {
    case WM_CREATE: {
        ApplyRoundedCorners(hWnd, 25);
        //SetWindowLong(hWnd, GWL_EXSTYLE, GetWindowLong(hWnd, GWL_EXSTYLE) | WS_EX_LAYERED);
        //SetLayeredWindowAttributes(hWnd, 0, 255, LWA_ALPHA);

        // 🔥 СОЗДАЕМ КНОПКУ КАК В ГЛАВНОМ МЕНЮ (такой же размер и стиль)
        hButtonNickname = CreateWindowW(L"BUTTON", L"Никнейм (ФИО)",
            WS_CHILD | WS_VISIBLE | BS_OWNERDRAW | WS_DISABLED,  // ← WS_DISABLED для серого фона WM_DRAWITEM 
            1075, 25, 200, 25,  // ← ИЗМЕНИЛ ВЫСОТУ С 30 НА 50 (как в главном меню)
            hWnd, (HMENU)IDM_NICKNAME, hInstance, nullptr);

        // Устанавливаем текст кнопки
        if (isAuthorized && currentUser.userID > 0)
        {
            wchar_t buttonText[200];
            swprintf_s(buttonText, L"%s (ID: %d)", currentUser.nickname.c_str(), currentUser.userID);
            SetWindowText(hButtonNickname, buttonText);
        }
        else
        {
            SetWindowText(hButtonNickname, L"Авторизация");
        }

        MakeRoundButton1(hButtonNickname, 15);  // ← радиус как в главном меню ID_COMPILE

        g_commandUsed.resize(g_sqlCommands.size(), false);
        hBrushButton = CreateSolidBrush(RGB(255, 165, 0));
        hBrushEdit = CreateSolidBrush(RGB(192, 192, 192));

        // Загрузка фонового изображения
// Загрузка фонового изображения
        // Временно отключаем для GDI+ WM_LBUTTONDOWN
#ifdef new
#undef new
#endif


        backgroundImage = new Gdiplus::Image(L"black_k.jpg");

        // Восстанавливаем, если нужно WM_DRAWITEM
#ifdef _DEBUG
#define new DBG_NEW
#endif

        if (backgroundImage->GetLastStatus() != Gdiplus::Ok) {
            delete backgroundImage;
            backgroundImage = nullptr;
        }

        HWND hTest = GetDlgItem(hWnd, 5050);
        if (hTest) {
            DEBUG_TRACE(L"⚠️ ВНИМАНИЕ: Найден контрол с ID=5050 (кнопка закрытия)!");
        }

        hTest = GetDlgItem(hWnd, 5001);
        if (hTest) {
            DEBUG_TRACE(L"⚠️ ВНИМАНИЕ: Найден контрол с ID=5001!");
        }

        break;
    }

                  // В обработчике сообщений StartWndProc, перед case WM_COMMAND, исправьте:

                  
     // В обработчике сообщений StartWndProc добавьте: WM_AI_RESULT !!!!!
    case WM_UPDATE_USER_START:
    {
        if (hButtonNickname && IsWindow(hButtonNickname))
        {
            if (isAuthorized && currentUser.userID > 0)
            {
                wchar_t buttonText[200];
                swprintf_s(buttonText, L"%s (ID: %d)", currentUser.nickname.c_str(), currentUser.userID);
                SetWindowText(hButtonNickname, buttonText);
                InvalidateRect(hButtonNickname, NULL, TRUE);
            }
            else
            {
                SetWindowText(hButtonNickname, L"Авторизация");
                InvalidateRect(hButtonNickname, NULL, TRUE);
            }
        }
        return 0;
    }

    case WM_USER + 1:
    {
        g_currentComplexityID = (int)wParam;
        if (lParam) {
            g_currentTableName = (const wchar_t*)lParam;
        }
        return 0;
    }


    case WM_SIZE: {
        RECT rect;
        GetClientRect(hWnd, &rect);

        int leftPanelWidth = VERTICAL_SPLIT_POS - 40;
        int leftPanelX = 20;
        int rightPanelX = VERTICAL_SPLIT_POS + 20;
        int rightPanelWidth = rect.right - VERTICAL_SPLIT_POS - 40;

        // Кнопка никнейма
        if (hButtonNickname && IsWindow(hButtonNickname)) {
            SetWindowPos(hButtonNickname, nullptr, 1075, 25, 200, 25, SWP_NOZORDER);
        }

        // Кнопки навигации (Prev, Level, Next) - в правой секции hTableLabel 
        if (hCenterButtonPrev && IsWindow(hCenterButtonPrev)) {
            SetWindowPos(hCenterButtonPrev, nullptr, rightPanelX + 20, 30, 50, 40, SWP_NOZORDER);
        }
        if (hCenterButtonLevel && IsWindow(hCenterButtonLevel)) {
            SetWindowPos(hCenterButtonLevel, nullptr, rightPanelX + 80, 30, 180, 40, SWP_NOZORDER);
        }
        if (hCenterButtonNext && IsWindow(hCenterButtonNext)) {
            SetWindowPos(hCenterButtonNext, nullptr, rightPanelX + 270, 30, 50, 40, SWP_NOZORDER);
        }

        // Поле задания (правая секция)
        if (hCenterEdit && IsWindow(hCenterEdit)) {
            SetWindowPos(hCenterEdit, nullptr,
                rightPanelX + 20, 85,
                rightPanelWidth - 40, 150,
                SWP_NOZORDER);
        }

        // ========== ВИЗУАЛЬНЫЙ КОНСТРУКТОР (левая секция) ========== ГДЕ
        int btnHeightForOffset = 45;
        int bottomOffset = btnHeightForOffset + 50;  // место под кнопки
        int visualAreaY = 20;
        int visualAreaHeight = rect.bottom - visualAreaY - bottomOffset;

        if (hVisualQueryArea && IsWindow(hVisualQueryArea)) {
            SetWindowPos(hVisualQueryArea, nullptr,
                leftPanelX, visualAreaY,
                leftPanelWidth, visualAreaHeight,
                SWP_NOZORDER);
        }
        if (hVisualWindow && IsWindow(hVisualWindow)) {
            SetWindowPos(hVisualWindow, nullptr,
                0, 0,
                leftPanelWidth, visualAreaHeight,
                SWP_NOZORDER);
        }

        // ========== КНОПКИ СТАТУС И ПРОВЕРИТЬ (под конструктором, в левой секции) ==========
        if (hCenterButtonStatus && IsWindow(hCenterButtonStatus)) {
            int btnWidth = 150;
            int btnHeight = 45;
            int spacing = 15;
            int totalWidth = btnWidth * 2 + spacing;
            int startX = leftPanelX + (leftPanelWidth - totalWidth) / 2;
            int btnY = visualAreaY + visualAreaHeight + 20;

            SetWindowPos(hCenterButtonStatus, nullptr,
                startX, btnY, btnWidth, btnHeight, SWP_NOZORDER);
            SetWindowPos(hCenterButtonCompile, nullptr,
                startX + btnWidth + spacing, btnY, btnWidth, btnHeight, SWP_NOZORDER);
        }

        // ========== ПАНЕЛЬ РЕЗУЛЬТАТОВ (правая секция) ==========
        if (hCenterButtonStatus && IsWindow(hCenterButtonStatus)) {
            int btnY = 260;  // позиция кнопок в правой секции (уже не нужна, но оставим для других элементов)
            int btnHeight = 45;
            int resultPanelY = btnY + btnHeight + 20;
            int resultPanelHeight = 200;

            HWND hResultPanel = GetDlgItem(hWnd, ID_RESULT_PANEL);
            if (hResultPanel && IsWindow(hResultPanel)) {
                SetWindowPos(hResultPanel, nullptr,
                    rightPanelX, resultPanelY, rightPanelWidth, resultPanelHeight,
                    SWP_NOZORDER);

                HWND hResultChild = GetWindow(hResultPanel, GW_CHILD);
                if (hResultChild && IsWindow(hResultChild)) {
                    SetWindowPos(hResultChild, nullptr,
                        0, 0, rightPanelWidth, resultPanelHeight, SWP_NOZORDER);
                }
            }
        }

        // ========== ПАНЕЛЬ ЛОГОВ (левая секция, под кнопками) ========== hTableLabel 
        if (hCenterButtonStatus && IsWindow(hCenterButtonStatus)) {
            RECT btnRect;
            GetWindowRect(hCenterButtonStatus, &btnRect);
            ScreenToClient(hWnd, (LPPOINT)&btnRect);
            ScreenToClient(hWnd, (LPPOINT)&btnRect + 1);

            int logPanelY = btnRect.bottom + 10;
            int logPanelHeight = rect.bottom - logPanelY - 20;

            HWND hLogPanel = GetDlgItem(hWnd, ID_LOG_PANEL);
            if (hLogPanel && IsWindow(hLogPanel)) {
                SetWindowPos(hLogPanel, nullptr,
                    leftPanelX, logPanelY, leftPanelWidth, logPanelHeight,
                    SWP_NOZORDER);

                HWND hLogChild = GetWindow(hLogPanel, GW_CHILD);
                if (hLogChild && IsWindow(hLogChild)) {
                    SetWindowPos(hLogChild, nullptr,
                        0, 0, leftPanelWidth, logPanelHeight, SWP_NOZORDER);
                }
            }
        }

        break;
    }
                






    case WM_ERASEBKGND:
        return 1;


        // Добавьте в StartWndProc после существующих обработчиков
    case WM_KEYDOWN:
        if ((wParam == 'R' || wParam == 'r' || wParam == 'E' || wParam == 'e') &&
            hVisualWindow && IsWindow(hVisualWindow)) {
            HWND hFocus = GetFocus();
            if (hFocus == hVisualWindow || IsChild(hVisualWindow, hFocus)) {
                SendMessage(hVisualWindow, WM_KEYDOWN, wParam, lParam);
                return 0;
            }
        }
        break;


    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);
        RECT rect;
        GetClientRect(hWnd, &rect);

        // ========== 1. СНАЧАЛА РИСУЕМ ФОН ==========
        if (backgroundImage && backgroundImage->GetLastStatus() == Ok) {
            Graphics graphics(hdc);
            UINT imgWidth = backgroundImage->GetWidth();
            UINT imgHeight = backgroundImage->GetHeight();
            if (imgWidth > 0 && imgHeight > 0) {
                float scaleWidth = (float)rect.right / imgWidth;
                float scaleHeight = (float)rect.bottom / imgHeight;
                float scale = max(scaleWidth, scaleHeight);
                UINT newWidth = (UINT)(imgWidth * scale);
                UINT newHeight = (UINT)(imgHeight * scale);
                int offsetX = (rect.right - newWidth) / 2;
                int offsetY = (rect.bottom - newHeight) / 2;
                RectF destRect((float)offsetX, (float)offsetY, (float)newWidth, (float)newHeight);
                graphics.DrawImage(backgroundImage, destRect);
            }
        }
        else {
            HBRUSH hBrush = CreateSolidBrush(RGB(192, 192, 192));
            HRGN hRgn = CreateRoundRectRgn(0, 0, rect.right, rect.bottom, 25, 25);
            SelectClipRgn(hdc, hRgn);
            FillRect(hdc, &rect, hBrush);
            SelectClipRgn(hdc, NULL);
            DeleteObject(hRgn);
            DeleteObject(hBrush);
        }

        // ========== 2. ВЕРТИКАЛЬНАЯ ЧЕРТА ==========
        HPEN hPen = CreatePen(PS_SOLID, 2, RGB(100, 100, 100));
        HGDIOBJ oldPen = SelectObject(hdc, hPen);
        MoveToEx(hdc, VERTICAL_SPLIT_POS, 0, nullptr);
        LineTo(hdc, VERTICAL_SPLIT_POS, rect.bottom);
        SelectObject(hdc, oldPen);
        DeleteObject(hPen);

        // ========== 3. ПРИВЕТСТВСТВЕННОЕ ПОЛЕ (ПОД ЗАДАЧЕЙ, БЕЗ РАМКИ) ==========
         // ========== 3. ПРИВЕТСТВСТВЕННОЕ ПОЛЕ (ПОД ЗАДАЧЕЙ, БЕЗ РАМКИ) ==========
        int rightPanelStartX = VERTICAL_SPLIT_POS + 20;
        int rightPanelWidth = rect.right - VERTICAL_SPLIT_POS - 40;

        // ПОЛУЧАЕМ ПОЛЕ ЗАДАЧИ И ЕГО КООРДИНАТЫ
        RECT taskRect;
        GetWindowRect(hCenterEdit, &taskRect);
        ScreenToClient(hWnd, (LPPOINT)&taskRect);
        ScreenToClient(hWnd, (LPPOINT)&taskRect + 1);

        // ШИРИНА = ШИРИНЕ ПОЛЯ ЗАДАЧИ
        int infoWidth = taskRect.right - taskRect.left;
        int infoHeight = 200;

        // ЛЕВАЯ ГРАНИЦА = ЛЕВОЙ ГРАНИЦЕ ПОЛЯ ЗАДАЧИ
        int infoLeft = taskRect.left;

        // Y = НИЖНЯЯ ГРАНИЦА ПОЛЯ ЗАДАЧИ + 150px
        int infoTop = taskRect.bottom + 10;

        RECT infoRect = {
            infoLeft,
            infoTop,
            infoLeft + infoWidth,
            infoTop + infoHeight
        };

        // ТОЛЬКО ФОН (без рамки)
        HBRUSH hInfoBg = CreateSolidBrush(RGB(0, 0, 0));
        FillRect(hdc, &infoRect, hInfoBg);
        DeleteObject(hInfoBg);

        // Текст
        SetTextColor(hdc, RGB(220, 220, 220));
        SetBkMode(hdc, TRANSPARENT);

        HFONT hInfoFont = CreateFontW(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, VARIABLE_PITCH, L"Segoe UI");
        HFONT oldInfoFont = (HFONT)SelectObject(hdc, hInfoFont);

        // Получаем высоту строки
        TEXTMETRIC tm;
        GetTextMetrics(hdc, &tm);
        int lineHeight = tm.tmHeight;  // Без дополнительного интервала (плотно)

        RECT textRect = infoRect;
        textRect.left += 15;
        textRect.top += 10;
        textRect.right -= 10;
        textRect.bottom -= 10;

        const wchar_t* welcomeInfo =
            L"📖 КАК ПОЛЬЗОВАТЬСЯ ТРЕНАЖЁРОМ:\n\n"
            L"1️⃣ Авторизуйтесь\n"
            L"   Нажмите кнопку 'Авторизоваться' в правом верхнем углу. Введите никнейм и пароль или зарегистрируйтесь\n\n"
            L"2️⃣ Выберите уровень\n"
            L"   Нажмите 'Выбор раздела' в главном меню. Выберите раздел (1-3), задачу (1-20) и приступайте к выполнению заданий\n"
            L"   Разделы 4 и 5 открываются по особым требованиям, указанным в меню разделов\n\n"
            L"3️⃣ Соберите запрос\n"
            L"   Используйте визуальный конструктор блоков. Правой кнопкой мыши добавьте блоки команд и полей\n\n"
            L"4️⃣ Проверьте запрос\n"
            L"   Нажмите кнопку 'Проверить'. Получите результат выполнения в виде таблицы\n\n"
            L"5️⃣ Управление заданиями\n"
            L"   Стрелки ← и → - переключение задач. Кнопка 'Главная' - возврат в главное меню\n\n"
            L"💡 СОВЕТЫ:\n"
            L"   • Кастомные блоки редактируйте клавишей E\n"
            L"   • Блоки удаляйте клавишей R (кроме ВЫБРАТЬ* и END)\n"
            L"   • Масштабирование - Ctrl + колесо мыши\n"
            L"   • Перетаскивание блоков - зажмите левую кнопку мыши";

        // Рисуем текст построчно
        const wchar_t* p = welcomeInfo;
        const wchar_t* start = p;
        int y = textRect.top;

        while (*p) {
            if (*p == L'\n') {
                int len = (int)(p - start);
                if (len > 0) {
                    TextOutW(hdc, textRect.left, y, start, len);
                }
                y += lineHeight;
                start = p + 1;
            }
            p++;
        }
        // Последняя строка
        if (p > start) {
            TextOutW(hdc, textRect.left, y, start, (int)(p - start));
        }

        SelectObject(hdc, oldInfoFont);
        DeleteObject(hInfoFont);

        EndPaint(hWnd, &ps);
        return 0;
    }










case WM_CTLCOLOREDIT: {
    HDC hdc = (HDC)wParam;
    HWND hwndEdit = (HWND)lParam;

    if (hwndEdit == hCenterEdit) {
        SetTextColor(hdc, RGB(255, 165, 0));  // Оранжевый текст
        SetBkColor(hdc, RGB(0, 0, 0));        // Чёрный фон ← ДОБАВИТЬ
        static HBRUSH hBlackBrush = CreateSolidBrush(RGB(0, 0, 0));
        return (INT_PTR)hBlackBrush;
    }

    // Для других полей редактирования
    SetTextColor(hdc, RGB(0, 0, 0));
    SetBkColor(hdc, RGB(255, 255, 255));
    static HBRUSH hWhiteBrush = CreateSolidBrush(RGB(255, 255, 255));
    return (INT_PTR)hWhiteBrush;
}

    case WM_CTLCOLORBTN: {
        HDC hdcBtn = (HDC)wParam;
        SetBkMode(hdcBtn, TRANSPARENT);
        SetTextColor(hdcBtn, RGB(0, 0, 0));

        // Используем стандартную кисть для кнопок
        return (INT_PTR)GetStockObject(LTGRAY_BRUSH);
    }

    case WM_COMMAND: {
        int wmId = LOWORD(wParam);
        HWND hCtrl = (HWND)lParam;

        wchar_t cmdDebug[512];
        wsprintf(cmdDebug, L"🔵 WM_COMMAND: ID=%d, отправитель HWND=%p\n", wmId, hCtrl);
        OutputDebugString(cmdDebug);
        switch (LOWORD(wParam)) {

        case ID_BACK_HOME:
        {
            DEBUG_TRACE(L"Нажата кнопка Главная");

            // 1. Уничтожаем окно визуального конструктора
            if (hVisualWindow && IsWindow(hVisualWindow)) {
                DestroyWindow(hVisualWindow);
                hVisualWindow = nullptr;
            }

            // 2. Уничтожаем панель визуального конструктора
            if (hVisualQueryArea && IsWindow(hVisualQueryArea)) {
                DestroyWindow(hVisualQueryArea);
                hVisualQueryArea = nullptr;
            }

            // 3. Очищаем данные
            g_visualNodes.clear();
            g_nodeConnections.clear();

            // 4. Показываем главное окно
            if (hMainWindow && IsWindow(hMainWindow)) {
                ShowWindow(hMainWindow, SW_SHOW);
                SetForegroundWindow(hMainWindow);
            }

            // 5. Уничтожаем окно тренажёра (вместо скрытия)
            if (hStartWindow && IsWindow(hStartWindow)) {
                DestroyWindow(hStartWindow);
                hStartWindow = nullptr;
            }

            return 0;
        }

        case 5003:  // Кнопка "Пройти"
        {
            OutputDebugString(L"🔵 Кнопка Пройти нажата!\n");

            if (hAnswerEdit && IsWindow(hAnswerEdit)) {
                wchar_t answer[256];
                GetWindowTextW(hAnswerEdit, answer, 256);

                std::wstring studentKey = answer;

                // Удаляем пробелы
                size_t start = studentKey.find_first_not_of(L" \t\n\r");
                size_t end = studentKey.find_last_not_of(L" \t\n\r");
                if (start != std::wstring::npos && end != std::wstring::npos) {
                    studentKey = studentKey.substr(start, end - start + 1);
                }

                // Проверка длины
                if (studentKey.length() != 8) {
                    MessageBoxW(hWnd, L"Ключ должен быть 8 символов!", L"Ошибка", MB_ICONWARNING);
                    return 0;
                }

                // Проверка символов
                bool valid = true;
                for (wchar_t c : studentKey) {
                    if (!((c >= L'A' && c <= L'Z') || (c >= L'0' && c <= L'9'))) {
                        valid = false;
                        break;
                    }
                }

                if (!valid) {
                    MessageBoxW(hWnd, L"Ключ может содержать только буквы A-Z и цифры 0-9!", L"Ошибка", MB_ICONWARNING);
                    return 0;
                }

                // Проверка авторизации
                if (!isAuthorized || currentUser.userID <= 0) {
                    MessageBoxW(hWnd, L"Сначала авторизуйтесь!", L"Ошибка", MB_ICONERROR);
                    return 0;
                }

                // Получаем текущую задачу и её HashKey
                TaskData currentTask = GetTaskByIDAndComplexity(g_currentTaskID, g_currentComplexityID);

                // 🆕 НОВАЯ ПРОВЕРКА: генерируем ожидаемый ключ студента
                std::wstring expectedStudentKey = GenerateStudentKey(currentTask.hashKey, currentUser.userID);

                // Сравниваем введённый ключ с ожидаемым
                if (expectedStudentKey != studentKey) {
                    MessageBoxW(hWnd, L"Неверный ключ для текущей задачи и пользователя!", L"Ошибка", MB_ICONERROR);
                    return 0;
                }

                // Проверяем, не выполнена ли уже задача
                if (IsTaskCompletedByUser(currentUser.userID, g_currentTaskID, g_currentComplexityID)) {
                    MessageBoxW(hWnd, L"Эта задача уже выполнена!", L"Информация", MB_ICONINFORMATION);
                    return 0;
                }

                // Отмечаем задачу как выполненную
                int earnedScore = GetTaskScore(g_currentTaskID, g_currentComplexityID);
                if (earnedScore == 0) earnedScore = 10;

                if (MarkTaskCompleted(currentUser.userID, g_currentTaskID, g_currentComplexityID, earnedScore)) {
                    SetWindowTextW(hAnswerEdit, L"");
                    SyncAnswerControlsVisibility();
                    UpdateStatusButton();

                    if (hCenterButtonStatus && IsWindow(hCenterButtonStatus)) {
                        InvalidateRect(hCenterButtonStatus, NULL, TRUE);
                        UpdateWindow(hCenterButtonStatus);
                    }

                    wchar_t msg[256];
                    wsprintf(msg, L"✅ Задача %d успешно выполнена!", g_currentTaskID);
                    MessageBoxW(hWnd, msg, L"Успех", MB_ICONINFORMATION);

                    InvalidateRect(hWnd, NULL, TRUE);
                    UpdateWindow(hWnd);
                    if (hVisualWindow) InvalidateRect(hVisualWindow, NULL, TRUE);
                }
            }
            return 0;
        }


        case WM_AI_RESULT:
        {
            OutputDebugString(L"=== WM_AI_RESULT получен ===\n");

            AIResultData* pResult = (AIResultData*)lParam;
            if (!pResult) {
                OutputDebugString(L"❌ pResult == NULL\n");
                return 0;
            }

            AIAnalysisResult& aiResult = pResult->result;

            // Формируем текст для средней колонки
            std::wstring errorsText;
            if (aiResult.aiProcessed) {
                if (!aiResult.isSyntaxValid && !aiResult.syntaxErrors.empty()) {
                    errorsText = L"❌ ОШИБКИ СИНТАКСИСА (ИИ):\n" + aiResult.syntaxErrors + L"\n\n";
                }
                else if (aiResult.isSyntaxValid) {
                    errorsText = L"✅ СИНТАКСИС ВЕРЕН (ИИ)\n\n";
                }

                if (!aiResult.recommendation.empty()) {
                    errorsText += L"💡 РЕКОМЕНДАЦИИ ИИ:\n" + aiResult.recommendation + L"\n\n";
                }

                if (!aiResult.explanation.empty()) {
                    errorsText += L"📖 ОБЪЯСНЕНИЕ ИИ:\n" + aiResult.explanation;
                }
            }
            else {
                errorsText = L"⚠️ ИИ-ПОМОЩНИК НЕ ДОСТУПЕН\n\n" + aiResult.syntaxErrors;
            }

            // Нужно обновить уже открытое диалоговое окно
            // Для этого нужно найти окно ResultDialogClass и обновить в нём текст WM_RBUTTONDOWN
            HWND hResultDlg = FindWindow(L"ResultDialogClass", NULL);
            if (hResultDlg && IsWindow(hResultDlg)) {
                // Обновляем среднюю колонку
                HWND hEditErrors = GetDlgItem(hResultDlg, ID_RESULT_ERRORS);
                if (hEditErrors && IsWindow(hEditErrors)) {
                    ColorizeRichEdit(hEditErrors, errorsText, true);
                }
            }

            delete pResult;
            return 0;
        }



        case ID_COMPILE:
        {
            OutputDebugString(L"=== ID_COMPILE НАЧАЛО ===\n");

            try {
                ClearLogs(); 
                g_whereSemanticError = false;  // ← ДОБАВИТЬ ЭТУ СТРОКУ! HASHKEY
                AddLogMessage(LogLevel::LOG_INFO, L"=== НАЧАЛО КОМПИЛЯЦИИ ===", -1, -1);

                // 1. Получаем запросы
                std::wstring original1CQuery = GetOriginal1CQuery();
                std::wstring sqlQuery = TranslateToSQL();
                // 🔥 🔥 🔥 СЮДА ВСТАВЬТЕ ЭТОТ БЛОК 🔥 🔥 🔥
                   // ========== ОТЛАДКА: ВЫВОДИМ ВАШ ЗАПРОС ==========
                OutputDebugString(L"\n╔══════════════════════════════════════════════════════════════════╗\n");
                OutputDebugString(L"║                     ВАШ ЗАПРОС (1С)                              ║\n");
                OutputDebugString(L"╚══════════════════════════════════════════════════════════════════╝\n");
                OutputDebugString((L"\n" + original1CQuery + L"\n").c_str());

                OutputDebugString(L"\n╔══════════════════════════════════════════════════════════════════╗\n");
                OutputDebugString(L"║                     ВАШ ЗАПРОС (SQL)                             ║\n");
                OutputDebugString(L"╚══════════════════════════════════════════════════════════════════╝\n");
                OutputDebugString((L"\n" + sqlQuery + L"\n").c_str());
                // ========== КОНЕЦ БЛОКА ОТЛАДКИ ==========

                // 2. Переменные для результатов
                std::vector<std::wstring> realColumnNames;
                std::vector<std::vector<std::wstring>> realTableData;
                std::wstring sqlError;
                bool sqlExecuted = false;

                // 3. ВЫПОЛНЯЕМ SQL
                std::wstring middleColumnMessage;
                std::wstring taskHashKey;
                int similarity = 0;
                ValidationResult validation;
                ReferenceQuery ref;

                if (!sqlQuery.empty() && sqlQuery != L";") {
                    std::string sqlUtf8 = WstringToUtf8(sqlQuery);
                    sqlite3* db = nullptr;

                    if (sqlite3_open("MainDataBase.db", &db) == SQLITE_OK) {
                        sqlite3_stmt* stmt = nullptr;
                        int result = sqlite3_prepare_v2(db, sqlUtf8.c_str(), -1, &stmt, nullptr);

                        if (result == SQLITE_OK) {
                            AddLogMessage(LogLevel::LOG_INFO, L"✅ SQL-синтаксис корректен", -1, -1);
                            sqlExecuted = true;

                            int colCount = sqlite3_column_count(stmt);
                            for (int i = 0; i < colCount; i++) {
                                realColumnNames.push_back(Utf8ToWstring(sqlite3_column_name(stmt, i)));
                            }

                            int rowCount = 0;
                            while (sqlite3_step(stmt) == SQLITE_ROW && rowCount < 20) {
                                std::vector<std::wstring> row;
                                for (int i = 0; i < colCount; i++) {
                                    const void* text = sqlite3_column_text16(stmt, i);
                                    if (text) {
                                        row.push_back(reinterpret_cast<const wchar_t*>(text));
                                    }
                                    else {
                                        row.push_back(L"NULL");
                                    }
                                }
                                realTableData.push_back(row);
                                rowCount++;
                            }
                            AddLogMessage(LogLevel::LOG_INFO, L"📊 Получено " + std::to_wstring(rowCount) + L" записей", -1, -1);





                            // ========== НОВАЯ ПРОВЕРКА ПО СТРУКТУРЕ ==========
                            // 1. Получаем эталонный запрос из БД
                            TaskData currentTaskForCompare = GetTaskByIDAndComplexity(g_currentTaskID, g_currentComplexityID);
                            std::wstring expectedQuery = currentTaskForCompare.query1C;

                            // 2. Парсим эталон
                            ParsedQuery expectedParsed = Parse1CQuery(expectedQuery);
                            if (!expectedParsed.isValid) {
                                AddLogMessage(LogLevel::LOG_ERROR, L"❌ Ошибка парсинга эталона: " + expectedParsed.errorMessage, -1, -1);
                                middleColumnMessage = L"❌ КРИТИЧЕСКАЯ ОШИБКА: Не удалось распарсить эталонный запрос!\n" + expectedParsed.errorMessage;
                            }
                            else {
                                // 3. Парсим запрос пользователя
                                ParsedQuery userParsed = Parse1CQuery(original1CQuery);
                                if (!userParsed.isValid) {
                                    AddLogMessage(LogLevel::LOG_WARNING, L"⚠️ Не удалось распарсить запрос пользователя: " + userParsed.errorMessage, -1, -1);
                                    middleColumnMessage = L"⚠️ НЕ УДАЛОСЬ РАСПАРСИТЬ ВАШ ЗАПРОС!\n" + userParsed.errorMessage;
                                    similarity = 0;
                                }
                                else {
                                    // 4. Сравниваем структуры
                                    std::wstring compareErrors;
                                    bool isPerfectMatch = CompareParsedQueries(expectedParsed, userParsed, compareErrors, similarity);

                                    // ↓↓↓ ДОБАВЬТЕ ЭТИ СТРОКИ ↓↓↓
 // Заполняем поля для отображения в сообщении
                                    ref.selectFields.clear();
                                    for (const auto& field : expectedParsed.selectFields) {
                                        ref.selectFields.push_back(field);
                                    }

                                    validation.userFields.clear();
                                    for (const auto& field : userParsed.selectFields) {
                                        validation.userFields.push_back(field);
                                    }
                                    // ↑↑↑ КОНЕЦ ДОБАВЛЕНИЯ ↑↑↑

                                    if (isPerfectMatch) {
                                        // ✅ ЗАДАЧА РЕШЕНА ВЕРНО!
                                        TaskData currentTask = GetTaskByIDAndComplexity(g_currentTaskID, g_currentComplexityID);

                                        // 🆕 ГЕНЕРИРУЕМ УНИКАЛЬНЫЙ КЛЮЧ ДЛЯ ЭТОГО СТУДЕНТА
                                        std::wstring studentKey = GenerateStudentKey(currentTask.hashKey, currentUser.userID);

                                        middleColumnMessage =
                                            L"═══════════════════════════════════════════════════════════════\n"
                                            L"✅✅✅ ЗАДАЧА РЕШЕНА ВЕРНО! ✅✅✅\n"
                                            L"═══════════════════════════════════════════════════════════════\n\n"
                                            L"🎯 Схожесть с эталоном: " + std::to_wstring(similarity) + L"%\n\n";

                                        if (!studentKey.empty() && studentKey != L"null") {
                                            middleColumnMessage +=
                                                L"🔑🔑🔑 ВАШ УНИКАЛЬНЫЙ КЛЮЧ: " + studentKey + L" 🔑🔑🔑\n\n"
                                                L"═══════════════════════════════════════════════════════════════\n"
                                                L"📝 ИНСТРУКЦИЯ ПО СДАЧЕ ЗАДАЧИ:\n"
                                                L"═══════════════════════════════════════════════════════════════\n"
                                                L"   1. Скопируйте этот ключ (Ctrl+C)\n"
                                                L"   2. Закройте это окно\n"
                                                L"   3. Вставьте ключ в поле 'Пройти' на главном окне\n"
                                                L"   4. Нажмите кнопку 'Пройти'\n\n"
                                                L"✨ Этот ключ уникален для ВАС и не подойдёт другому студенту!\n";
                                        }
                                        else {
                                            middleColumnMessage +=
                                                L"⚠️ Не удалось сгенерировать ключ!\n"
                                                L"   Обратитесь к администратору.\n";
                                        }

                                        AddLogMessage(LogLevel::LOG_INFO, L"✅ ЗАДАЧА РЕШЕНА ВЕРНО! Схожесть: " + std::to_wstring(similarity) + L"%", -1, -1);
                                    }
                                    else if (similarity > 0) {
                                        // ⚠️ ЧАСТИЧНО ПРАВИЛЬНО
                                        middleColumnMessage =
                                            L"═══════════════════════════════════════════════════════════════\n"
                                            L"⚠️ ЗАДАЧА НЕ РЕШЕНА! ⚠️\n"
                                            L"═══════════════════════════════════════════════════════════════\n\n"
                                            L"🎯 Схожесть с эталоном: " + std::to_wstring(similarity) + L"%\n\n"
                                            L"📋 ДЕТАЛИ ОШИБОК:\n"
                                            L"═══════════════════════════════════════════════════════════════\n" +
                                            compareErrors + L"\n"
                                            L"═══════════════════════════════════════════════════════════════\n\n"
                                            L"🔧 ИСПРАВЬТЕ ОШИБКИ И ПОПРОБУЙТЕ СНОВА!\n";

                                        AddLogMessage(LogLevel::LOG_WARNING, L"⚠️ ЗАДАЧА НЕ РЕШЕНА! Схожесть " + std::to_wstring(similarity) + L"%", -1, -1);
                                    }
                                    else {
                                        // ❌ СОВСЕМ НЕ ПРАВИЛЬНО
                                        middleColumnMessage =
                                            L"═══════════════════════════════════════════════════════════════\n"
                                            L"❌❌❌ ЗАДАЧА НЕ РЕШЕНА! ❌❌❌\n"
                                            L"═══════════════════════════════════════════════════════════════\n\n"
                                            L"🎯 Схожесть с эталоном: 0%\n\n"
                                            L"📋 ОШИБКИ:\n"
                                            L"═══════════════════════════════════════════════════════════════\n" +
                                            compareErrors + L"\n"
                                            L"═══════════════════════════════════════════════════════════════\n\n"
                                            L"🔧 ВАШ ЗАПРОС СИЛЬНО ОТЛИЧАЕТСЯ ОТ ЭТАЛОНА!\n"
                                            L"   Проверьте:\n"
                                            L"   • Правильно ли выбраны поля?\n"
                                            L"   • Правильная ли таблица?\n"
                                            L"   • Есть ли нужные блоки (ГДЕ, СОРТИРОВКА)?\n"
                                            L"   • Нет ли лишних блоков?\n";

                                        AddLogMessage(LogLevel::LOG_ERROR, L"❌ ЗАДАЧА НЕ РЕШЕНА! Схожесть 0%", -1, -1);
                                    }
                                }
                            }






                            OutputDebugString(L"\n────────────────────────────────────────────────────────────────────\n");
                            wchar_t simBuf[256];
                            wsprintf(simBuf, L"🎯 СХОЖЕСТЬ С ЭТАЛОНОМ: %d%%\n", similarity);
                            OutputDebugString(simBuf);
                            OutputDebugString(L"────────────────────────────────────────────────────────────────────\n\n");

                            AddLogMessage(LogLevel::LOG_INFO, L"🎯 Схожесть с эталоном: " + std::to_wstring(similarity) + L"%", -1, -1);

                            // ========== ПРОВЕРКА СТРУКТУРЫ ЗАПРОСА ==========
                            if (!ValidateQueryStructure(g_visualNodes, g_currentTaskID, g_currentComplexityID)) {
                                middleColumnMessage =
                                    L"═══════════════════════════════════════════════════════════════\n"
                                    L"❌ ОШИБКА СТРУКТУРЫ ЗАПРОСА!\n"
                                    L"═══════════════════════════════════════════════════════════════\n\n"
                                    L"📋 В запросе присутствуют лишние или отсутствуют обязательные блоки.\n\n"
                                    L"💡 Проверьте:\n"
                                    L"   • Блок ГДЕ - нужен ли он для этой задачи?\n"
                                    L"   • Блок СОРТИРОВАТЬ ПО - требуется ли сортировка?\n"
                                    L"   • Блок ОГРАНИЧИТЬ - нужен ли лимит?\n\n"
                                    L"🔧 Удалите лишние блоки (выделите и нажмите R) или добавьте недостающие.\n";
                                AddLogMessage(LogLevel::LOG_ERROR, L"❌ Ошибка структуры запроса!", -1, -1);
                            }
                            //else if (g_whereSemanticError) {
                            //    middleColumnMessage =
                            //        L"═══════════════════════════════════════════════════════════════\n"
                            //        L"❌❌❌ УСЛОВИЕ WHERE НЕ СООТВЕТСТВУЕТ ЗАДАНИЮ! ❌❌❌\n"
                            //        L"═══════════════════════════════════════════════════════════════\n\n"
                            //        L"📋 Проверьте:\n"
                            //        L"   • Правильное ли поле используется (Отдел, а не Оклад)\n"
                            //        L"   • Правильный ли оператор сравнения (= или !=)\n"
                            //        L"   • Правильное ли значение (\"IT\")\n\n"
                            //        L"🔧 Исправьте условие в блоке ГДЕ и попробуйте снова.\n";
                            //    AddLogMessage(LogLevel::LOG_ERROR, L"❌ Условие WHERE не соответствует заданию!", -1, -1);
                            //}
                            else if (similarity >= 99) {
                                // ✅ ЗАДАЧА РЕШЕНА ВЕРНО!
                                TaskData currentTask = GetTaskByIDAndComplexity(g_currentTaskID, g_currentComplexityID);
                                taskHashKey = currentTask.hashKey;

                                std::wstring studentKey = GenerateStudentKey(currentTask.hashKey, currentUser.userID);

                                middleColumnMessage =
                                    L"═══════════════════════════════════════════════════════════════\n"
                                    L"✅✅✅ ЗАДАЧА РЕШЕНА ВЕРНО! ✅✅✅\n"
                                    L"═══════════════════════════════════════════════════════════════\n\n"
                                    L"🎯 Схожесть с эталоном: " + std::to_wstring(similarity) + L"%\n\n";

                                if (!studentKey.empty() && studentKey != L"null") {
                                    middleColumnMessage +=
                                        L"🔑🔑🔑 ВАШ УНИКАЛЬНЫЙ КЛЮЧ: " + studentKey + L" 🔑🔑🔑\n\n"
                                        L"═══════════════════════════════════════════════════════════════\n"
                                        L"📝 ИНСТРУКЦИЯ ПО СДАЧЕ ЗАДАЧИ:\n"
                                        L"═══════════════════════════════════════════════════════════════\n"
                                        L"   1. Скопируйте этот ключ (Ctrl+C)\n"
                                        L"   2. Закройте это окно\n"
                                        L"   3. Вставьте ключ в поле 'Пройти' на главном окне\n"
                                        L"   4. Нажмите кнопку 'Пройти'\n\n"
                                        L"✨ После успешной сдачи кнопка 'Статус' станет ЗЕЛЁНОЙ!\n";
                                }
                                else {
                                    middleColumnMessage +=
                                        L"⚠️ HashKey для этой задачи отсутствует в базе данных!\n"
                                        L"   Обратитесь к администратору.\n";
                                }

                                AddLogMessage(LogLevel::LOG_INFO, L"✅ ЗАДАЧА РЕШЕНА ВЕРНО! Схожесть: " + std::to_wstring(similarity) + L"%", -1, -1);
                            }
                            else if (similarity > 0) {
                                // ⚠️ ЗАДАЧА НЕ РЕШЕНА, НО ЛОГИКА КОРРЕКТНА (SQL без ошибок)
                                middleColumnMessage =
                                    L"═══════════════════════════════════════════════════════════════\n"
                                    L"⚠️ ЗАДАЧА НЕ РЕШЕНА, НО ЛОГИКА ЗАПРОСА КОРРЕКТНА! ⚠️\n"
                                    L"═══════════════════════════════════════════════════════════════\n\n"
                                    L"📊 Ваш запрос выполнился без синтаксических ошибок.\n"
                                    L"🎯 Схожесть с эталоном: " + std::to_wstring(similarity) + L"%\n\n"
                                    L"═══════════════════════════════════════════════════════════════\n"
                                    L"📋 СРАВНЕНИЕ ПОЛЕЙ:\n"
                                    L"═══════════════════════════════════════════════════════════════\n"
                                    L"✅ Ожидаемые поля: " + VectorToWstring(ref.selectFields) + L"\n"
                                    L"📋 Ваши поля:      " + VectorToWstring(validation.userFields) + L"\n\n"
                                    L"💡 Возможные причины несовпадения:\n"
                                    L"   • Выбраны не все нужные поля\n"
                                    L"   • Добавлены лишние поля\n"
                                    L"   • Неправильный порядок полей\n"
                                    L"   • Отсутствует или лишний блок (ГДЕ, СОРТИРОВКА, ЛИМИТ)\n\n"
                                    L"🔧 Рекомендации:\n"
                                    L"   • Сравните свои поля с эталоном\n"
                                    L"   • Удалите лишние блоки (выделите и нажмите R)\n"
                                    L"   • Добавьте недостающие блоки через правую кнопку мыши\n"
                                    L"   • Проверьте правильность подключения полей к ВЫБРАТЬ*\n";

                                AddLogMessage(LogLevel::LOG_WARNING,
                                    L"⚠️ ЗАДАЧА НЕ РЕШЕНА! Схожесть " + std::to_wstring(similarity) + L"%. SQL синтаксически верен.",
                                    -1, -1);
                            }
                            else {
                                // ❌ ЗАДАЧА НЕ РЕШЕНА, ПОЛЯ СОВСЕМ НЕ ТЕ
                                middleColumnMessage =
                                    L"═══════════════════════════════════════════════════════════════\n"
                                    L"❌❌❌ ЗАДАЧА НЕ РЕШЕНА! ❌❌❌\n"
                                    L"═══════════════════════════════════════════════════════════════\n\n"
                                    L"📊 Ваш запрос выполнился без ошибок, НО выбранные поля НЕ соответствуют заданию.\n\n"
                                    L"═══════════════════════════════════════════════════════════════\n"
                                    L"📋 СРАВНЕНИЕ ПОЛЕЙ:\n"
                                    L"═══════════════════════════════════════════════════════════════\n"
                                    L"✅ Ожидаемые поля: " + VectorToWstring(ref.selectFields) + L"\n"
                                    L"❌ Ваши поля:      " + VectorToWstring(validation.userFields) + L"\n\n"
                                    L"💡 Ваши поля完全不 совпадают с ожидаемыми!\n\n"
                                    L"🔧 Что делать:\n"
                                    L"   • Удалите все существующие поля (выделите и нажмите R)\n"
                                    L"   • Добавьте правильные поля через правую кнопку мыши\n"
                                    L"   • Подключите их к блоку ВЫБРАТЬ*\n"
                                    L"   • Убедитесь, что поля подключены в правильном порядке\n";

                                AddLogMessage(LogLevel::LOG_ERROR,
                                    L"❌ ЗАДАЧА НЕ РЕШЕНА! Выбраны неверные поля (схожесть 0%).",
                                    -1, -1);
                            }
                        }
                        else {
                            const char* errMsg = sqlite3_errmsg(db);
                            sqlError = Utf8ToWstring(errMsg);
                            middleColumnMessage =
                                L"═══════════════════════════════════════════════════════════════\n"
                                L"❌ СИНТАКСИЧЕСКАЯ ОШИБКА В SQL ЗАПРОСЕ! ❌\n"
                                L"═══════════════════════════════════════════════════════════════\n\n"
                                L"📋 Текст ошибки:\n" + sqlError + L"\n\n"
                                L"💡 Возможные причины:\n"
                                L"   • Неправильное имя таблицы или поля\n"
                                L"   • Отсутствует обязательный блок (ИЗ, ВЫБРАТЬ)\n"
                                L"   • Неправильная структура запроса\n"
                                L"   • Ошибка в синтаксисе условия WHERE\n\n"
                                L"🔧 Проверьте визуальную схему:\n"
                                L"   • Все ли блоки правильно соединены?\n"
                                L"   • Есть ли блок ИЗ и подключена ли к нему таблица?\n"
                                L"   • Правильно ли составлено условие в блоке ГДЕ?\n";

                            AddLogMessage(LogLevel::LOG_ERROR, L"❌ SQL-ошибка: " + sqlError, -1, -1);
                        }
                        sqlite3_finalize(stmt);
                        sqlite3_close(db);
                    }
                    else {
                        sqlError = L"Не удалось открыть базу данных";
                        middleColumnMessage = L"❌ КРИТИЧЕСКАЯ ОШИБКА:\n" + sqlError;
                        AddLogMessage(LogLevel::LOG_ERROR, L"❌ " + sqlError, -1, -1);
                    }
                }
                else {
                    middleColumnMessage =
                        L"═══════════════════════════════════════════════════════════════\n"
                        L"❌ НЕ УДАЛОСЬ СГЕНЕРИРОВАТЬ SQL ЗАПРОС! ❌\n"
                        L"═══════════════════════════════════════════════════════════════\n\n"
                        L"💡 Проверьте визуальную схему:\n"
                        L"   • Есть ли блок ВЫБРАТЬ* (должен быть всегда)\n"
                        L"   • Есть ли блок ИЗ (обязательный)\n"
                        L"   • Подключена ли таблица к блоку ИЗ\n"
                        L"   • Выбраны ли поля (подключены к ВЫБРАТЬ*)\n"
                        L"   • Есть ли соединение до блока END\n\n"
                        L"🔧 Быстрые действия:\n"
                        L"   • Добавьте недостающие блоки через правую кнопку мыши\n"
                        L"   • Соедините блоки (тяните от выходного пина ко входному)\n"
                        L"   • Убедитесь, что цепочка дошла до END\n";

                    AddLogMessage(LogLevel::LOG_ERROR, L"❌ Не удалось сгенерировать SQL запрос", -1, -1);
                }

                // 4. ПОКАЗЫВАЕМ ДИАЛОГ
                ResultDialogData dialogData;
                dialogData.query1C = original1CQuery.empty() ? L"-- НЕ УДАЛОСЬ СФОРМИРОВАТЬ 1С ЗАПРОС --" : original1CQuery;
                dialogData.querySQL = sqlQuery.empty() ? L"-- НЕ УДАЛОСЬ СГЕНЕРИРОВАТЬ SQL --" : sqlQuery;
                dialogData.explanation = L"📊 Результат анализа вашего запроса показан в соседних колонках.";
                dialogData.errors = middleColumnMessage;
                dialogData.columnNames = realColumnNames;
                dialogData.tableData = realTableData;
                dialogData.hashKey = taskHashKey;

                ShowResultDialog(hWnd, dialogData);

                // 5. ЗАПУСКАЕМ ИИ-АНАЛИЗ АСИНХРОННО (если запрос не пустой)
                if (g_AIAssistant.IsAvailable() && !original1CQuery.empty() && original1CQuery != L"-- НЕ УДАЛОСЬ СФОРМИРОВАТЬ 1С ЗАПРОС --") {
                    AddLogMessage(LogLevel::LOG_INFO, L"🤖 Запуск ИИ-анализа (асинхронно)...", -1, -1);

                    AIResultData* pData = new AIResultData();
                    pData->originalQuery = original1CQuery;
                    pData->hTargetWnd = hWnd;

                    CreateThread(NULL, 0, AIAssistantThread, pData, 0, NULL);
                }
                else if (!g_AIAssistant.IsAvailable()) {
                    AddLogMessage(LogLevel::LOG_INFO, L"🤖 ИИ-помощник не доступен (требуется Ollama)", -1, -1);
                }

                AddLogMessage(LogLevel::LOG_INFO, L"=== КОМПИЛЯЦИЯ ЗАВЕРШЕНА ===", -1, -1);
            }
            catch (const std::exception& e) {
                OutputDebugString(L"!!! ИСКЛЮЧЕНИЕ В ID_COMPILE !!!\n");
                AddLogMessage(LogLevel::LOG_ERROR, L"❌ Критическая ошибка при компиляции: " + Utf8ToWstring(e.what()), -1, -1);

                ResultDialogData errorDialog;
                errorDialog.query1C = L"Ошибка при компиляции";
                errorDialog.querySQL = L"";
                errorDialog.explanation = L"Произошло исключение в процессе компиляции";
                errorDialog.errors = L"❌ КРИТИЧЕСКАЯ ОШИБКА:\n" + Utf8ToWstring(e.what()) + L"\n\nПопробуйте перезапустить тренажёр.";
                errorDialog.columnNames = { L"Ошибка" };
                errorDialog.tableData = { { Utf8ToWstring(e.what()) } };
                errorDialog.hashKey = L"";
                ShowResultDialog(hWnd, errorDialog);
            }
            break;
        }








case WM_LBUTTONDOWN:
{
    POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };

    // 🔥 ПРИНУДИТЕЛЬНО ВЫВОДИМ КООРДИНАТЫ
    wchar_t forcedDebug[256];
    wsprintf(forcedDebug, L"🔴🔴🔴 КЛИК ПО КООРДИНАТАМ: x=%d, y=%d 🔴🔴🔴\n", pt.x, pt.y);
    OutputDebugString(forcedDebug);

    DEBUG_VALUE(L"Клик по координатам X", pt.x);
    DEBUG_VALUE(L"Координаты Y", pt.y);

    // 🔥 ПОЛУЧАЕМ КООРДИНАТЫ КНОПКИ "ГЛАВНАЯ"
    if (hCenterButtonHome && IsWindow(hCenterButtonHome)) {
        RECT btnRect;
        GetWindowRect(hCenterButtonHome, &btnRect);
        ScreenToClient(hWnd, (LPPOINT)&btnRect);
        ScreenToClient(hWnd, (LPPOINT)&btnRect + 1);

        DEBUG_VALUE(L"Кнопка Главная: левый край", btnRect.left);
        DEBUG_VALUE(L"Кнопка Главная: правый край", btnRect.right);
        DEBUG_VALUE(L"Кнопка Главная: верхний край", btnRect.top);
        DEBUG_VALUE(L"Кнопка Главная: нижний край", btnRect.bottom);

        if (pt.x >= btnRect.left && pt.x <= btnRect.right &&
            pt.y >= btnRect.top && pt.y <= btnRect.bottom) {
            DEBUG_TRACE(L"⚠️ КЛИК ПОПАЛ НА КНОПКУ ГЛАВНАЯ!");
        }
    }

    HWND hCtrl = FindControlUnderCursor(hWnd, pt);

    if (hCtrl && hCtrl != hWnd) {
        DEBUG_TRACE(L"Клик по контролу, передаём ему");
        return DefWindowProc(hWnd, message, wParam, lParam);
    }

    DEBUG_TRACE(L"Клик по пустой области - ИГНОРИРУЕМ!");
    return 0;
}


case WM_NCHITTEST:
{
    POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
    LRESULT result = DefWindowProc(hWnd, message, wParam, lParam);

    DEBUG_VALUE(L"WM_NCHITTEST: результат", (int)result);
    DEBUG_VALUE(L"Координаты: x", pt.x);
    DEBUG_VALUE(L"Координаты: y", pt.y);

    // Если результат указывает на закрытие окна - блокируем
    if (result == HTCAPTION || result == HTSYSMENU || result == HTCLOSE) {
        DEBUG_TRACE(L"Блокируем закрытие окна!");
        return HTCLIENT;
    }
    return result;
}

case WM_CLOSE:
{
    // Не скрываем, а уничтожаем
    DestroyWindow(hWnd);
    return 0;
}




                       // Добавьте обработку кнопки переключения режима
case ID_BACK_LEVELS:
{
    OutputDebugString(L"🔵 Кнопка Назад (ID_BACK_LEVELS) нажата!\n");

    // 1. Уничтожаем окно визуального конструктора
    if (hVisualWindow && IsWindow(hVisualWindow)) {
        DestroyWindow(hVisualWindow);
        hVisualWindow = nullptr;
    }

    // 2. Уничтожаем панель визуального конструктора
    if (hVisualQueryArea && IsWindow(hVisualQueryArea)) {
        DestroyWindow(hVisualQueryArea);
        hVisualQueryArea = nullptr;
    }

    // 3. Очищаем данные
    g_visualNodes.clear();
    g_nodeConnections.clear();

    // 4. ПОКАЗЫВАЕМ ИЛИ СОЗДАЁМ ИГРОВОЕ ОКНО
    if (hGameWindow && IsWindow(hGameWindow)) {
        OutputDebugString(L"✅ Показываем существующее hGameWindow\n");
        ShowWindow(hGameWindow, SW_SHOW);
        SetForegroundWindow(hGameWindow);
    }
    else {
        OutputDebugString(L"🆕 Создаём новое hGameWindow\n");
        hGameWindow = CreateGameWindow(&currentUser);
        if (hGameWindow) {
            ShowWindow(hGameWindow, SW_SHOW);
            SetForegroundWindow(hGameWindow);
        }
    }

    // 5. Уничтожаем окно тренажёра
    if (hStartWindow && IsWindow(hStartWindow)) {
        DestroyWindow(hStartWindow);
        hStartWindow = nullptr;
    }

    return 0;
}

        case ID_NEXT_TASK: {
            int maxTaskID = GetMaxTaskID(g_currentComplexityID);
            if (g_currentTaskID < maxTaskID)
                g_currentTaskID++;

            UpdateTaskWindow(hCenterEdit);
            UpdateArrowButtons(hWnd);
            UpdateLevelButton();
            UpdateStatusButton();
            SyncAnswerControlsVisibility();
            InvalidateRect(hWnd, nullptr, TRUE);
            UpdateWindow(hWnd);  // ← ДОБАВИТЬ ПРИНУДИТЕЛЬНОЕ ОБНОВЛЕНИЕ
            SetBlockColorsForTask(g_currentTaskID, g_currentComplexityID);
            if (hVisualWindow) InvalidateRect(hVisualWindow, NULL, TRUE);
            break;
        }

        case ID_PREV_TASK: {
            if (g_currentTaskID > 1)
                g_currentTaskID--;

            UpdateTaskWindow(hCenterEdit);
            UpdateArrowButtons(hWnd);
            UpdateLevelButton();
            UpdateStatusButton();
            SyncAnswerControlsVisibility();
            InvalidateRect(hWnd, nullptr, TRUE);
            UpdateWindow(hWnd);  // ← ДОБАВИТЬ ПРИНУДИТЕЛЬНОЕ ОБНОВЛЕНИЕ hTableLabel  ID_BACK_HOME
            SetBlockColorsForTask(g_currentTaskID, g_currentComplexityID);
            if (hVisualWindow) InvalidateRect(hVisualWindow, NULL, TRUE);
            break;
        }

        case ID_INFORMATION:
            CreateDataWindow(hWnd);
            break;

        case ID_HELP_TASK:
            ShowHelpWindow(hWnd, g_currentTaskID, g_currentComplexityID);
            break;

        case ID_CLEAR_FORM:
            MessageBox(hWnd, L"Это форма В ПЕРСПЕКТИВЕ.", L"Вызов В ПЕРСПЕКТИВЕ", MB_OK | MB_ICONINFORMATION);
            break;

        case ID_CONSTRUCTOR:
            if (!hCenterEditMain || !IsWindow(hCenterEditMain)) {
                MessageBox(hWnd, L"Поле запроса не создано. Попробуйте перезапустить.", L"Ошибка", MB_ICONERROR);
                return 0;
            }
            ShowConstructorWindow(hWnd, hCenterEditMain);
            break;
        }
        break;
    }



case WM_DRAWITEM: {
    LPDRAWITEMSTRUCT pdis = (LPDRAWITEMSTRUCT)lParam;
    if (!pdis || pdis->CtlType != ODT_BUTTON) break;

    HDC hdc = pdis->hDC;
    RECT rc = pdis->rcItem;
    int width = rc.right - rc.left;
    int height = rc.bottom - rc.top;
    bool isPressed = (pdis->itemState & ODS_SELECTED) != 0;
    bool isEnabled = IsWindowEnabled(pdis->hwndItem);

    // Создаём буфер для кнопки (двойная буферизация против мерцания)
    HDC hdcMem = CreateCompatibleDC(hdc);
    HBITMAP hbmMem = CreateCompatibleBitmap(hdc, width, height);
    HBITMAP hbmOld = (HBITMAP)SelectObject(hdcMem, hbmMem);

    // ========== ВЫБОР ЦВЕТА ==========
    COLORREF bgColor;
    COLORREF textColor = RGB(0, 0, 0); // Белый текст для всех hTableLabel 

    // Кнопка "Главная" - всегда активная и золотистая
    if (pdis->CtlID == ID_BACK_HOME) {
        bgColor = isPressed ? RGB(200, 120, 0) : RGB(255, 165, 0);
        textColor = RGB(0, 0, 0);
    }

    if (isPressed) {
        bgColor = RGB(200, 120, 0);     // Тёмно-золотистый при нажатии
    }
    else {
        bgColor = RGB(255, 165, 0);     // Золотистый/оранжевый в обычном состоянии
    }

    // Специальные цвета для кнопки "Проверить" когда disabled
// Специальные цвета для кнопки "Проверить" когда активна
    if (pdis->CtlID == ID_COMPILE && isEnabled) {
        bgColor = isPressed ? RGB(200, 120, 0) : RGB(255, 165, 0);  // Оранжевый/золотистый   !!!!!
        textColor = RGB(0, 0, 0);  // Чёрный текст для контраста
    }
    else if (pdis->CtlID == ID_COMPILE && !isEnabled) {
        bgColor = RGB(128, 128, 128);
        textColor = RGB(200, 200, 200);
    }

    // Для кнопки статус (6000)
    if (pdis->CtlID == 6000) {
        bool completed = (isAuthorized && currentUser.userID > 0 &&
            IsTaskCompletedByUser(currentUser.userID, g_currentTaskID, g_currentComplexityID));

        if (completed) {
            // ВЫПОЛНЕНА - ЗЕЛЁНАЯ
            bgColor = isPressed ? RGB(0, 100, 0) : RGB(0, 150, 0);
            textColor = RGB(255, 255, 255);
        }
        else {
            // НЕ ВЫПОЛНЕНА - СЕРАЯ
            bgColor = RGB(128, 128, 128);
            textColor = RGB(200, 200, 200);
        }
        EnableWindow(pdis->hwndItem, FALSE);  // Делаем неактивной
    }

    // Рисуем фон кнопки
    HBRUSH hBrush = CreateSolidBrush(bgColor);
    HPEN hPen = CreatePen(PS_SOLID, 2, bgColor);
    HGDIOBJ oldBrush = SelectObject(hdcMem, hBrush);
    HGDIOBJ oldPen = SelectObject(hdcMem, hPen);
    RoundRect(hdcMem, 0, 0, width, height, 15, 15);
    SelectObject(hdcMem, oldBrush);
    SelectObject(hdcMem, oldPen);
    DeleteObject(hBrush);
    DeleteObject(hPen);

    // ОРАНЖЕВАЯ РАМКА (для всех кнопок)
// ОРАНЖЕВАЯ РАМКА (для всех кнопок, КРОМЕ кнопки статус 6000)
    if (pdis->CtlID != 6000) {
        HPEN hOrangePen = CreatePen(PS_SOLID, 2, RGB(255, 165, 0));
        HGDIOBJ oldOrangePen = SelectObject(hdcMem, hOrangePen);
        HBRUSH hNullBrush = (HBRUSH)GetStockObject(NULL_BRUSH);
        HGDIOBJ oldNullBrush = SelectObject(hdcMem, hNullBrush);
        RoundRect(hdcMem, 0, 0, width, height, 15, 15);
        SelectObject(hdcMem, oldNullBrush);
        SelectObject(hdcMem, oldOrangePen);
        DeleteObject(hOrangePen);
    }

    // ========== ТЕКСТ КНОПКИ ==========
    SetTextColor(hdcMem, textColor);
    SetBkMode(hdcMem, TRANSPARENT);

    const wchar_t* text = nullptr;
    std::wstring buttonText;

    switch (pdis->CtlID) {
    case ID_COMPILE:
        buttonText = isEnabled ? L"Проверить" : L"Нет цепочки";
        text = buttonText.c_str();
        break;
    case 6000: {
        bool completed = (isAuthorized && currentUser.userID > 0 &&
            IsTaskCompletedByUser(currentUser.userID, g_currentTaskID, g_currentComplexityID));
        buttonText = completed ? L"Выполнена ✓" : L"Выполняется ...";
        text = buttonText.c_str();
        break;
    }
    case IDM_NICKNAME: {
        static wchar_t userText[200];
        swprintf_s(userText, L"%s (ID: %d)", currentUser.nickname.c_str(), currentUser.userID);
        text = userText;
        break;
    }
    case ID_NEXT_TASK: text = L"->"; break;
    case ID_PREV_TASK: text = L"<-"; break;
    case ID_BACK_LEVELS: text = L"Меню разделов"; break;
    case ID_BACK_HOME: text = L"Главное меню"; break;
    case ID_INFORMATION: text = L"Просмотр полей задачи"; break;
    case ID_HELP_TASK: text = L"Использовать подсказку"; break;
    case 5000: {
        static wchar_t levelText[128];
        std::wstringstream ss;
        ss << L"Раздел " << g_currentComplexityID << L". Уровень " << g_currentTaskID;
        wcscpy_s(levelText, ss.str().c_str());
        text = levelText;
        break;
    }
    case 5003:  // Кнопка "Пройти"
        buttonText = L"Пройти";
        text = buttonText.c_str();
        break;
    case ID_CONSTRUCTOR: text = L"C"; break;
    case ID_CLEAR_FORM: text = L"X"; break;
    default: text = L""; break;
    }

    RECT textRect = { 0, 0, width, height };
    InflateRect(&textRect, -10, -5);
    if (isPressed) { textRect.left += 2; textRect.top += 2; }
    if (text) DrawTextW(hdcMem, text, -1, &textRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    // Копируем буфер на экран
    BitBlt(hdc, rc.left, rc.top, width, height, hdcMem, 0, 0, SRCCOPY);

    // Очищаем буфер
    SelectObject(hdcMem, hbmOld);
    DeleteObject(hbmMem);
    DeleteDC(hdcMem);

    break;
}














case WM_DESTROY:
     KillTimer(hWnd, 100);
    // Очищаем кисти и изображения
    if (hBrushEdit) DeleteObject(hBrushEdit);
    if (hBrushButton) DeleteObject(hBrushButton);
    if (backgroundImage) delete backgroundImage;

    // ========== ВАЖНО: ОЧИЩАЕМ ДАННЫЕ ВИЗУАЛЬНОГО КОНСТРУКТОРА ==========
    // Очищаем списки нодов и соединений
    g_visualNodes.clear();
    g_nodeConnections.clear();

    // Сбрасываем глобальные переменные
    g_nextNodeId = 1;
    g_specialSelectId = -1;
    g_canvasOffset = { 0, 0 };
    g_zoom = 1.0f;
    g_hoveredConnection = -1;

    // Обнуляем хендлы окон
    if (hWnd == hStartWindow) {
        hStartWindow = nullptr;
    }
    if (hWnd == hGameWindow) {
        hGameWindow = nullptr;
    }

    // Обнуляем хендлы дочерних окон визуального конструктора
    hVisualWindow = nullptr;
    hVisualQueryArea = nullptr;
    hCenterEdit = nullptr;
    hCenterButtonLevel = nullptr;
    hCenterButtonStatus = nullptr;
    hCenterButtonCompile = nullptr;
    hCenterButtonPrev = nullptr;
    hCenterButtonNext = nullptr;
    hCenterButtonHome = nullptr;
    hCenterButtonPrevWindow = nullptr;

    break;

    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
  }











LRESULT CALLBACK ConstructorWindowProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    static HWND hParentWindow = nullptr;
    static HWND hEditCenter;
    static HWND hTargetEdit;
    static HBRUSH hBrushBackground = nullptr;
    static bool isSyncing = false;
    static HWND hHintPanel = nullptr;
    static HBRUSH hDarkBgBrush = nullptr;

    switch (msg) {
    case WM_COMMAND: {
        int wmId = LOWORD(wParam);

        if (wmId >= IDC_CONSTRUCTOR_START && wmId < IDC_CONSTRUCTOR_START + (int)g_sqlCommands.size()) {
            int index = wmId - IDC_CONSTRUCTOR_START;
            if (index < 0 || index >= static_cast<int>(g_sqlCommands.size())) return 0;
            std::wstring cmd = g_sqlCommands[index];

            wchar_t dbg2[256];
            wsprintf(dbg2, L"cmd=%s, index=%d\n", cmd.c_str(), index);  // ← ДОБАВЬТЕ WM_AI_RESULT
            OutputDebugString(dbg2);

            if (!hTargetEdit || !IsWindow(hTargetEdit)) {
                MessageBox(hWnd, L"Целевое поле редактирования недоступно.", L"Ошибка", MB_ICONERROR);
                return 0;
            }

            DWORD start, end;
            SendMessage(hTargetEdit, EM_GETSEL, (WPARAM)&start, (LPARAM)&end);
            int len = SendMessage(hTargetEdit, WM_GETTEXTLENGTH, 0, 0);
            if (len == 0) len = 1;

            wchar_t* currentText = new wchar_t[len + 1];
            SendMessage(hTargetEdit, WM_GETTEXT, len + 1, (LPARAM)currentText);
            std::wstring text(currentText);
            delete[] currentText;

            int startPhys = LogicalToPhysicalIndex(text, start);
            int endPhys = LogicalToPhysicalIndex(text, end);

            std::wstring before = text.substr(0, startPhys);
            std::wstring after = text.substr(endPhys);
            std::wstring insertText;

            if (index == 0) {
                if (start > 0 && !before.empty() && before.back() != L'\n') {
                    insertText = L"\r\n" + cmd;
                }
                else {
                    insertText = cmd;
                }
            }
            else {
                if (start > 0 && !before.empty() && before.back() != L'\n') {
                    insertText = L"\r\n" + cmd;
                }
                else {
                    insertText = cmd;
                }
            }

            std::wstring newText = before + insertText + after;
            SendMessage(hTargetEdit, WM_SETTEXT, 0, (LPARAM)newText.c_str());

            int insertLogLen = 0;
            for (wchar_t c : insertText) {
                if (c == L'\r' && insertText.length() > insertLogLen + 1 && insertText[insertLogLen + 1] == L'\n') {
                    insertLogLen += 2;
                }
                else {
                    insertLogLen++;
                }
            }
            int newPosLog = start + insertLogLen;
            SendMessage(hTargetEdit, EM_SETSEL, (WPARAM)newPosLog, (LPARAM)newPosLog);

            isSyncing = true;
            SetWindowTextW(hEditCenter, newText.c_str());
            isSyncing = false;

            if (hHintPanel && index < static_cast<int>(g_commandHints.size())) {
                SetWindowTextW(hHintPanel, g_commandHints[index].c_str());
            }
        }
        else if (wmId >= IDC_FIELD_START && wmId < IDC_FIELD_START + (int)g_fieldNames.size()) {
            int index = wmId - IDC_FIELD_START;
            if (index < 0 || index >= static_cast<int>(g_fieldNames.size())) return 0;
            std::wstring field = g_fieldNames[index];

            if (!hTargetEdit || !IsWindow(hTargetEdit)) {
                MessageBox(hWnd, L"Целевое поле редактирования недоступно.", L"Ошибка", MB_ICONERROR);
                return 0;
            }

            DWORD start, end;
            SendMessage(hTargetEdit, EM_GETSEL, (WPARAM)&start, (LPARAM)&end);
            int len = SendMessage(hTargetEdit, WM_GETTEXTLENGTH, 0, 0);
            if (len == 0) len = 1;

            wchar_t* currentText = new wchar_t[len + 1];
            SendMessage(hTargetEdit, WM_GETTEXT, len + 1, (LPARAM)currentText);
            std::wstring text(currentText);
            delete[] currentText;

            int startPhys = LogicalToPhysicalIndex(text, start);
            int endPhys = LogicalToPhysicalIndex(text, end);
            std::wstring before = text.substr(0, startPhys);
            std::wstring after = text.substr(endPhys);

            size_t posSelect = before.rfind(L"ВЫБРАТЬ");
            size_t posFrom = before.rfind(L"ИЗ");
            bool isInsideSelect = (posSelect != std::wstring::npos && (posFrom == std::wstring::npos || posSelect > posFrom));

            std::wstring prefix = L"";
            if (isInsideSelect) {
                prefix = L"Справочник.Номенклатура.";
            }

            std::wstring insertText = prefix + field;

            if (!before.empty()) {
                wchar_t lastChar = before.back();
                if (lastChar != L'\r' && lastChar != L'\n' && lastChar != L',' && lastChar != L' ' && lastChar != L'\t') {
                    insertText = L", " + insertText;
                }
            }

            if (before.empty() && isInsideSelect) {
                insertText = L"\r\n\t" + insertText;
            }
            else if (before.empty()) {
                insertText = L"\r\n" + insertText;
            }
            else {
                if (!before.empty() && before.back() == L'\n') {
                    insertText = L"\t" + insertText;
                }
            }

            std::wstring newText = before + insertText + after;
            SendMessage(hTargetEdit, WM_SETTEXT, 0, (LPARAM)newText.c_str());

            int insertLogLen = 0;
            for (wchar_t c : insertText) {
                if (c == L'\r' && insertText.length() > insertLogLen + 1 && insertText[insertLogLen + 1] == L'\n') {
                    insertLogLen += 2;
                }
                else {
                    insertLogLen++;
                }
            }
            int newPosLog = start + insertLogLen;
            SendMessage(hTargetEdit, EM_SETSEL, (WPARAM)newPosLog, (LPARAM)newPosLog);

            isSyncing = true;
            SetWindowTextW(hEditCenter, newText.c_str());
            isSyncing = false;

            if (hHintPanel && index < static_cast<int>(g_fieldHints.size())) {
                SetWindowTextW(hHintPanel, g_fieldHints[index].c_str());
            }

            if (hParentWindow && IsWindow(hParentWindow)) {
                SetForegroundWindow(hParentWindow);
            }
        }
        return 0;
    }

    case WM_CREATE: {
        hBrushBackground = CreateSolidBrush(RGB(30, 30, 30));
        hDarkBgBrush = CreateSolidBrush(RGB(35, 35, 40));  // ← ДОБАВИТЬ
        ApplyRoundedCorners(hWnd, 20);

        LPCREATESTRUCT lpcs = (LPCREATESTRUCT)lParam;
        hTargetEdit = (HWND)lpcs->lpCreateParams;
        hParentWindow = lpcs->hwndParent;

        if (!hTargetEdit || !IsWindow(hTargetEdit)) {
            MessageBox(hWnd, L"Ошибка: целевое поле недоступно.", L"Ошибка", MB_ICONERROR);
            return -1;
        }

        const int leftWidth = 200;
        const int centerWidth = 400;
        const int buttonWidth = 140;
        const int buttonHeight = 40;
        const int gap = 15;
        const int yStart = 15;

        // Центральное поле предпросмотра
        hEditCenter = CreateWindowEx(WS_EX_CLIENTEDGE, L"EDIT", L"",
            WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL,
            leftWidth, 10, centerWidth, 480,
            hWnd, (HMENU)ID_EDIT_CENTER, hInstance, nullptr);

        // Панель подсказки справа WM_DRAWITEM
        int hintX = leftWidth + centerWidth + 10;
        hHintPanel = CreateWindow(L"STATIC", L"Выберите элемент...",
            WS_CHILD | WS_VISIBLE | SS_LEFT,
            hintX, 10, 180, 480,
            hWnd, nullptr, hInstance, nullptr);

        // Кнопки команд слева
        int commandX = 15;
        for (int i = 0; i < (int)g_sqlCommands.size(); ++i) {
            CreateWindow(L"BUTTON", g_sqlCommands[i].c_str(),
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                commandX, yStart + i * (buttonHeight + gap),
                buttonWidth, buttonHeight,
                hWnd, (HMENU)(IDC_CONSTRUCTOR_START + i),
                hInstance, nullptr);
        }

        // Кнопки полей справа
        int fieldX = leftWidth + centerWidth + 10;
        for (int i = 0; i < (int)g_fieldNames.size(); ++i) {
            CreateWindow(L"BUTTON", g_fieldNames[i].c_str(),
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                fieldX, yStart + i * (buttonHeight + gap),
                buttonWidth, buttonHeight,
                hWnd, (HMENU)(IDC_FIELD_START + i),
                hInstance, nullptr);
        }

        return 0;
    }

    case WM_ERASEBKGND:
        return 1;  // ← ДОБАВИТЬ ВЕСЬ ЭТОТ БЛОК WM_LBUTTONUP

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);

        RECT rect;
        GetClientRect(hWnd, &rect);

        // ОЧИЩАЕМ ВЕСЬ ФОН ПЕРЕД РИСОВАНИЕМ
        HBRUSH hClearBrush = CreateSolidBrush(RGB(35, 35, 40));
        FillRect(hdc, &rect, hClearBrush);
        DeleteObject(hClearBrush);

        // Двойная буферизация
        HDC hdcMem = CreateCompatibleDC(hdc);
        HBITMAP hbmMem = CreateCompatibleBitmap(hdc, rect.right, rect.bottom);
        HBITMAP hbmOld = (HBITMAP)SelectObject(hdcMem, hbmMem);

        // Тёмный фон в буфере
        FillRect(hdcMem, &rect, hDarkBgBrush);

        // Разделительные линии
        HPEN hPen = CreatePen(PS_SOLID, 1, RGB(80, 80, 80));
        HGDIOBJ oldPen = SelectObject(hdcMem, hPen);
        const int leftWidth = 200;
        const int centerWidth = 400;
        MoveToEx(hdcMem, leftWidth, 0, nullptr);
        LineTo(hdcMem, leftWidth, rect.bottom);
        MoveToEx(hdcMem, leftWidth + centerWidth, 0, nullptr);
        LineTo(hdcMem, leftWidth + centerWidth, rect.bottom);
        SelectObject(hdcMem, oldPen);
        DeleteObject(hPen);

        // Копируем на экран
        BitBlt(hdc, 0, 0, rect.right, rect.bottom, hdcMem, 0, 0, SRCCOPY);

        // Очистка
        SelectObject(hdcMem, hbmOld);
        DeleteObject(hbmMem);
        DeleteDC(hdcMem);

        EndPaint(hWnd, &ps);
        return 0;
    }

                 

    case WM_SIZE:
        ApplyRoundedCorners(hWnd, 20);
        break;

    case WM_CLOSE:
        DestroyWindow(hWnd);
        return 0;

    case WM_DESTROY:
        if (hBrushBackground) DeleteObject(hBrushBackground);
        if (hDarkBgBrush) DeleteObject(hDarkBgBrush);  // ← ДОБАВИТЬ VK_RETURN WM_CTLCOLORBTN ResultDialogProc WM_KEYDOWN
        hConstructorWindow = nullptr;
        return 0;

    default:
        return DefWindowProc(hWnd, msg, wParam, lParam);
    }
    return 0;
}



void ShowConstructorWindow(HWND hParent, HWND hTargetEdit) {
    if (hConstructorWindow) {
        SetForegroundWindow(hConstructorWindow);
        return;
    }

    wchar_t currentText[4096] = { 0 };
    GetWindowTextW(hTargetEdit, currentText, _countof(currentText));
    if (wcscmp(currentText, g_initialHint.c_str()) == 0) {
        SetWindowTextW(hTargetEdit, L"");
    }

    int width = 800;
    int height = 500;
    RECT rectParent;
    GetWindowRect(hParent, &rectParent);
    int posX = rectParent.left + (rectParent.right - rectParent.left - width) / 2;
    int posY = rectParent.top + (rectParent.bottom - rectParent.top - height) / 2;

    hConstructorWindow = CreateWindowEx(
        WS_EX_TOPMOST | WS_EX_LAYERED,  // ← ДОБАВИТЬ WS_EX_LAYERED WM_COMMAND  WM_RBUTTONDOWN WM_AI_RESULT ID_COMPILE EN_KILLFOCUS Validate1CQuery __try
        L"ConstructorWindowClass",
        L"Конструктор запросов",
        WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
        posX, posY, width, height,
        hParent, nullptr, hInstance, (LPVOID)hTargetEdit);

    if (hConstructorWindow) {
        // Установить полную непрозрачность (255)
        SetLayeredWindowAttributes(hConstructorWindow, 0, 255, LWA_ALPHA);
        ShowWindow(hConstructorWindow, SW_SHOW);
        UpdateWindow(hConstructorWindow);
    }
}

// ========== ОКОННАЯ ПРОЦЕДУРА ДИАЛОГОВОГО ОКНА РЕЗУЛЬТАТОВ ==========
static ResultDialogData* g_resultDialogData = nullptr;
static HFONT g_hResultTitleFont = nullptr;
static HFONT g_hResultTextFont = nullptr;
static HFONT g_hResultTableFont = nullptr;
static HBRUSH g_hResultBgBrush = nullptr;        // ← ДОБАВИТЬ
static HBRUSH g_hResultEditBrush = nullptr;      // ← ДОБАВИТЬ
static HBRUSH g_hResultPanelBrush = nullptr;     // ← ДОБАВИТЬ


LRESULT CALLBACK ResultDialogProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    static HFONT g_hResultTitleFont = nullptr;
    static HFONT g_hResultTextFont = nullptr;
    static HFONT g_hResultTableFont = nullptr;
    static HBRUSH g_hResultBgBrush = nullptr;
    static HBRUSH g_hResultEditBrush = nullptr;
    static HBRUSH g_hResultPanelBrush = nullptr;
    static HWND g_hTable = nullptr;
    static HWND g_hEditErrors = nullptr;
    static HWND g_hEditExp = nullptr;
    static int g_lastWidth = 0;
    static bool richEditInitialized = false;

    switch (msg) {
    case WM_CREATE: {
        OutputDebugString(L"🔵 WM_CREATE ВЫЗВАН!\n");

        if (!richEditInitialized) {
            LoadLibraryW(L"Msftedit.dll");
            richEditInitialized = true;
        }

        CREATESTRUCT* pCreate = (CREATESTRUCT*)lParam;
        ResultDialogData* pData = (ResultDialogData*)pCreate->lpCreateParams;
        SetWindowLongPtr(hDlg, GWLP_USERDATA, (LONG_PTR)pData);

        g_hResultBgBrush = CreateSolidBrush(RGB(30, 30, 35));
        g_hResultEditBrush = CreateSolidBrush(RGB(25, 25, 30));
        g_hResultPanelBrush = CreateSolidBrush(RGB(35, 35, 40));

        g_hResultTitleFont = CreateFontW(16, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, VARIABLE_PITCH, L"Segoe UI");

        g_hResultTextFont = CreateFontW(12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, FIXED_PITCH, L"Consolas");

        g_hResultTableFont = CreateFontW(11, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, VARIABLE_PITCH, L"Segoe UI");

        RECT rc;
        GetClientRect(hDlg, &rc);
        int width = rc.right - rc.left;
        int height = rc.bottom - rc.top;
        int colHeight = height - 170;
        int rowHeight = (colHeight - 20) / 3;

        // Заголовок
        HWND hTitle = CreateWindowW(L"STATIC", L"📊 РЕЗУЛЬТАТЫ АНАЛИЗА ЗАПРОСА",
            WS_CHILD | WS_VISIBLE | SS_CENTER | SS_CENTERIMAGE,
            0, 0, width, 40, hDlg, nullptr, hInstance, nullptr);
        SendMessage(hTitle, WM_SETFONT, (WPARAM)g_hResultTitleFont, TRUE);
        SetWindowLongPtr(hTitle, GWLP_USERDATA, 1);

        // ========== КОЛОНКА 1 ========== hEdit1C 
        int col1X = 15;
        int col1Width = 280;

        // 1.1 Ваш запрос на 1С (RichEdit) ES_NOHIDESEL 
        HWND hLabel1C = CreateWindowW(L"STATIC", L"📝 Ваш запрос на 1С",
            WS_CHILD | WS_VISIBLE | SS_LEFT,
            col1X, 50, col1Width, 25, hDlg, nullptr, hInstance, nullptr);
        SendMessage(hLabel1C, WM_SETFONT, (WPARAM)g_hResultTitleFont, TRUE);
        SetWindowLongPtr(hLabel1C, GWLP_USERDATA, 1);

        HWND hEdit1C = CreateWindowEx(WS_EX_CLIENTEDGE, MSFTEDIT_CLASS, L"",
            WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | ES_NOHIDESEL,
            col1X, 75, col1Width, rowHeight,
            hDlg, (HMENU)ID_RESULT_1C_QUERY, hInstance, nullptr);
        SendMessage(hEdit1C, WM_SETFONT, (WPARAM)g_hResultTextFont, TRUE);

        SendMessage(hEdit1C, EM_SETBKGNDCOLOR, 0, RGB(0, 0, 0));  // ЧЁРНЫЙ фон

        // 1.2 Ваш запрос на SQL (RichEdit)
        HWND hLabelSQL = CreateWindowW(L"STATIC", L"💾 Ваш запрос на SQL",
            WS_CHILD | WS_VISIBLE | SS_LEFT,
            col1X, 75 + rowHeight + 10, col1Width, 25, hDlg, nullptr, hInstance, nullptr);
        SendMessage(hLabelSQL, WM_SETFONT, (WPARAM)g_hResultTitleFont, TRUE);
        SetWindowLongPtr(hLabelSQL, GWLP_USERDATA, 1);


        HWND hEditSQL = CreateWindowEx(WS_EX_CLIENTEDGE, MSFTEDIT_CLASS, L"",
            WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | ES_NOHIDESEL,
            col1X, 100 + rowHeight + 10, col1Width, rowHeight,
            hDlg, (HMENU)ID_RESULT_SQL_QUERY, hInstance, nullptr);
        SendMessage(hEditSQL, WM_SETFONT, (WPARAM)g_hResultTextFont, TRUE);

        SendMessage(hEditSQL, EM_SETBKGNDCOLOR, 0, RGB(0, 0, 0));  // ЧЁРНЫЙ фон

        // 1.3 Что выполняет запрос (RichEdit)
        HWND hLabelExp = CreateWindowW(L"STATIC", L"📖 Что выполняет запрос",
            WS_CHILD | WS_VISIBLE | SS_LEFT,
            col1X, 100 + rowHeight * 2 + 20, col1Width, 25, hDlg, nullptr, hInstance, nullptr);
        SendMessage(hLabelExp, WM_SETFONT, (WPARAM)g_hResultTitleFont, TRUE);
        SetWindowLongPtr(hLabelExp, GWLP_USERDATA, 1);

        g_hEditExp = CreateWindowEx(WS_EX_CLIENTEDGE, MSFTEDIT_CLASS, L"",
            WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | ES_NOHIDESEL,
            col1X, 125 + rowHeight * 2 + 20, col1Width, rowHeight,
            hDlg, (HMENU)ID_RESULT_EXPLANATION, hInstance, nullptr);
        SendMessage(g_hEditExp, WM_SETFONT, (WPARAM)g_hResultTextFont, TRUE);

        SendMessage(g_hEditExp, EM_SETBKGNDCOLOR, 0, RGB(0, 0, 0));  // ЧЁРНЫЙ фон

        // ========== КОЛОНКА 2 ==========
        int col2X = col1X + col1Width + 15;
        int col2Width = 280;

        HWND hLabelErrors = CreateWindowW(L"STATIC", L"⚠️ Синтаксические ошибки / Рекомендации",
            WS_CHILD | WS_VISIBLE | SS_LEFT,
            col2X, 50, col2Width, 25, hDlg, nullptr, hInstance, nullptr);
        SendMessage(hLabelErrors, WM_SETFONT, (WPARAM)g_hResultTitleFont, TRUE);
        SetWindowLongPtr(hLabelErrors, GWLP_USERDATA, 1);

        g_hEditErrors = CreateWindowEx(WS_EX_CLIENTEDGE, MSFTEDIT_CLASS, L"",
            WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | ES_NOHIDESEL,
            col2X, 75, col2Width, colHeight,
            hDlg, (HMENU)ID_RESULT_ERRORS, hInstance, nullptr);
        SendMessage(g_hEditErrors, WM_SETFONT, (WPARAM)g_hResultTextFont, TRUE);

        SendMessage(g_hEditErrors, EM_SETBKGNDCOLOR, 0, RGB(0, 0, 0));  // ЧЁРНЫЙ фон

        // ========== КОЛОНКА 3 ==========
        int col3X = col2X + col2Width + 15;
        int col3Width = width - col3X - 15;

        HWND hLabelTable = CreateWindowW(L"STATIC", L"📋 Таблица результат",
            WS_CHILD | WS_VISIBLE | SS_LEFT,
            col3X, 50, col3Width, 25, hDlg, nullptr, hInstance, nullptr);
        SendMessage(hLabelTable, WM_SETFONT, (WPARAM)g_hResultTitleFont, TRUE);
        SetWindowLongPtr(hLabelTable, GWLP_USERDATA, 1);

        g_hTable = CreateWindowEx(WS_EX_CLIENTEDGE, WC_LISTVIEW, L"",
            WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL | WS_BORDER,
            col3X, 75, col3Width, colHeight,
            hDlg, (HMENU)ID_RESULT_TABLE, hInstance, nullptr);
        SendMessage(g_hTable, WM_SETFONT, (WPARAM)g_hResultTableFont, TRUE);

        ListView_SetBkColor(g_hTable, RGB(255, 255, 255));
        ListView_SetTextBkColor(g_hTable, RGB(255, 255, 255));
        ListView_SetTextColor(g_hTable, RGB(0, 0, 0));
        ListView_SetExtendedListViewStyle(g_hTable, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);

        // Добавляем колонки
        if (pData && !pData->columnNames.empty()) {
            LVCOLUMNW lvCol = { 0 };
            lvCol.mask = LVCF_TEXT | LVCF_WIDTH;
            int colWidth = (col3Width - 20) / (int)pData->columnNames.size();
            for (size_t i = 0; i < pData->columnNames.size(); i++) {
                lvCol.pszText = (LPWSTR)pData->columnNames[i].c_str();  // требуется приведение
                lvCol.cx = colWidth;
                ListView_InsertColumn(g_hTable, (int)i, &lvCol);
            }
        }
        else {
            LVCOLUMNW lvCol = { 0 };
            lvCol.mask = LVCF_TEXT | LVCF_WIDTH;

            wchar_t id[] = L"ID";
            wchar_t name[] = L"Name";
            wchar_t dept[] = L"Department";
            wchar_t salary[] = L"Salary";

            lvCol.pszText = id; lvCol.cx = 80; ListView_InsertColumn(g_hTable, 0, &lvCol);
            lvCol.pszText = name; lvCol.cx = 120; ListView_InsertColumn(g_hTable, 1, &lvCol);
            lvCol.pszText = dept; lvCol.cx = 120; ListView_InsertColumn(g_hTable, 2, &lvCol);
            lvCol.pszText = salary; lvCol.cx = 100; ListView_InsertColumn(g_hTable, 3, &lvCol);
        }

        if (pData && !pData->tableData.empty()) {
            for (const auto& row : pData->tableData) {
                LVITEMW lvItem = { 0 };
                lvItem.mask = LVIF_TEXT;
                lvItem.iItem = ListView_GetItemCount(g_hTable);
                for (size_t i = 0; i < row.size(); i++) {
                    lvItem.iSubItem = (int)i;
                    std::wstring temp = row[i];
                    lvItem.pszText = &temp[0];
                    if (i == 0) {
                        ListView_InsertItem(g_hTable, &lvItem);
                    }
                    else {
                        ListView_SetItem(g_hTable, &lvItem);
                    }
                }
            }
        }

        // Кнопка "Закрыть"
        HWND hBtnClose = CreateWindowW(L"BUTTON", L"Закрыть",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            width - 120, height - 45, 100, 35,
            hDlg, (HMENU)ID_RESULT_DIALOG_CLOSE, hInstance, nullptr);
        SendMessage(hBtnClose, WM_SETFONT, (WPARAM)g_hResultTitleFont, TRUE);

        // Устанавливаем текст с раскраской WM_CTLCOLORSTATIC
        if (pData) {
            ColorizeRichEdit(hEdit1C, pData->query1C, true);
            ColorizeRichEdit(hEditSQL, pData->querySQL, false);
            ColorizeRichEdit(g_hEditExp, pData->explanation, true);
            // Пишем:
            if (pData && !pData->hashKey.empty() && pData->hashKey != L"null") {
                std::wstring hashMsg =
                    L"═══════════════════════════════════════════════════════════════\n"
                    L"🔑 ВАШ 8-СИМВОЛЬНЫЙ HASHKEY ДЛЯ СДАЧИ ЗАДАЧИ:\n"
                    L"   " + pData->hashKey + L"\n"
                    L"═══════════════════════════════════════════════════════════════\n\n"
                    L"✏️ ИНСТРУКЦИЯ:\n"
                    L"   1. Скопируйте этот ключ (Ctrl+C)\n"
                    L"   2. Закройте это окно\n"
                    L"   3. Вставьте ключ в поле 'Пройти' на главном окне\n"
                    L"   4. Нажмите кнопку 'Пройти'\n\n"
                    L"═══════════════════════════════════════════════════════════════\n\n"
                    + pData->errors;
                ColorizeRichEdit(g_hEditErrors, hashMsg, true);
            }
            else {
                ColorizeRichEdit(g_hEditErrors, pData->errors, true);
            }
        }

        // После создания каждого RichEdit поля, добавьте: WM_SIZE
// Устанавливаем ЧЁРНЫЙ фон для всех RichEdit полей
        SendMessage(hEdit1C, EM_SETBKGNDCOLOR, 0, RGB(0, 0, 0));
        SendMessage(hEditSQL, EM_SETBKGNDCOLOR, 0, RGB(0, 0, 0));
        SendMessage(g_hEditExp, EM_SETBKGNDCOLOR, 0, RGB(0, 0, 0));
        SendMessage(g_hEditErrors, EM_SETBKGNDCOLOR, 0, RGB(0, 0, 0));

        InvalidateRect(hDlg, NULL, TRUE);
        UpdateWindow(hDlg);
        return 0;
    }

    case WM_SIZE: {
        RECT rc;
        GetClientRect(hDlg, &rc);
        int width = rc.right - rc.left;
        int height = rc.bottom - rc.top;
        int colHeight = height - 170;
        int rowHeight = (colHeight - 20) / 3;

        HWND hTitle = GetDlgItem(hDlg, 0);
        if (hTitle) SetWindowPos(hTitle, NULL, 0, 0, width, 40, SWP_NOZORDER);

        int col1X = 15;
        int col1Width = 280;

        HWND hEdit1C = GetDlgItem(hDlg, ID_RESULT_1C_QUERY);
        if (hEdit1C) SetWindowPos(hEdit1C, NULL, col1X, 75, col1Width, rowHeight, SWP_NOZORDER);

        HWND hEditSQL = GetDlgItem(hDlg, ID_RESULT_SQL_QUERY);
        if (hEditSQL) SetWindowPos(hEditSQL, NULL, col1X, 100 + rowHeight + 10, col1Width, rowHeight, SWP_NOZORDER);

        if (g_hEditExp) SetWindowPos(g_hEditExp, NULL, col1X, 125 + rowHeight * 2 + 20, col1Width, rowHeight, SWP_NOZORDER);

        int col2X = col1X + col1Width + 15;
        int col2Width = 280;
        if (g_hEditErrors) SetWindowPos(g_hEditErrors, NULL, col2X, 75, col2Width, colHeight, SWP_NOZORDER);

        int col3X = col2X + col2Width + 15;
        int col3Width = width - col3X - 15;
        if (g_hTable) SetWindowPos(g_hTable, NULL, col3X, 75, col3Width, colHeight, SWP_NOZORDER);

        HWND hBtnClose = GetDlgItem(hDlg, ID_RESULT_DIALOG_CLOSE);
        if (hBtnClose) SetWindowPos(hBtnClose, NULL, width - 120, height - 45, 100, 35, SWP_NOZORDER);

        InvalidateRect(hDlg, NULL, TRUE);
        return 0;
    }

    case WM_COMMAND:
        if (LOWORD(wParam) == ID_RESULT_DIALOG_CLOSE) {
            DestroyWindow(hDlg);
            return TRUE;
        }
        break;

    case WM_CLOSE:
        DestroyWindow(hDlg);
        return TRUE;

    case WM_DESTROY: {
        if (g_hResultBgBrush) DeleteObject(g_hResultBgBrush);
        if (g_hResultEditBrush) DeleteObject(g_hResultEditBrush);
        if (g_hResultPanelBrush) DeleteObject(g_hResultPanelBrush);
        if (g_hResultTitleFont) DeleteObject(g_hResultTitleFont);
        if (g_hResultTextFont) DeleteObject(g_hResultTextFont);
        if (g_hResultTableFont) DeleteObject(g_hResultTableFont);

        ResultDialogData* pData = (ResultDialogData*)GetWindowLongPtr(hDlg, GWLP_USERDATA);
        if (pData) delete pData;
        return TRUE;
    }

    case WM_ERASEBKGND: {
        HDC hdc = (HDC)wParam;
        RECT rc;
        GetClientRect(hDlg, &rc);
        FillRect(hdc, &rc, g_hResultBgBrush);
        return TRUE;
    }

    case WM_CTLCOLORSTATIC: {
        HDC hdc = (HDC)wParam;
        HWND hwndCtrl = (HWND)lParam;
        LONG_PTR isTitle = GetWindowLongPtr(hwndCtrl, GWLP_USERDATA);
        if (isTitle == 1) {
            SetTextColor(hdc, RGB(255, 165, 0));  // Оранжевые заголовки
        }
        else {
            SetTextColor(hdc, RGB(200, 200, 200)); // Светло-серые обычные статики WM_CTLCOLOREDIT
        }
        SetBkMode(hdc, TRANSPARENT);
        return (INT_PTR)g_hResultBgBrush;  // Чёрный фон для статиков
    }

    case WM_CTLCOLORBTN: {
        HDC hdc = (HDC)wParam;
        SetTextColor(hdc, RGB(255, 255, 255));
        SetBkColor(hdc, RGB(255, 165, 0));
        static HBRUSH hOrangeBrush = CreateSolidBrush(RGB(255, 165, 0));
        return (INT_PTR)hOrangeBrush;
    }
    }

    return DefWindowProc(hDlg, msg, wParam, lParam);
}








void ShowResultDialog(HWND hParent, const ResultDialogData& data) {
    OutputDebugString(L"\n========== ShowResultDialog ВЫЗВАН ==========\n");

    static bool registered = false;
    if (!registered) {
        WNDCLASS wc = {};
        wc.lpfnWndProc = ResultDialogProc;
        wc.hInstance = hInstance;
        wc.lpszClassName = L"ResultDialogClass";
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.hbrBackground = CreateSolidBrush(RGB(25, 25, 30));  // ← ИЗМЕНЕНО: тёмно-серый/чёрный фон WM_CHAR 
        wc.style = CS_HREDRAW | CS_VREDRAW;

        if (RegisterClass(&wc)) {
            registered = true;
            OutputDebugString(L"✅ ResultDialogClass зарегистрирован\n");
        }
        else {
            OutputDebugString(L"❌ Ошибка регистрации ResultDialogClass\n");
            return;
        }
    }

    int width = 950;
    int height = 650;

    RECT rcParent;
    GetWindowRect(hParent, &rcParent);

    int posX = rcParent.left + (rcParent.right - rcParent.left - width) / 2;
    int posY = rcParent.top + (rcParent.bottom - rcParent.top - height) / 2;

    // Создаём копию данных
    ResultDialogData* pData = new ResultDialogData();
    *pData = data;

    HWND hDlg = CreateWindowEx(
        WS_EX_TOPMOST,  // Добавляем WS_EX_TOPMOST WM_RBUTTONDOWN  hAIButton ID_COMPILE    5003 WM_USER similarity  CreateStartWindow StartWndProc hCenterButtonHome 
        L"ResultDialogClass",
        L"Результаты анализа запроса",
        WS_POPUP | WS_CAPTION | WS_VISIBLE | WS_CLIPCHILDREN,
        posX, posY, width, height,
        hParent, nullptr, hInstance, pData);

    if (hDlg) {
        ShowWindow(hDlg, SW_SHOW);
        UpdateWindow(hDlg);

        // Устанавливаем фокус на диалог ResultDialogProc ID_BACK_LEVELS CreateStartWindow  ID_BACK_LEVELS
        SetForegroundWindow(hDlg);
    }
    else {
        delete pData;
        DWORD err = GetLastError();
        wchar_t errMsg[256];
        wsprintf(errMsg, L"Ошибка создания окна: %d", err);
        MessageBox(hParent, errMsg, L"Ошибка", MB_OK);
    }
}
// 5003
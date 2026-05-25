#include "Database.h"
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#include <locale>
#include <codecvt>

extern "C" {
}

extern void UpdateStatusButton();  // ← ДОБАВЬТЕ ЭТУ СТРОКУ
extern HWND hStartWindow;          // ← ДОБАВЬТЕ ЭТУ СТРОКУ (если нужно)

#include <random>
#include <ctime>

std::string GenerateUniqueHashKey(sqlite3* db) {
    const char charset[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    const int keyLength = 8;

    std::random_device rd;
    std::mt19937 gen(rd() + time(nullptr));
    std::uniform_int_distribution<> dis(0, sizeof(charset) - 2);

    std::string hashKey;
    bool isUnique = false;

    while (!isUnique) {
        hashKey.clear();
        for (int i = 0; i < keyLength; ++i) {
            hashKey += charset[dis(gen)];
        }

        // Проверяем уникальность
        std::string checkSQL = "SELECT COUNT(*) FROM TasksOne WHERE HashKey = ?";
        sqlite3_stmt* stmt = nullptr;
        int count = 0;

        if (sqlite3_prepare_v2(db, checkSQL.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
            sqlite3_bind_text(stmt, 1, hashKey.c_str(), -1, SQLITE_TRANSIENT);
            if (sqlite3_step(stmt) == SQLITE_ROW) {
                count = sqlite3_column_int(stmt, 0);
            }
            sqlite3_finalize(stmt);
        }

        if (count == 0) {
            isUnique = true;
        }
    }

    return hashKey;
}
void AddHashKeysToExistingTasks() {
    sqlite3* db;
    if (sqlite3_open("MainDataBase.db", &db) != SQLITE_OK) {
        std::cout << "❌ Не удалось открыть БД\n";
        return;
    }

    // Находим задачи без HashKey или с пустым HashKey
    const char* selectSQL = "SELECT ID FROM TasksOne WHERE HashKey IS NULL OR HashKey = ''";
    sqlite3_stmt* selectStmt = nullptr;
    int updatedCount = 0;

    if (sqlite3_prepare_v2(db, selectSQL, -1, &selectStmt, nullptr) == SQLITE_OK) {
        while (sqlite3_step(selectStmt) == SQLITE_ROW) {
            int taskID = sqlite3_column_int(selectStmt, 0);
            std::string hashKey = GenerateUniqueHashKey(db);

            std::string updateSQL = "UPDATE TasksOne SET HashKey = ? WHERE ID = ?";
            sqlite3_stmt* updateStmt = nullptr;

            if (sqlite3_prepare_v2(db, updateSQL.c_str(), -1, &updateStmt, nullptr) == SQLITE_OK) {
                sqlite3_bind_text(updateStmt, 1, hashKey.c_str(), -1, SQLITE_TRANSIENT);
                sqlite3_bind_int(updateStmt, 2, taskID);

                if (sqlite3_step(updateStmt) == SQLITE_DONE) {
                    std::cout << "✅ Добавлен HashKey '" << hashKey << "' для задачи ID=" << taskID << "\n";
                    updatedCount++;
                }
                sqlite3_finalize(updateStmt);
            }
        }
        sqlite3_finalize(selectStmt);
    }

    if (updatedCount == 0) {
        std::cout << "ℹ️ Все задачи уже имеют HashKey\n";
    }

    sqlite3_close(db);
}


// **Определение глобальных переменных — только здесь**
extern int g_currentTaskID;
extern int g_currentComplexityID;

std::wstring Utf8ToWstring(const std::string& str)
{
    if (str.empty()) return std::wstring();
    std::wstring_convert<std::codecvt_utf8_utf16<wchar_t>> conv;
    return conv.from_bytes(str);
}

std::string WstringToUtf8(const std::wstring& wstr)
{
    if (wstr.empty()) return std::string();
    std::wstring_convert<std::codecvt_utf8_utf16<wchar_t>> conv;
    return conv.to_bytes(wstr);
}

void CreateDatabase() {
    sqlite3* db;
    if (sqlite3_open("MainDataBase.db", &db) != SQLITE_OK) {
        std::cout << "❌ Не удалось открыть базу данных.\n";
        return;
    }

    char* errMsg = nullptr;

    // ✅ CREATE TABLE для новых баз данных
    const char* createTasks = R"(
        CREATE TABLE IF NOT EXISTS TasksOne (
            ID INTEGER PRIMARY KEY AUTOINCREMENT,
            TaskText TEXT NOT NULL,
            Query1C TEXT DEFAULT '',
            QuerySQL TEXT DEFAULT '',
            Completed INTEGER DEFAULT 0,
            HelpText TEXT DEFAULT '',
            Help INTEGER DEFAULT 0,
            NameTable TEXT DEFAULT '',
            HashKey TEXT DEFAULT ''
        );
        CREATE TABLE IF NOT EXISTS TasksTwo (
            ID INTEGER PRIMARY KEY AUTOINCREMENT,
            TaskText TEXT NOT NULL,
            Query1C TEXT DEFAULT '',
            QuerySQL TEXT DEFAULT '',
            Completed INTEGER DEFAULT 0,
            HelpText TEXT DEFAULT '',
            Help INTEGER DEFAULT 0
        );
        CREATE TABLE IF NOT EXISTS TasksThree (
            ID INTEGER PRIMARY KEY AUTOINCREMENT,
            TaskText TEXT NOT NULL,
            Query1C TEXT DEFAULT '',
            QuerySQL TEXT DEFAULT '',
            Completed INTEGER DEFAULT 0,
            HelpText TEXT DEFAULT '',
            Help INTEGER DEFAULT 0
        );
        CREATE TABLE IF NOT EXISTS TasksFour (
            ID INTEGER PRIMARY KEY AUTOINCREMENT,
            TaskText TEXT NOT NULL,
            Query1C TEXT DEFAULT '',
            QuerySQL TEXT DEFAULT '',
            Completed INTEGER DEFAULT 0,
            HelpText TEXT DEFAULT '',
            Help INTEGER DEFAULT 0
        );
    )";

    if (sqlite3_exec(db, createTasks, nullptr, nullptr, &errMsg) != SQLITE_OK) {
        std::cout << "❌ Ошибка создания таблиц: " << errMsg << "\n";
        sqlite3_free(errMsg);
    }
    else {
        std::cout << "✅ Таблицы TasksOne–Four созданы/обновлены.\n";
    }

    // 🔥 ДОБАВЛЯЕМ НЕДОСТАЮЩИЕ КОЛОНКИ (БЕЗ UNIQUE!)
    const char* addColumns[][2] = {
        {"TasksOne", "ADD COLUMN Score INTEGER DEFAULT 0;"},
        {"TasksTwo", "ADD COLUMN Score INTEGER DEFAULT 0;"},
        {"TasksThree", "ADD COLUMN Score INTEGER DEFAULT 0;"},
        {"TasksFour", "ADD COLUMN Score INTEGER DEFAULT 0;"},
        {"TasksOne", "ADD COLUMN NameTable TEXT DEFAULT '';"},
        {"TasksOne", "ADD COLUMN HashKey TEXT DEFAULT '';"}  // БЕЗ UNIQUE!
    };

    for (int i = 0; i < 6; ++i) {
        std::string alterSQL = "ALTER TABLE " + std::string(addColumns[i][0]) + " " + addColumns[i][1];
        sqlite3_exec(db, alterSQL.c_str(), nullptr, nullptr, &errMsg);
        if (errMsg) {
            if (strstr(errMsg, "duplicate column name") == nullptr) {
                std::cout << "⚠️ " << errMsg << "\n";
            }
            sqlite3_free(errMsg);
            errMsg = nullptr;
        }
    }

    // Остальные таблицы
    const char* createOtherTables[] = {
        "CREATE TABLE IF NOT EXISTS Employees (ID INTEGER PRIMARY KEY AUTOINCREMENT, Name TEXT NOT NULL, Department TEXT NOT NULL, Salary REAL NOT NULL);",
        "CREATE TABLE IF NOT EXISTS Products (ID INTEGER PRIMARY KEY AUTOINCREMENT, ProductName TEXT NOT NULL, Category TEXT NOT NULL, Price REAL NOT NULL, Stock INTEGER NOT NULL);",
        "CREATE TABLE IF NOT EXISTS Orders (ID INTEGER PRIMARY KEY AUTOINCREMENT, OrderDate TEXT NOT NULL, CustomerName TEXT NOT NULL, ProductID INTEGER NOT NULL, Quantity INTEGER NOT NULL);"
    };

    for (int i = 0; i < 3; ++i) {
        if (sqlite3_exec(db, createOtherTables[i], nullptr, nullptr, &errMsg) != SQLITE_OK) {
            std::cout << "❌ Ошибка создания таблицы: " << errMsg << "\n";
            sqlite3_free(errMsg);
        }
        else {
            std::cout << "✅ Таблица создана: " << (i == 0 ? "Employees" : i == 1 ? "Products" : "Orders") << "\n";
        }
    }

    CreateUsersTable();
    CreateCommandInfoTable();

    // 🔥 ЗАПОЛНЯЕМ HASHKEY ДЛЯ ВСЕХ СУЩЕСТВУЮЩИХ ЗАДАЧ
    AddHashKeysToExistingTasks();

    // 🔥 ТЕПЕРЬ ДОБАВЛЯЕМ UNIQUE ОГРАНИЧЕНИЕ
    // Проверяем, есть ли уже индекс UNIQUE
    const char* checkIndexSQL = "SELECT name FROM sqlite_master WHERE type='index' AND name='idx_TasksOne_HashKey';";
    sqlite3_stmt* idxStmt = nullptr;
    int indexExists = 0;

    if (sqlite3_prepare_v2(db, checkIndexSQL, -1, &idxStmt, nullptr) == SQLITE_OK) {
        if (sqlite3_step(idxStmt) == SQLITE_ROW) {
            indexExists = 1;
        }
        sqlite3_finalize(idxStmt);
    }

    if (!indexExists) {
        // Создаём UNIQUE индекс
        std::string createIndexSQL = "CREATE UNIQUE INDEX IF NOT EXISTS idx_TasksOne_HashKey ON TasksOne(HashKey);";
        if (sqlite3_exec(db, createIndexSQL.c_str(), nullptr, nullptr, &errMsg) != SQLITE_OK) {
            std::cout << "⚠️ Не удалось создать UNIQUE индекс: " << errMsg << "\n";
            sqlite3_free(errMsg);
        }
        else {
            std::cout << "✅ Создан UNIQUE индекс для HashKey\n";
        }
    }

    AddDefaultAdmin(db);
    sqlite3_close(db);
    std::cout << "✅ База данных успешно создана/обновлена.\n";
}

// Добавьте эту функцию перед CreateDatabase() или после нее
void AddDefaultAdmin(sqlite3* db) {
    // Проверяем, существует ли пользователь 'admin'
    const char* checkSQL = "SELECT COUNT(*) FROM Users WHERE Nickname = 'admin';";
    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(db, checkSQL, -1, &stmt, nullptr) == SQLITE_OK) {
        int count = 0;
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            count = sqlite3_column_int(stmt, 0);
        }
        sqlite3_finalize(stmt);

        if (count == 0) {
            // Создаем администратора
            const char* insertSQL = R"(
                INSERT INTO Users (UserID, Nickname, Password, CompletedTasks, TotalScore, Expert)
                VALUES (100000, 'admin', '54321', 0, 0, 1);
            )";

            char* errMsg = nullptr;
            if (sqlite3_exec(db, insertSQL, nullptr, nullptr, &errMsg) != SQLITE_OK) {
                std::cout << "❌ Ошибка создания администратора: " << errMsg << "\n";
                sqlite3_free(errMsg);
            }
            else {
                std::cout << "✅ Администратор создан: admin / 54321\n";
            }
        }
        else {
            std::cout << "ℹ️ Администратор уже существует\n";
        }
    }
}




// -------------------------
// Получение задачи по ID
TaskData GetTaskByID(int taskID)
{
    return GetTaskByIDAndComplexity(taskID, g_currentComplexityID);
}


TaskData GetTaskByIDAndComplexity(int taskID, int complexityID) {
    sqlite3* db;
    if (sqlite3_open("MainDataBase.db", &db) != SQLITE_OK) {
        return TaskData{};
    }

    const char* table = nullptr;
    switch (complexityID) {
    case 1: table = "TasksOne"; break;
    case 2: table = "TasksTwo"; break;
    case 3: table = "TasksThree"; break;
    case 4: table = "TasksFour"; break;
    default: sqlite3_close(db); return TaskData{};
    }

    // Формируем SQL-запрос в зависимости от сложности
    std::string sql;
    if (complexityID == 1) {
        sql = "SELECT ID, TaskText, Query1C, QuerySQL, Completed, HelpText, Help, NameTable, HashKey FROM " + std::string(table) + " WHERE ID = ?";
    }
    else {
        sql = "SELECT ID, TaskText, Query1C, QuerySQL, Completed, HelpText, Help FROM " + std::string(table) + " WHERE ID = ?";
    }

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        std::cout << "❌ Ошибка подготовки запроса: " << sqlite3_errmsg(db) << "\n";
        sqlite3_close(db);
        return TaskData{};
    }

    sqlite3_bind_int(stmt, 1, taskID);

    TaskData task{};
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        task.id = sqlite3_column_int(stmt, 0);

        const void* textPtr = sqlite3_column_text16(stmt, 1);
        if (textPtr) task.taskText = std::wstring(reinterpret_cast<const wchar_t*>(textPtr));

        const void* q1cPtr = sqlite3_column_text16(stmt, 2);
        if (q1cPtr) task.query1C = std::wstring(reinterpret_cast<const wchar_t*>(q1cPtr));

        const void* qsqlPtr = sqlite3_column_text16(stmt, 3);
        if (qsqlPtr) task.querySQL = std::wstring(reinterpret_cast<const wchar_t*>(qsqlPtr));

        task.completed = sqlite3_column_int(stmt, 4);

        const unsigned char* helpTextUtf8 = sqlite3_column_text(stmt, 5);
        if (helpTextUtf8) {
            std::string helpStr = reinterpret_cast<const char*>(helpTextUtf8);
            task.HelpText = Utf8ToWstring(helpStr);
        }

        task.Help = sqlite3_column_int(stmt, 6);

        // 🔥 ЗАГРУЖАЕМ NameTable ТОЛЬКО ДЛЯ TasksOne
        if (complexityID == 1 && sqlite3_column_count(stmt) > 7) {
            const unsigned char* nameTableUtf8 = sqlite3_column_text(stmt, 7);
            if (nameTableUtf8) {
                std::string nameTableStr = reinterpret_cast<const char*>(nameTableUtf8);
                task.nameTable = Utf8ToWstring(nameTableStr);
            }
        }

        // 🔥🔥🔥 ЗАГРУЖАЕМ HashKey ТОЛЬКО ДЛЯ TasksOne (ПРАВИЛЬНОЕ МЕСТО!)
        if (complexityID == 1 && sqlite3_column_count(stmt) > 8) {
            const unsigned char* hashKeyUtf8 = sqlite3_column_text(stmt, 8);
            if (hashKeyUtf8) {
                std::string hashKeyStr = reinterpret_cast<const char*>(hashKeyUtf8);
                task.hashKey = Utf8ToWstring(hashKeyStr);
            }
        }
    }

    sqlite3_finalize(stmt);
    sqlite3_close(db);
    return task;
}

// Функция для пересчета completedTasks и totalScore пользователя
bool RecalculateUserStats(int userID) {
    sqlite3* db;
    if (sqlite3_open("MainDataBase.db", &db) != SQLITE_OK) {
        return false;
    }

    // Получаем пользователя
    User user;
    if (!GetUserByID(userID, user)) {
        sqlite3_close(db);
        return false;
    }

    int totalCompletedTasks = 0;

    // Считаем количество выполненных задач
    struct SectionInfo {
        std::wstring completedList;
        int complexityID;
    };

    SectionInfo sections[] = {
        { user.completedTasksOne, 1 },
        { user.completedTasksTwo, 2 },
        { user.completedTasksThree, 3 },
        { user.completedTasksFour, 4 }
    };

    for (const auto& section : sections) {
        if (section.completedList.empty()) continue;

        // Парсим список выполненных задач
        size_t pos = 0;
        std::wstring str = section.completedList;

        // Просто считаем количество ID в строке
        int taskCount = 1; // как минимум одна задача есть
        for (size_t i = 0; i < str.length(); i++) {
            if (str[i] == L',') taskCount++;
        }
        totalCompletedTasks += taskCount;
    }

    sqlite3_close(db);

    // totalScore = количество выполненных заданий
    return UpdateUserStats(userID, totalCompletedTasks, totalCompletedTasks);
}

// Функция для установки баллов для всех задач (вызывается один раз)
void InitializeTaskScores() {
    sqlite3* db;
    if (sqlite3_open("MainDataBase.db", &db) != SQLITE_OK) {
        std::cout << "❌ Не удалось открыть БД\n";
        return;
    }

    const char* tables[] = { "TasksOne", "TasksTwo", "TasksThree", "TasksFour" };

    for (const char* table : tables) {
        // Проверяем, есть ли уже установленные баллы
        std::string checkSQL = "SELECT COUNT(*) FROM " + std::string(table) + " WHERE Score > 0";
        sqlite3_stmt* stmt = nullptr;
        int hasScores = 0;

        if (sqlite3_prepare_v2(db, checkSQL.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
            if (sqlite3_step(stmt) == SQLITE_ROW) {
                hasScores = sqlite3_column_int(stmt, 0);
            }
            sqlite3_finalize(stmt);
        }

        if (hasScores == 0) {
            // Устанавливаем баллы (например, 10 баллов за задачу)
            std::string updateSQL = "UPDATE " + std::string(table) + " SET Score = 10 WHERE Score = 0";
            char* errMsg = nullptr;
            if (sqlite3_exec(db, updateSQL.c_str(), nullptr, nullptr, &errMsg) != SQLITE_OK) {
                std::cout << "❌ Ошибка установки баллов для " << table << ": " << errMsg << "\n";
                sqlite3_free(errMsg);
            }
            else {
                std::cout << "✅ Установлены баллы для " << table << "\n";
            }
        }
    }

    sqlite3_close(db);
}

// Получение максимального ID задачи для сложности
int GetMaxTaskID(int complexityID)
{
    sqlite3* db;
    if (sqlite3_open("MainDataBase.db", &db) != SQLITE_OK)
        return 0;

    sqlite3_stmt* stmt = nullptr;
    const char* sql = nullptr;

    switch (complexityID)
    {
    case 1: sql = "SELECT COUNT(*) FROM TasksOne"; break;
    case 2: sql = "SELECT COUNT(*) FROM TasksTwo"; break;
    case 3: sql = "SELECT COUNT(*) FROM TasksThree"; break;
    case 4: sql = "SELECT COUNT(*) FROM TasksFour"; break;
    default:
        sqlite3_close(db);
        return 0;
    }

    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK)
    {
        sqlite3_close(db);
        return 0;
    }

    int maxID = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW)
        maxID = sqlite3_column_int(stmt, 0);

    sqlite3_finalize(stmt);
    sqlite3_close(db);
    return maxID;
}

// Создание таблицы Command_Info
// Создание таблицы Command_Info
void CreateCommandInfoTable() {
    sqlite3* db;
    if (sqlite3_open("MainDataBase.db", &db) != SQLITE_OK) {
        std::cout << "❌ Не удалось открыть базу данных для Command_Info\n";
        return;
    }

    char* errMsg = nullptr;

    // Создаём таблицу с нужными полями
    const char* createTable = R"(
        CREATE TABLE IF NOT EXISTS Command_Info (
            ID INTEGER PRIMARY KEY AUTOINCREMENT,
            sql_1c TEXT NOT NULL,
            sql_lite TEXT NOT NULL,
            description TEXT NOT NULL
        );
    )";

    if (sqlite3_exec(db, createTable, nullptr, nullptr, &errMsg) != SQLITE_OK) {
        std::cout << "❌ Ошибка создания таблицы Command_Info: " << errMsg << "\n";
        sqlite3_free(errMsg);
    }
    else {
        std::cout << "✅ Таблица Command_Info создана\n";
    }

    sqlite3_close(db);
}

void PrintAllTasksOneWithBordersSimplified()
{
    sqlite3* db;
    if (sqlite3_open("MainDataBase.db", &db) != SQLITE_OK)
    {
        std::cout << "Не удалось открыть базу данных.\n";
        return;
    }

    const char* sql = "SELECT ID, TaskText, Query1C, QuerySQL, Completed FROM TasksOne";
    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK)
    {
        std::cout << "Ошибка подготовки запроса.\n";
        sqlite3_close(db);
        return;
    }

    // Заголовки столбцов
    std::vector<std::string> headers = { "ID", "TaskText", "Query1C", "QuerySQL", "Completed" };
    std::vector<int> widths = { 5, 30, 15, 15, 10 }; // ширины столбцов

    auto printBorder = [&]() {
        for (size_t i = 0; i < widths.size(); ++i)
        {
            std::cout << "+";
            for (int j = 0; j < widths[i]; ++j) std::cout << "-";
        }
        std::cout << "+\n";
        };

    // Печатаем заголовок
    printBorder();
    for (size_t i = 0; i < headers.size(); ++i)
    {
        std::cout << "| " << headers[i];
        for (int j = 0; j < widths[i] - (int)headers[i].size() - 1; ++j) std::cout << " ";
    }
    std::cout << "|\n";
    printBorder();

    // Печатаем данные
    while (sqlite3_step(stmt) == SQLITE_ROW)
    {
        int id = sqlite3_column_int(stmt, 0);

        const char* taskText = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
        const char* query1C = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
        const char* querySQL = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
        int completed = sqlite3_column_int(stmt, 4);

        std::vector<std::string> row = {
            std::to_string(id),
            taskText ? taskText : "",
            query1C ? query1C : "",
            querySQL ? querySQL : "",
            std::to_string(completed)
        };

        for (size_t i = 0; i < row.size(); ++i)
        {
            std::cout << "| " << row[i];
            for (int j = 0; j < widths[i] - (int)row[i].size() - 1; ++j) std::cout << " ";
        }
        std::cout << "|\n";
    }

    printBorder();

    sqlite3_finalize(stmt);
    sqlite3_close(db);
}

// ============================================
// РЕАЛИЗАЦИЯ ФУНКЦИЙ ДЛЯ РАБОТЫ С ПОЛЬЗОВАТЕЛЯМИ
// ============================================

bool CreateUsersTable() {
    sqlite3* db;
    if (sqlite3_open("MainDataBase.db", &db) != SQLITE_OK) {
        std::cout << "❌ Не удалось открыть базу данных\n";
        return false;
    }

    // Проверяем существование таблицы
    const char* tableCheckSQL = "SELECT name FROM sqlite_master WHERE type='table' AND name='Users';";
    sqlite3_stmt* tableStmt = nullptr;
    bool tableExists = false;

    if (sqlite3_prepare_v2(db, tableCheckSQL, -1, &tableStmt, nullptr) == SQLITE_OK) {
        if (sqlite3_step(tableStmt) == SQLITE_ROW) {
            tableExists = true;
        }
        sqlite3_finalize(tableStmt);
    }

    if (!tableExists) {
        // СОЗДАЕМ НОВУЮ ТАБЛИЦУ С НОВЫМИ ПОЛЯМИ (добавляем Access45)
        const char* createTableSQL = R"(
            CREATE TABLE Users (
                UserID INTEGER PRIMARY KEY CHECK (UserID >= 100000 AND UserID <= 999999),
                Nickname TEXT NOT NULL UNIQUE,
                Password TEXT NOT NULL,
                CompletedTasks INTEGER DEFAULT 0,
                TotalScore INTEGER DEFAULT 0,
                RegistrationDate DATETIME DEFAULT CURRENT_TIMESTAMP,
                LastLogin DATETIME,
                Expert INTEGER DEFAULT 0,
                CompletedOne TEXT DEFAULT '',
                CompletedTwo TEXT DEFAULT '',
                CompletedThree TEXT DEFAULT '',
                CompletedFour TEXT DEFAULT '',
                Access45 INTEGER DEFAULT 0,
                CHECK (length(Password) >= 4)
            );
        )";

        char* errMsg = nullptr;
        if (sqlite3_exec(db, createTableSQL, nullptr, nullptr, &errMsg) != SQLITE_OK) {
            std::cout << "❌ Ошибка создания таблицы Users: " << errMsg << "\n";
            sqlite3_free(errMsg);
            sqlite3_close(db);
            return false;
        }
        std::cout << "✅ Таблица Users создана с новыми полями (добавлено Access45)\n";
    }
    else {
        // ТАБЛИЦА СУЩЕСТВУЕТ - ДОБАВЛЯЕМ НЕДОСТАЮЩИЕ ПОЛЯ
        std::cout << "📝 Таблица Users существует, проверяем колонки...\n";

        const char* checkColumnSQL = "PRAGMA table_info(Users);";
        sqlite3_stmt* stmt = nullptr;
        bool hasCompletedOne = false, hasCompletedTwo = false;
        bool hasCompletedThree = false, hasCompletedFour = false;
        bool hasExpertColumn = false, hasLastLoginColumn = false;
        bool hasAccess45 = false;

        if (sqlite3_prepare_v2(db, checkColumnSQL, -1, &stmt, nullptr) == SQLITE_OK) {
            while (sqlite3_step(stmt) == SQLITE_ROW) {
                const char* columnName = (const char*)sqlite3_column_text(stmt, 1);
                if (columnName) {
                    if (strcmp(columnName, "Expert") == 0) hasExpertColumn = true;
                    if (strcmp(columnName, "LastLogin") == 0) hasLastLoginColumn = true;
                    if (strcmp(columnName, "CompletedOne") == 0) hasCompletedOne = true;
                    if (strcmp(columnName, "CompletedTwo") == 0) hasCompletedTwo = true;
                    if (strcmp(columnName, "CompletedThree") == 0) hasCompletedThree = true;
                    if (strcmp(columnName, "CompletedFour") == 0) hasCompletedFour = true;
                    if (strcmp(columnName, "Access45") == 0) hasAccess45 = true;
                }
            }
            sqlite3_finalize(stmt);
        }

        char* errMsg = nullptr;

        // Добавляем недостающие колонки
        if (!hasExpertColumn) {
            sqlite3_exec(db, "ALTER TABLE Users ADD COLUMN Expert INTEGER DEFAULT 0;", nullptr, nullptr, &errMsg);
            if (errMsg) { sqlite3_free(errMsg); errMsg = nullptr; }
        }
        if (!hasLastLoginColumn) {
            sqlite3_exec(db, "ALTER TABLE Users ADD COLUMN LastLogin DATETIME;", nullptr, nullptr, &errMsg);
            if (errMsg) { sqlite3_free(errMsg); errMsg = nullptr; }
        }
        if (!hasCompletedOne) {
            sqlite3_exec(db, "ALTER TABLE Users ADD COLUMN CompletedOne TEXT DEFAULT '';", nullptr, nullptr, &errMsg);
            if (errMsg) { sqlite3_free(errMsg); errMsg = nullptr; }
            std::cout << "✅ Добавлена колонка CompletedOne\n";
        }
        if (!hasCompletedTwo) {
            sqlite3_exec(db, "ALTER TABLE Users ADD COLUMN CompletedTwo TEXT DEFAULT '';", nullptr, nullptr, &errMsg);
            if (errMsg) { sqlite3_free(errMsg); errMsg = nullptr; }
            std::cout << "✅ Добавлена колонка CompletedTwo\n";
        }
        if (!hasCompletedThree) {
            sqlite3_exec(db, "ALTER TABLE Users ADD COLUMN CompletedThree TEXT DEFAULT '';", nullptr, nullptr, &errMsg);
            if (errMsg) { sqlite3_free(errMsg); errMsg = nullptr; }
            std::cout << "✅ Добавлена колонка CompletedThree\n";
        }
        if (!hasCompletedFour) {
            sqlite3_exec(db, "ALTER TABLE Users ADD COLUMN CompletedFour TEXT DEFAULT '';", nullptr, nullptr, &errMsg);
            if (errMsg) { sqlite3_free(errMsg); errMsg = nullptr; }
            std::cout << "✅ Добавлена колонка CompletedFour\n";
        }
        if (!hasAccess45) {
            sqlite3_exec(db, "ALTER TABLE Users ADD COLUMN Access45 INTEGER DEFAULT 0;", nullptr, nullptr, &errMsg);
            if (errMsg) { sqlite3_free(errMsg); errMsg = nullptr; }
            std::cout << "✅ Добавлена колонка Access45 (доступ к разделам 4 и 5)\n";
        }
    }

    sqlite3_close(db);
    return true;
}

bool RegisterUser(int userID, const std::wstring& nickname, const std::wstring& password) {
    // Проверка, что ID 6-значный
    if (userID < 100000 || userID > 999999) {
        std::cout << "❌ ID должен быть 6-значным числом (100000-999999)\n";
        return false;
    }

    // Проверка длины пароля
    if (password.length() < 4) {
        std::cout << "❌ Пароль должен быть не менее 4 символов\n";
        return false;
    }

    // Проверка длины никнейма
    if (nickname.empty() || nickname.length() > 50) {
        std::cout << "❌ Никнейм должен быть от 1 до 50 символов\n";
        return false;
    }

    sqlite3* db;
    if (sqlite3_open("MainDataBase.db", &db) != SQLITE_OK) {
        std::cout << "❌ Не удалось открыть БД\n";
        return false;
    }

    // Проверка существования пользователя
    if (UserExists(userID)) {
        std::cout << "❌ Пользователь с ID " << userID << " уже существует\n";
        sqlite3_close(db);
        return false;
    }

    if (UserExistsByNickname(nickname)) {
        std::cout << "❌ Пользователь с никнеймом " << WstringToUtf8(nickname) << " уже существует\n";
        sqlite3_close(db);
        return false;
    }

    // 🔥 ИЗМЕНЕННЫЙ SQL - добавили CompletedOne/Two/Three/Four
    std::string sql = "INSERT INTO Users (UserID, Nickname, Password, CompletedTasks, TotalScore, Expert, CompletedOne, CompletedTwo, CompletedThree, CompletedFour) VALUES (?, ?, ?, 0, 0, 0, '', '', '', '')";
    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        std::cout << "❌ Ошибка подготовки запроса: " << sqlite3_errmsg(db) << "\n";
        sqlite3_close(db);
        return false;
    }

    std::string nicknameUTF8 = WstringToUtf8(nickname);
    std::string passwordUTF8 = WstringToUtf8(password);

    sqlite3_bind_int(stmt, 1, userID);
    sqlite3_bind_text(stmt, 2, nicknameUTF8.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, passwordUTF8.c_str(), -1, SQLITE_TRANSIENT);

    bool success = (sqlite3_step(stmt) == SQLITE_DONE);

    if (!success) {
        std::cout << "❌ Ошибка регистрации: " << sqlite3_errmsg(db) << "\n";
    }

    sqlite3_finalize(stmt);
    sqlite3_close(db);

    if (success) {
        std::cout << "✅ Пользователь " << WstringToUtf8(nickname) << " (ID: " << userID << ") успешно зарегистрирован!\n";
    }

    return success;
}

bool LoginUser(int userID, const std::wstring& password, User& outUser) {
    sqlite3* db;
    if (sqlite3_open("MainDataBase.db", &db) != SQLITE_OK) {
        return false;
    }

    std::string sql = "SELECT UserID, Nickname, Password, CompletedTasks, TotalScore FROM Users WHERE UserID = ?";
    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        sqlite3_close(db);
        return false;
    }

    sqlite3_bind_int(stmt, 1, userID);

    bool success = false;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        std::string storedPassword = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
        std::string inputPassword = WstringToUtf8(password);

        if (storedPassword == inputPassword) {
            outUser.userID = sqlite3_column_int(stmt, 0);

            const char* nicknamePtr = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
            if (nicknamePtr) outUser.nickname = Utf8ToWstring(nicknamePtr);

            outUser.completedTasks = sqlite3_column_int(stmt, 3);
            outUser.totalScore = sqlite3_column_int(stmt, 4);
            outUser.password = password; // сохраняем пароль

            // Обновляем время последнего входа
            std::string updateSQL = "UPDATE Users SET LastLogin = CURRENT_TIMESTAMP WHERE UserID = ?";
            sqlite3_stmt* updateStmt = nullptr;
            if (sqlite3_prepare_v2(db, updateSQL.c_str(), -1, &updateStmt, nullptr) == SQLITE_OK) {
                sqlite3_bind_int(updateStmt, 1, userID);
                sqlite3_step(updateStmt);
                sqlite3_finalize(updateStmt);
            }

            success = true;
        }
    }

    sqlite3_finalize(stmt);
    sqlite3_close(db);
    return success;
}

bool UserExists(int userID) {
    sqlite3* db;
    if (sqlite3_open("MainDataBase.db", &db) != SQLITE_OK) {
        return false;
    }

    std::string sql = "SELECT COUNT(*) FROM Users WHERE UserID = ?";
    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        sqlite3_close(db);
        return false;
    }

    sqlite3_bind_int(stmt, 1, userID);

    int count = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        count = sqlite3_column_int(stmt, 0);
    }

    sqlite3_finalize(stmt);
    sqlite3_close(db);
    return count > 0;
}

bool UserExistsByNickname(const std::wstring& nickname) {
    sqlite3* db;
    if (sqlite3_open("MainDataBase.db", &db) != SQLITE_OK) {
        return false;
    }

    std::string sql = "SELECT COUNT(*) FROM Users WHERE Nickname = ?";
    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        sqlite3_close(db);
        return false;
    }

    std::string nicknameUTF8 = WstringToUtf8(nickname);
    sqlite3_bind_text(stmt, 1, nicknameUTF8.c_str(), -1, SQLITE_TRANSIENT);

    int count = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        count = sqlite3_column_int(stmt, 0);
    }

    sqlite3_finalize(stmt);
    sqlite3_close(db);
    return count > 0;
}

// Database.cpp - проверьте реализацию
bool UpdateUserAccess45(int userID, int access45) {
    sqlite3* db;
    if (sqlite3_open("MainDataBase.db", &db) != SQLITE_OK) {
        OutputDebugString(L"❌ UpdateUserAccess45: не удалось открыть БД\n");
        return false;
    }

    std::string sql = "UPDATE Users SET Access45 = ? WHERE UserID = ?";
    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        OutputDebugString(L"❌ UpdateUserAccess45: ошибка подготовки запроса\n");
        sqlite3_close(db);
        return false;
    }

    sqlite3_bind_int(stmt, 1, access45);
    sqlite3_bind_int(stmt, 2, userID);

    bool success = (sqlite3_step(stmt) == SQLITE_DONE);

    if (success) {
        wchar_t debugMsg[256];
        wsprintf(debugMsg, L"✅ UpdateUserAccess45: userID=%d, access45=%d\n", userID, access45);
        OutputDebugString(debugMsg);
    }
    else {
        OutputDebugString(L"❌ UpdateUserAccess45: ошибка выполнения запроса\n");
    }

    sqlite3_finalize(stmt);
    sqlite3_close(db);

    return success;
}

// Database.cpp - добавьте эту функцию
bool GetUserByID(int userID, User& user) {
    sqlite3* db;
    if (sqlite3_open("MainDataBase.db", &db) != SQLITE_OK) {
        return false;
    }

    // ДОБАВЛЯЕМ Access45 В SELECT
    std::string sql = "SELECT UserID, Nickname, Password, CompletedTasks, TotalScore, "
        "Expert, CompletedOne, CompletedTwo, CompletedThree, CompletedFour, Access45 "
        "FROM Users WHERE UserID = ?";
    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        sqlite3_close(db);
        return false;
    }

    sqlite3_bind_int(stmt, 1, userID);

    bool found = false;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        user.userID = sqlite3_column_int(stmt, 0);

        const char* nicknamePtr = (const char*)sqlite3_column_text(stmt, 1);
        if (nicknamePtr) user.nickname = Utf8ToWstring(nicknamePtr);

        const char* passwordPtr = (const char*)sqlite3_column_text(stmt, 2);
        if (passwordPtr) user.password = Utf8ToWstring(passwordPtr);

        user.completedTasks = sqlite3_column_int(stmt, 3);
        user.totalScore = sqlite3_column_int(stmt, 4);
        user.isExpert = sqlite3_column_int(stmt, 5) != 0;

        const char* comp1 = (const char*)sqlite3_column_text(stmt, 6);
        const char* comp2 = (const char*)sqlite3_column_text(stmt, 7);
        const char* comp3 = (const char*)sqlite3_column_text(stmt, 8);
        const char* comp4 = (const char*)sqlite3_column_text(stmt, 9);

        user.completedTasksOne = comp1 ? Utf8ToWstring(comp1) : L"";
        user.completedTasksTwo = comp2 ? Utf8ToWstring(comp2) : L"";
        user.completedTasksThree = comp3 ? Utf8ToWstring(comp3) : L"";
        user.completedTasksFour = comp4 ? Utf8ToWstring(comp4) : L"";

        // ЗАГРУЖАЕМ Access45
        user.access45 = sqlite3_column_int(stmt, 10);

        found = true;
    }

    sqlite3_finalize(stmt);
    sqlite3_close(db);
    return found;
}

// Database.cpp - исправленная версия GetUserByID
// Database.cpp - если нужна версия, которая возвращает User (не по ссылке)
User GetUserByID(int userID) {
    User user;
    user.userID = -1;

    sqlite3* db;
    if (sqlite3_open("MainDataBase.db", &db) != SQLITE_OK) {
        return user;
    }

    std::string sql = "SELECT UserID, Nickname, Password, CompletedTasks, TotalScore, "
        "Expert, CompletedOne, CompletedTwo, CompletedThree, CompletedFour "
        "FROM Users WHERE UserID = ?";
    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_int(stmt, 1, userID);

        if (sqlite3_step(stmt) == SQLITE_ROW) {
            user.userID = sqlite3_column_int(stmt, 0);

            const char* nicknamePtr = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
            if (nicknamePtr) user.nickname = Utf8ToWstring(nicknamePtr);

            const char* passwordPtr = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
            if (passwordPtr) user.password = Utf8ToWstring(passwordPtr);

            user.completedTasks = sqlite3_column_int(stmt, 3);
            user.totalScore = sqlite3_column_int(stmt, 4);
            user.isExpert = sqlite3_column_int(stmt, 5) != 0;

            const char* comp1 = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 6));
            const char* comp2 = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 7));
            const char* comp3 = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 8));
            const char* comp4 = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 9));

            user.completedTasksOne = comp1 ? Utf8ToWstring(comp1) : L"";
            user.completedTasksTwo = comp2 ? Utf8ToWstring(comp2) : L"";
            user.completedTasksThree = comp3 ? Utf8ToWstring(comp3) : L"";
            user.completedTasksFour = comp4 ? Utf8ToWstring(comp4) : L"";
        }

        sqlite3_finalize(stmt);
    }

    sqlite3_close(db);
    return user;
}



User GetUserByNickname(const std::wstring& nickname) {
    User user;
    user.userID = -1;

    sqlite3* db;
    if (sqlite3_open("MainDataBase.db", &db) != SQLITE_OK) {
        return user;
    }

    std::string sql = "SELECT UserID, Nickname, CompletedTasks, TotalScore FROM Users WHERE Nickname = ?";
    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        std::string nicknameUTF8 = WstringToUtf8(nickname);
        sqlite3_bind_text(stmt, 1, nicknameUTF8.c_str(), -1, SQLITE_TRANSIENT);

        if (sqlite3_step(stmt) == SQLITE_ROW) {
            user.userID = sqlite3_column_int(stmt, 0);

            const char* nicknamePtr = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
            if (nicknamePtr) user.nickname = Utf8ToWstring(nicknamePtr);

            user.completedTasks = sqlite3_column_int(stmt, 2);
            user.totalScore = sqlite3_column_int(stmt, 3);
        }

        sqlite3_finalize(stmt);
    }

    sqlite3_close(db);
    return user;
}

bool UpdateUserStats(int userID, int completedTasks, int totalScore) {
    sqlite3* db;
    if (sqlite3_open("MainDataBase.db", &db) != SQLITE_OK) {
        return false;
    }

    std::string sql = "UPDATE Users SET CompletedTasks = ?, TotalScore = ? WHERE UserID = ?";
    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        sqlite3_close(db);
        return false;
    }

    sqlite3_bind_int(stmt, 1, completedTasks);
    sqlite3_bind_int(stmt, 2, totalScore);
    sqlite3_bind_int(stmt, 3, userID);

    bool success = (sqlite3_step(stmt) == SQLITE_DONE);

    sqlite3_finalize(stmt);
    sqlite3_close(db);
    return success;
}

bool AddUserScore(int userID, int scoreToAdd) {
    User user = GetUserByID(userID);
    if (user.userID == -1) return false;

    return UpdateUserStats(userID, user.completedTasks, user.totalScore + scoreToAdd);
}

bool IncrementCompletedTasks(int userID) {
    User user = GetUserByID(userID);
    if (user.userID == -1) return false;

    return UpdateUserStats(userID, user.completedTasks + 1, user.totalScore);
}

std::vector<User> GetAllUsers() {
    std::vector<User> users;

    sqlite3* db;
    if (sqlite3_open("MainDataBase.db", &db) != SQLITE_OK) {
        return users;
    }

    // ДОБАВЛЯЕМ ВСЕ ПОЛЯ В SELECT
    std::string sql = "SELECT UserID, Nickname, CompletedTasks, TotalScore, Expert, "
        "CompletedOne, CompletedTwo, CompletedThree, CompletedFour, Access45 "  // Добавили Access45
        "FROM Users ORDER BY TotalScore DESC";
    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            User user;
            user.userID = sqlite3_column_int(stmt, 0);

            const char* nicknamePtr = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
            if (nicknamePtr) user.nickname = Utf8ToWstring(nicknamePtr);

            user.completedTasks = sqlite3_column_int(stmt, 2);
            user.totalScore = sqlite3_column_int(stmt, 3);
            user.isExpert = sqlite3_column_int(stmt, 4) != 0;

            // ЗАГРУЖАЕМ СПИСКИ ВЫПОЛНЕННЫХ ЗАДАЧ
            const char* comp1 = (const char*)sqlite3_column_text(stmt, 5);
            const char* comp2 = (const char*)sqlite3_column_text(stmt, 6);
            const char* comp3 = (const char*)sqlite3_column_text(stmt, 7);
            const char* comp4 = (const char*)sqlite3_column_text(stmt, 8);

            user.completedTasksOne = comp1 ? Utf8ToWstring(comp1) : L"";
            user.completedTasksTwo = comp2 ? Utf8ToWstring(comp2) : L"";
            user.completedTasksThree = comp3 ? Utf8ToWstring(comp3) : L"";
            user.completedTasksFour = comp4 ? Utf8ToWstring(comp4) : L"";

            user.access45 = sqlite3_column_int(stmt, 9);  // Индекс 9 - поле Access45

            // ОТЛАДКА
            wchar_t dbg[512];
            wsprintf(dbg, L"GetAllUsers: user=%d, comp1='%s', comp2='%s', comp3='%s', comp4='%s'\n",
                user.userID, user.completedTasksOne.c_str(), user.completedTasksTwo.c_str(),
                user.completedTasksThree.c_str(), user.completedTasksFour.c_str());
            OutputDebugString(dbg);

            users.push_back(user);
        }
        sqlite3_finalize(stmt);
    }

    sqlite3_close(db);
    return users;
}

bool DeleteUser(int userID) {
    sqlite3* db;
    if (sqlite3_open("MainDataBase.db", &db) != SQLITE_OK) {
        return false;
    }

    std::string sql = "DELETE FROM Users WHERE UserID = ?";
    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        sqlite3_close(db);
        return false;
    }

    sqlite3_bind_int(stmt, 1, userID);

    bool success = (sqlite3_step(stmt) == SQLITE_DONE);

    sqlite3_finalize(stmt);
    sqlite3_close(db);
    return success;
}


bool SaveUserTaskProgress(int userID, int taskID, int complexityID, bool completed, int score) {
    sqlite3* db;
    if (sqlite3_open("MainDataBase.db", &db) != SQLITE_OK) {
        return false;
    }

    std::string sql = R"(
        INSERT OR REPLACE INTO UserProgress (UserID, TaskID, ComplexityID, Completed, Score, LastAttempt)
        VALUES (?, ?, ?, ?, ?, CURRENT_TIMESTAMP)
    )";

    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        sqlite3_close(db);
        return false;
    }

    sqlite3_bind_int(stmt, 1, userID);
    sqlite3_bind_int(stmt, 2, taskID);
    sqlite3_bind_int(stmt, 3, complexityID);
    sqlite3_bind_int(stmt, 4, completed ? 1 : 0);
    sqlite3_bind_int(stmt, 5, score);

    bool success = (sqlite3_step(stmt) == SQLITE_DONE);

    sqlite3_finalize(stmt);
    sqlite3_close(db);

    // Если задача выполнена, обновляем общую статистику пользователя
    if (success && completed) {
        IncrementCompletedTasks(userID);
        AddUserScore(userID, score);
    }

    return success;
}

// Database.cpp
bool ResetPassword(int userID, const std::wstring& newPassword)
{
    sqlite3* db;
    // 🔥 ИСПРАВЛЕНО: используем правильное имя базы данных
    int rc = sqlite3_open("MainDataBase.db", &db);
    if (rc != SQLITE_OK)
    {
        sqlite3_close(db);
        return false;
    }

    // Сначала проверяем, существует ли пользователь с таким ID
    std::string checkSql = "SELECT COUNT(*) FROM Users WHERE UserID = " + std::to_string(userID);

    sqlite3_stmt* stmt;
    rc = sqlite3_prepare_v2(db, checkSql.c_str(), -1, &stmt, nullptr);
    if (rc != SQLITE_OK)
    {
        sqlite3_finalize(stmt);
        sqlite3_close(db);
        return false;
    }

    int count = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW)
    {
        count = sqlite3_column_int(stmt, 0);
    }
    sqlite3_finalize(stmt);

    // Если пользователь не найден
    if (count == 0)
    {
        sqlite3_close(db);
        return false;
    }

    // Обновляем пароль
    std::string newPasswordUTF8 = WstringToUtf8(newPassword);
    std::string sql = "UPDATE Users SET Password = ? WHERE UserID = ?";

    sqlite3_stmt* updateStmt = nullptr;
    rc = sqlite3_prepare_v2(db, sql.c_str(), -1, &updateStmt, nullptr);
    if (rc != SQLITE_OK)
    {
        sqlite3_close(db);
        return false;
    }

    sqlite3_bind_text(updateStmt, 1, newPasswordUTF8.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(updateStmt, 2, userID);

    rc = sqlite3_step(updateStmt);
    bool success = (rc == SQLITE_DONE);

    sqlite3_finalize(updateStmt);
    sqlite3_close(db);

    return success;
}



bool GetUserTaskProgress(int userID, int taskID, int complexityID, bool& completed, int& score) {
    sqlite3* db;
    if (sqlite3_open("MainDataBase.db", &db) != SQLITE_OK) {
        return false;
    }

    std::string sql = "SELECT Completed, Score FROM UserProgress WHERE UserID = ? AND TaskID = ? AND ComplexityID = ?";
    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        sqlite3_close(db);
        return false;
    }

    sqlite3_bind_int(stmt, 1, userID);
    sqlite3_bind_int(stmt, 2, taskID);
    sqlite3_bind_int(stmt, 3, complexityID);

    bool found = false;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        completed = (sqlite3_column_int(stmt, 0) == 1);
        score = sqlite3_column_int(stmt, 1);
        found = true;
    }

    sqlite3_finalize(stmt);
    sqlite3_close(db);
    return found;
}

int GetUserTotalProgress(int userID) {
    sqlite3* db;
    if (sqlite3_open("MainDataBase.db", &db) != SQLITE_OK) {
        return 0;
    }

    // Получаем общее количество задач
    int totalTasks = 0;
    for (int comp = 1; comp <= 4; comp++) {
        totalTasks += GetMaxTaskID(comp);
    }

    if (totalTasks == 0) {
        sqlite3_close(db);
        return 0;
    }

    // Получаем количество выполненных задач пользователем
    std::string sql = "SELECT COUNT(*) FROM UserProgress WHERE UserID = ? AND Completed = 1";
    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        sqlite3_close(db);
        return 0;
    }

    sqlite3_bind_int(stmt, 1, userID);

    int completedTasks = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        completedTasks = sqlite3_column_int(stmt, 0);
    }

    sqlite3_finalize(stmt);
    sqlite3_close(db);

    return (completedTasks * 100) / totalTasks;
}

bool LoginUserByNickname(const std::wstring& nickname, const std::wstring& password, User& outUser) {
    sqlite3* db;
    if (sqlite3_open("MainDataBase.db", &db) != SQLITE_OK) {
        return false;
    }

    // 🔥 ДОБАВЛЯЕМ НОВЫЕ ПОЛЯ В SELECT
    std::string sql = "SELECT UserID, Nickname, Password, CompletedTasks, TotalScore, Expert, CompletedOne, CompletedTwo, CompletedThree, CompletedFour FROM Users WHERE Nickname = ?";
    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        sqlite3_close(db);
        return false;
    }

    std::string nicknameUTF8 = WstringToUtf8(nickname);
    sqlite3_bind_text(stmt, 1, nicknameUTF8.c_str(), -1, SQLITE_TRANSIENT);

    bool success = false;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        std::string storedPassword = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
        std::string inputPassword = WstringToUtf8(password);

        if (storedPassword == inputPassword) {
            outUser.userID = sqlite3_column_int(stmt, 0);

            const char* nicknamePtr = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
            if (nicknamePtr) outUser.nickname = Utf8ToWstring(nicknamePtr);

            outUser.completedTasks = sqlite3_column_int(stmt, 3);
            outUser.totalScore = sqlite3_column_int(stmt, 4);

            outUser.isExpert = (sqlite3_column_int(stmt, 5) == 1);

            outUser.password = password;


            // 🔥 ЗАГРУЖАЕМ НОВЫЕ ПОЛЯ
            const char* completedOne = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 6));
            const char* completedTwo = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 7));
            const char* completedThree = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 8));
            const char* completedFour = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 9));

            if (completedOne) outUser.completedTasksOne = Utf8ToWstring(completedOne);
            if (completedTwo) outUser.completedTasksTwo = Utf8ToWstring(completedTwo);
            if (completedThree) outUser.completedTasksThree = Utf8ToWstring(completedThree);
            if (completedFour) outUser.completedTasksFour = Utf8ToWstring(completedFour);






            // Обновляем время последнего входа
            std::string updateSQL = "UPDATE Users SET LastLogin = CURRENT_TIMESTAMP WHERE UserID = ?";
            sqlite3_stmt* updateStmt = nullptr;
            if (sqlite3_prepare_v2(db, updateSQL.c_str(), -1, &updateStmt, nullptr) == SQLITE_OK) {
                sqlite3_bind_int(updateStmt, 1, outUser.userID);
                sqlite3_step(updateStmt);
                sqlite3_finalize(updateStmt);
            }

            success = true;
        }
    }

    sqlite3_finalize(stmt);
    sqlite3_close(db);
    return success;
}
bool ChangePassword(int userID, const std::wstring& oldPassword, const std::wstring& newPassword) {
    // Проверяем новый пароль
    if (newPassword.length() < 4) {
        MessageBoxW(nullptr, L"Пароль должен быть не менее 4 символов!", L"Ошибка", MB_ICONERROR);
        return false;
    }

    sqlite3* db;
    if (sqlite3_open("MainDataBase.db", &db) != SQLITE_OK) {
        return false;
    }

    // Проверяем старый пароль
    std::string checkSQL = "SELECT Password FROM Users WHERE UserID = ?";
    sqlite3_stmt* checkStmt = nullptr;

    if (sqlite3_prepare_v2(db, checkSQL.c_str(), -1, &checkStmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_int(checkStmt, 1, userID);

        if (sqlite3_step(checkStmt) == SQLITE_ROW) {
            std::string storedPassword = reinterpret_cast<const char*>(sqlite3_column_text(checkStmt, 0));
            std::string oldPasswordUTF8 = WstringToUtf8(oldPassword);

            if (storedPassword != oldPasswordUTF8) {
                MessageBoxW(nullptr, L"Неверный старый пароль!", L"Ошибка", MB_ICONERROR);
                sqlite3_finalize(checkStmt);
                sqlite3_close(db);
                return false;
            }
        }
        sqlite3_finalize(checkStmt);
    }
    
    // Меняем пароль
    std::string sql = "UPDATE Users SET Password = ? WHERE UserID = ?";
    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        sqlite3_close(db);
        return false;
    }

    std::string newPasswordUTF8 = WstringToUtf8(newPassword);
    sqlite3_bind_text(stmt, 1, newPasswordUTF8.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 2, userID);

    bool success = (sqlite3_step(stmt) == SQLITE_DONE);

    sqlite3_finalize(stmt);
    sqlite3_close(db);

    return success;
}
// Добавьте эту функцию в Database.cpp и вызовите её один раз
void GrantExpertToAdmin() {
    sqlite3* db;
    if (sqlite3_open("MainDataBase.db", &db) != SQLITE_OK) {
        std::cout << "❌ Не удалось открыть базу данных\n";
        return;
    }

    // Сначала проверяем, существует ли пользователь admin
    const char* checkSQL = "SELECT COUNT(*) FROM Users WHERE Nickname = 'admin';";
    sqlite3_stmt* stmt = nullptr;
    int adminExists = 0;

    if (sqlite3_prepare_v2(db, checkSQL, -1, &stmt, nullptr) == SQLITE_OK) {
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            adminExists = sqlite3_column_int(stmt, 0);
        }
        sqlite3_finalize(stmt);
    }

    if (adminExists == 0) {
        // Если админа нет, создаем его
        const char* insertSQL = "INSERT INTO Users (UserID, Nickname, Password, CompletedTasks, TotalScore, Expert) VALUES (100000, 'admin', '54321', 0, 0, 1);";
        char* errMsg = nullptr;
        if (sqlite3_exec(db, insertSQL, nullptr, nullptr, &errMsg) != SQLITE_OK) {
            std::cout << "❌ Ошибка создания администратора: " << errMsg << "\n";
            sqlite3_free(errMsg);
        }
        else {
            std::cout << "✅ Администратор создан: admin / 54321 (Эксперт)\n";
        }
    }
    else {
        // Если админ есть, обновляем ему права эксперта
        const char* updateSQL = "UPDATE Users SET Expert = 1 WHERE Nickname = 'admin';";
        char* errMsg = nullptr;

        if (sqlite3_exec(db, updateSQL, nullptr, nullptr, &errMsg) != SQLITE_OK) {
            std::cout << "❌ Ошибка обновления прав admin: " << errMsg << "\n";
            sqlite3_free(errMsg);
        }
        else {
            std::cout << "✅ Права эксперта выданы пользователю admin\n";
        }
    }

    sqlite3_close(db);
}
// Проверка, выполнена ли задача пользователем
bool IsTaskCompletedByUser(int userID, int taskID, int complexityID) {
    User user = GetUserByID(userID);
    if (user.userID == -1) return false;

    std::wstring tasksList;
    switch (complexityID) {
    case 1: tasksList = user.completedTasksOne; break;
    case 2: tasksList = user.completedTasksTwo; break;
    case 3: tasksList = user.completedTasksThree; break;
    case 4: tasksList = user.completedTasksFour; break;
    default: return false;
    }

    // Парсим строку "1,3,5,7" в вектор
    std::vector<int> completedTasks;
    size_t pos = 0;
    std::wstring token;
    std::wstring str = tasksList;

    while ((pos = str.find(L',')) != std::wstring::npos) {
        token = str.substr(0, pos);
        if (!token.empty()) {
            completedTasks.push_back(_wtoi(token.c_str()));
        }
        str.erase(0, pos + 1);
    }
    if (!str.empty()) {
        completedTasks.push_back(_wtoi(str.c_str()));
    }

    // Проверяем, есть ли taskID в списке
    for (int id : completedTasks) {
        if (id == taskID) return true;
    }
    return false;
}

// Получить список выполненных задач пользователя для раздела
std::vector<int> GetUserCompletedTasks(int userID, int complexityID) {
    User user = GetUserByID(userID);
    std::vector<int> result;
    if (user.userID == -1) return result;

    std::wstring tasksList;
    switch (complexityID) {
    case 1: tasksList = user.completedTasksOne; break;
    case 2: tasksList = user.completedTasksTwo; break;
    case 3: tasksList = user.completedTasksThree; break;
    case 4: tasksList = user.completedTasksFour; break;
    default: return result;
    }

    // ОТЛАДКА
    wchar_t dbg[256];
    wsprintf(dbg, L"GetUserCompletedTasks: userID=%d, complexity=%d, tasksList=%s\n",
        userID, complexityID, tasksList.c_str());
    OutputDebugString(dbg);

    if (tasksList.empty()) return result;

    size_t pos = 0;
    std::wstring token;
    std::wstring str = tasksList;

    while ((pos = str.find(L',')) != std::wstring::npos) {
        token = str.substr(0, pos);
        if (!token.empty()) {
            int taskID = _wtoi(token.c_str());
            result.push_back(taskID);
            wsprintf(dbg, L"  found task: %d\n", taskID);
            OutputDebugString(dbg);
        }
        str.erase(0, pos + 1);
    }
    if (!str.empty()) {
        int taskID = _wtoi(str.c_str());
        result.push_back(taskID);
        wsprintf(dbg, L"  found task: %d\n", taskID);
        OutputDebugString(dbg);
    }

    return result;
}
// Получить прогресс пользователя в разделе (в процентах)
int GetUserProgressInComplexity(int userID, int complexityID) {
    int totalTasks = GetMaxTaskID(complexityID);
    if (totalTasks <= 0) return 0;

    std::vector<int> completed = GetUserCompletedTasks(userID, complexityID);
    return (completed.size() * 100) / totalTasks;
}

// Отметить задачу как выполненную
bool MarkTaskCompleted(int userID, int taskID, int complexityID, int score) {
    // Сначала проверяем, не выполнена ли уже задача
    if (IsTaskCompletedByUser(userID, taskID, complexityID)) {
        return true;
    }

    sqlite3* db;
    if (sqlite3_open("MainDataBase.db", &db) != SQLITE_OK) {
        return false;
    }

    // Получаем текущий список выполненных задач пользователя
    User user;
    if (!GetUserByID(userID, user)) {
        sqlite3_close(db);
        return false;
    }
    
    std::wstring currentList;
    std::string columnName;

    switch (complexityID) {
    case 1:
        currentList = user.completedTasksOne;
        columnName = "CompletedOne";
        break;
    case 2:
        currentList = user.completedTasksTwo;
        columnName = "CompletedTwo";
        break;
    case 3:
        currentList = user.completedTasksThree;
        columnName = "CompletedThree";
        break;
    case 4:
        currentList = user.completedTasksFour;
        columnName = "CompletedFour";
        break;
    default:
        sqlite3_close(db);
        return false;
    }

    // Добавляем новый ID задачи в список
    std::wstring newList;
    if (currentList.empty()) {
        newList = std::to_wstring(taskID);
    }
    else {
        newList = currentList + L"," + std::to_wstring(taskID);
    }

    std::string newListUTF8 = WstringToUtf8(newList);

    // Обновляем поле в таблице Users
    std::string sql = "UPDATE Users SET " + columnName + " = ? WHERE UserID = ?";
    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        sqlite3_close(db);
        return false;
    }

    sqlite3_bind_text(stmt, 1, newListUTF8.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 2, userID);

    bool success = (sqlite3_step(stmt) == SQLITE_DONE);

    sqlite3_finalize(stmt);
    sqlite3_close(db);

    // 🔥 АВТОМАТИЧЕСКИ ПЕРЕСЧИТЫВАЕМ СТАТИСТИКУ
    if (success) {
        RecalculateUserStats(userID);
    }

    return success;
}
// Получить количество баллов за задачу
int GetTaskScore(int taskID, int complexityID) {
    sqlite3* db;
    if (sqlite3_open("MainDataBase.db", &db) != SQLITE_OK) {
        return 0;
    }

    const char* table = nullptr;
    switch (complexityID) {
    case 1: table = "TasksOne"; break;
    case 2: table = "TasksTwo"; break;
    case 3: table = "TasksThree"; break;
    case 4: table = "TasksFour"; break;
    default: sqlite3_close(db); return 0;
    }

    std::string sql = "SELECT Score FROM " + std::string(table) + " WHERE ID = ?";
    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        sqlite3_close(db);
        return 0;
    }

    sqlite3_bind_int(stmt, 1, taskID);

    int score = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        score = sqlite3_column_int(stmt, 0);
    }

    sqlite3_finalize(stmt);
    sqlite3_close(db);
    return score;
}
void RecalculateAllUsersStats() {
    std::vector<User> users = GetAllUsers();
    for (const auto& user : users) {
        if (RecalculateUserStats(user.userID)) {
            std::cout << "✅ Статистика обновлена для пользователя "
                << WstringToUtf8(user.nickname) << "\n";
        }
    }
}

void CreateAchievementsTable() {
    sqlite3* db;
    if (sqlite3_open("MainDataBase.db", &db) != SQLITE_OK) return;

    const char* sql = R"(
        CREATE TABLE IF NOT EXISTS Achievements (
            UserID INTEGER,
            AchievementID INTEGER,
            UnlockedDate DATETIME DEFAULT CURRENT_TIMESTAMP,
            PRIMARY KEY (UserID, AchievementID)
        );
    )";

    char* errMsg = nullptr;
    sqlite3_exec(db, sql, nullptr, nullptr, &errMsg);
    if (errMsg) {
        std::cout << "❌ Ошибка создания таблицы Achievements: " << errMsg << "\n";
        sqlite3_free(errMsg);
    }
    sqlite3_close(db);
}

ReferenceQuery GetReferenceQuery(int taskID, int complexityID) {
    ReferenceQuery ref;

    TaskData task = GetTaskByIDAndComplexity(taskID, complexityID);

    if (task.querySQL.empty()) {
        return ref;
    }

    // Парсим SQL запрос эталона
    // Простой парсинг: ищем SELECT ... FROM ALTER 
    std::wstring sql = task.querySQL;

    // Ищем часть между SELECT и FROM
    size_t selectPos = sql.find(L"SELECT");
    size_t fromPos = sql.find(L"FROM");

    if (selectPos != std::wstring::npos && fromPos != std::wstring::npos) {
        std::wstring fieldsPart = sql.substr(selectPos + 6, fromPos - selectPos - 6);

        // Разбираем поля (разделитель запятая)
        size_t start = 0;
        size_t commaPos;
        while ((commaPos = fieldsPart.find(L',', start)) != std::wstring::npos) {
            std::wstring field = fieldsPart.substr(start, commaPos - start);
            // Очищаем от пробелов и переносов
            field.erase(0, field.find_first_not_of(L" \t\r\n"));
            field.erase(field.find_last_not_of(L" \t\r\n") + 1);
            if (!field.empty()) {
                ref.selectFields.push_back(field);
            }
            start = commaPos + 1;
        }
        // Последнее поле
        std::wstring lastField = fieldsPart.substr(start);
        lastField.erase(0, lastField.find_first_not_of(L" \t\r\n"));
        lastField.erase(lastField.find_last_not_of(L" \t\r\n") + 1);
        if (!lastField.empty()) {
            ref.selectFields.push_back(lastField);
        }
    }

    // Определяем таблицу
    if (fromPos != std::wstring::npos) {
        size_t tableStart = fromPos + 4;
        size_t tableEnd = sql.find_first_of(L" \t\r\n", tableStart);
        if (tableEnd != std::wstring::npos) {
            ref.fromTable = sql.substr(tableStart, tableEnd - tableStart);
        }
    }

    return ref;
}

// Добавьте эту функцию после других функций
bool IsComplexity2Available(int userID) {
    // Проверяем, является ли пользователь экспертом
    User user = GetUserByID(userID);
    if (user.userID == -1) return false;

    // Эксперт имеет доступ ко всем разделам
    if (user.isExpert) return true;

    // Проверяем прогресс в разделе 1 (нужно 60%)
    int progress1 = GetUserProgressInComplexity(userID, 1);
    if (progress1 >= 60) return true;

    return false;
}


// Найти ID задачи по HashKey
int GetTaskIDByHashKey(const std::wstring& hashKey) {
    sqlite3* db;
    if (sqlite3_open("MainDataBase.db", &db) != SQLITE_OK) {
        return -1;
    }

    std::string hashKeyUTF8 = WstringToUtf8(hashKey);
    std::string sql = "SELECT ID FROM TasksOne WHERE HashKey = ?";
    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        sqlite3_close(db);
        return -1;
    }

    sqlite3_bind_text(stmt, 1, hashKeyUTF8.c_str(), -1, SQLITE_TRANSIENT);

    int taskID = -1;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        taskID = sqlite3_column_int(stmt, 0);
    }

    sqlite3_finalize(stmt);
    sqlite3_close(db);
    return taskID;
}

// Добавить задачу в список выполненных пользователя с сортировкой
// Функция больше не используется для проверки ключа, оставлена для совместимости
bool CompleteTaskByHashKey(int userID, const std::wstring& hashKey) {
    // Эта функция больше не используется напрямую из кнопки "Пройти"
    // Вся логика перенесена в обработчик кнопки
    return false;
}


// Добавьте в Database.cpp после других функций
void PrintAllUsers() {
    sqlite3* db;
    if (sqlite3_open("MainDataBase.db", &db) != SQLITE_OK) {
        std::cout << "❌ Не удалось открыть базу данных\n";
        return;
    }

    const char* sql = "SELECT UserID, Nickname FROM Users ORDER BY UserID";
    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        std::cout << "❌ Ошибка подготовки запроса: " << sqlite3_errmsg(db) << "\n";
        sqlite3_close(db);
        return;
    }

    std::cout << "\n========================================\n";
    std::cout << "СПИСОК ПОЛЬЗОВАТЕЛЕЙ:\n";
    std::cout << "========================================\n";
    std::cout << "ID\t\tНикнейм\n";
    std::cout << "----------------------------------------\n";
    
    int count = 0;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        int userID = sqlite3_column_int(stmt, 0);
        const char* nickname = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));

        std::wstring wNickname = Utf8ToWstring(nickname ? nickname : "");
        std::string utf8Nickname = WstringToUtf8(wNickname);

        std::cout << userID << "\t\t" << utf8Nickname << "\n";
        count++;
    }

    std::cout << "----------------------------------------\n";
    std::cout << "Всего пользователей: " << count << "\n";
    std::cout << "========================================\n\n";

    sqlite3_finalize(stmt);
    sqlite3_close(db);
}
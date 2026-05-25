#pragma once
#include <string>
#include <vector>

extern "C" {
#include "../../../Desktop/tuy/sqlite3.h"
#include "StartWndProc.h"
}

// ========== СТРУКТУРЫ (ДОЛЖНЫ БЫТЬ ПЕРЕД ИХ ИСПОЛЬЗОВАНИЕМ) ==========

struct User {
    int userID;
    std::wstring nickname;
    std::wstring password;
    int completedTasks = 0;
    int totalScore = 0;
    bool isExpert = false;
    std::wstring completedTasksOne;
    std::wstring completedTasksTwo;
    std::wstring completedTasksThree;
    std::wstring completedTasksFour;
    int access45;
};

struct TaskData {
    int id = 0;
    std::wstring taskText = L"";
    std::wstring query1C = L"";
    std::wstring querySQL = L"";
    int completed = 0;
    std::wstring HelpText = L"";
    int Help = 0;
    std::wstring nameTable;
    std::wstring hashKey;  // НОВОЕ ПОЛЕ
};

// ? ПЕРЕМЕЩАЕМ СТРУКТУРУ СЮДА (ПЕРЕД ФУНКЦИЯМИ)
struct ReferenceQuery {
    std::vector<std::wstring> selectFields;  // поля из SELECT
    std::vector<std::wstring> whereFields;   // поля из WHERE (для проверки)
    std::wstring fromTable;
};

// ========== ОБЪЯВЛЕНИЯ ФУНКЦИЙ (ТЕПЕРЬ ReferenceQuery ИЗВЕСТЕН) ==========

// Получить эталонные поля для задачи
ReferenceQuery GetReferenceQuery(int taskID, int complexityID);

extern int g_currentTaskID;
extern int g_currentComplexityID;

// Существующие функции
void CreateDatabase();
TaskData GetTaskByID(int taskID);
TaskData GetTaskByIDAndComplexity(int taskID, int complexityID);
int GetMaxTaskID(int complexityID);
void CreateCommandInfoTable();
int GetTaskIDByHashKey(const std::wstring& hashKey);
bool CompleteTaskByHashKey(int userID, const std::wstring& hashKey);
// Вспомогательные функции для конвертации
std::wstring Utf8ToWstring(const std::string& str);
std::string WstringToUtf8(const std::wstring& wstr);

void PrintAllUsers();

bool IsComplexity2Available(int userID);
int GetTaskScore(int taskID, int complexityID);
// Функции для работы с пользователями
void CreateAchievementsTable();
bool CreateUsersTable();
bool UpdateUserAccess45(int userID, int access45);
bool RegisterUser(int userID, const std::wstring& nickname, const std::wstring& password);
void AddDefaultAdmin(sqlite3* db);
bool LoginUser(int userID, const std::wstring& password, User& outUser);
bool LoginUserByNickname(const std::wstring& nickname, const std::wstring& password, User& outUser);
bool UserExists(int userID);
bool UserExistsByNickname(const std::wstring& nickname);
bool GetUserByID(int userID, User& user);
User GetUserByNickname(const std::wstring& nickname);
bool UpdateUserStats(int userID, int completedTasks, int totalScore);
bool AddUserScore(int userID, int scoreToAdd);
bool IncrementCompletedTasks(int userID);
std::vector<User> GetAllUsers();
bool DeleteUser(int userID);
void GrantExpertToAdmin();
bool ResetPassword(int userID, const std::wstring& newPassword);
bool ChangePassword(int userID, const std::wstring& oldPassword, const std::wstring& newPassword);

// Функции для связи задач с пользователями
bool SaveUserTaskProgress(int userID, int taskID, int complexityID, bool completed, int score);
bool GetUserTaskProgress(int userID, int taskID, int complexityID, bool& completed, int& score);
int GetUserTotalProgress(int userID);
bool IsTaskCompletedByUser(int userID, int taskID, int complexityID);
bool MarkTaskCompleted(int userID, int taskID, int complexityID, int score);
std::vector<int> GetUserCompletedTasks(int userID, int complexityID);
int GetUserProgressInComplexity(int userID, int complexityID);
void InitializeTaskScores();
void RecalculateAllUsersStats();
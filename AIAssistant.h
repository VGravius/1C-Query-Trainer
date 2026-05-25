#pragma once

#include <string>
#include <vector>
#include <functional>
#include <windows.h>

// ========== СТРУКТУРЫ ДЛЯ ОБМЕНА С ИИ ==========

struct AIAnalysisResult {
    bool aiProcessed = false;      // инициализируем
    bool isSyntaxValid = false;     // инициализируем
    int similarityPercent = 0;      // инициализируем
    std::wstring syntaxErrors;
    std::wstring sqlTranslation;
    std::wstring explanation;
    std::wstring recommendation;
    std::wstring rawAIResponse;
};

// ========== КЛАСС ПОМОЩНИКА ИИ ==========

class AIAssistant {
private:
    bool m_initialized;
    std::wstring m_modelName;
    HWND m_parentWindow;

    // Функция для отправки запроса к Ollama
    std::wstring SendToOllama(const std::wstring& prompt);

    // Формирование промпта для ИИ
    std::wstring BuildPrompt(const std::wstring& query1C,
        const std::vector<std::wstring>& expectedFields = {});

    // Парсинг ответа от ИИ
    AIAnalysisResult ParseAIResponse(const std::wstring& response,
        const std::wstring& originalQuery);

public:
    AIAssistant();
    ~AIAssistant();

    // Инициализация (проверяет, запущен ли Ollama)
    bool Initialize(HWND parentWnd = nullptr);

    // Проверяет, доступен ли ИИ
    bool IsAvailable();

    // Основной метод: анализ запроса
    AIAnalysisResult AnalyzeQuery(const std::wstring& query1C,
        const std::vector<std::wstring>& expectedFields = {});

    // Быстрая проверка синтаксиса
    bool QuickValidate(const std::wstring& query1C, std::wstring& errorMsg);

    // Перевод в SQL
    std::wstring TranslateToSQL(const std::wstring& query1C);

    // Получить имя текущей модели
    std::wstring GetModelName() const { return m_modelName; }
};

// ========== ГЛОБАЛЬНЫЙ ЭКЗЕМПЛЯР ==========
extern AIAssistant g_AIAssistant;
// AIAssistant.cpp
#include "AIAssistant.h"
#include <winhttp.h>
#include <sstream>
#include <vector>
#include <set>
#include <functional>

#pragma comment(lib, "winhttp.lib")

static std::string WstringToUtf8(const std::wstring& wstr) {
    if (wstr.empty()) return std::string();
    int size_needed = WideCharToMultiByte(CP_UTF8, 0, &wstr[0], (int)wstr.size(), NULL, 0, NULL, NULL);
    std::string strTo(size_needed, 0);
    WideCharToMultiByte(CP_UTF8, 0, &wstr[0], (int)wstr.size(), &strTo[0], size_needed, NULL, NULL);
    return strTo;
}

static std::wstring Utf8ToWstring(const std::string& str) {
    if (str.empty()) return std::wstring();
    int size_needed = MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), NULL, 0);
    std::wstring wstrTo(size_needed, 0);
    MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), &wstrTo[0], size_needed);
    return wstrTo;
}

// Глобальный экземпляр
AIAssistant g_AIAssistant;

// ========== КОНСТРУКТОР / ДЕСТРУКТОР ==========

AIAssistant::AIAssistant()
    : m_initialized(false)
    , m_modelName(L"qwen2.5-coder:1.5b")
    , m_parentWindow(nullptr)
{
}

AIAssistant::~AIAssistant() {
}

// ========== ИНИЦИАЛИЗАЦИЯ ==========

bool AIAssistant::Initialize(HWND parentWnd) {
    m_parentWindow = parentWnd;

    HINTERNET hSession = WinHttpOpen(L"AI Assistant/1.0",
        WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
        WINHTTP_NO_PROXY_NAME,
        WINHTTP_NO_PROXY_BYPASS, 0);

    if (!hSession) {
        OutputDebugString(L"❌ Не удалось создать WinHTTP сессию\n");
        return false;
    }

    HINTERNET hConnect = WinHttpConnect(hSession, L"localhost", 11434, 0);
    if (!hConnect) {
        OutputDebugString(L"❌ Ollama не запущен на localhost:11434\n");
        WinHttpCloseHandle(hSession);
        return false;
    }

    HINTERNET hRequest = WinHttpOpenRequest(hConnect, L"GET", L"/api/tags",
        NULL, NULL, NULL, 0);

    DWORD timeout = 30000;
    WinHttpSetOption(hRequest, WINHTTP_OPTION_RECEIVE_TIMEOUT, &timeout, sizeof(timeout));
    WinHttpSetOption(hRequest, WINHTTP_OPTION_SEND_TIMEOUT, &timeout, sizeof(timeout));

    if (!hRequest) {
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        return false;
    }

    WinHttpSendRequest(hRequest, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
        WINHTTP_NO_REQUEST_DATA, 0, 0, 0);
    WinHttpReceiveResponse(hRequest, NULL);

    m_initialized = true;
    OutputDebugString(L"✅ AI Assistant инициализирован\n");

    WinHttpCloseHandle(hRequest);
    WinHttpCloseHandle(hConnect);
    WinHttpCloseHandle(hSession);

    return true;
}

bool AIAssistant::IsAvailable() {
    return m_initialized;
}

// ========== ОТПРАВКА ЗАПРОСА К OLLAMA ==========

std::wstring AIAssistant::SendToOllama(const std::wstring& prompt) {
    OutputDebugString(L"=== SendToOllama START ===\n");

    if (prompt.empty()) {
        OutputDebugString(L"❌ Prompt is empty!\n");
        return L"";
    }

    if (!m_initialized) {
        OutputDebugString(L"SendToOllama: ИИ не инициализирован\n");
        return L"";
    }

    std::wstring result;

    HINTERNET hSession = WinHttpOpen(L"AI Assistant/1.0",
        WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
        WINHTTP_NO_PROXY_NAME,
        WINHTTP_NO_PROXY_BYPASS, 0);

    if (!hSession) {
        DWORD err = GetLastError();
        wchar_t errMsg[256];
        wsprintf(errMsg, L"SendToOllama: WinHttpOpen ошибка %d\n", err);
        OutputDebugString(errMsg);
        return L"";
    }

    HINTERNET hConnect = WinHttpConnect(hSession, L"localhost", 11434, 0);
    if (!hConnect) {
        DWORD err = GetLastError();
        wchar_t errMsg[256];
        wsprintf(errMsg, L"SendToOllama: WinHttpConnect ошибка %d\n", err);
        OutputDebugString(errMsg);
        WinHttpCloseHandle(hSession);
        return L"";
    }

    HINTERNET hRequest = WinHttpOpenRequest(hConnect, L"POST", L"/api/generate",
        NULL, NULL, NULL, 0);

    if (!hRequest) {
        DWORD err = GetLastError();
        wchar_t errMsg[256];
        wsprintf(errMsg, L"SendToOllama: WinHttpOpenRequest ошибка %d\n", err);
        OutputDebugString(errMsg);
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        return L"";
    }

    // Формируем JSON
    std::string promptUtf8 = WstringToUtf8(prompt);
    std::string modelUtf8 = WstringToUtf8(m_modelName);

    // Экранируем все специальные символы
    std::string escapedPrompt;
    for (char c : promptUtf8) {
        switch (c) {
        case '"': escapedPrompt += "\\\""; break;
        case '\\': escapedPrompt += "\\\\"; break;
        case '\n': escapedPrompt += "\\n"; break;
        case '\r': escapedPrompt += "\\r"; break;
        case '\t': escapedPrompt += "\\t"; break;
        default: escapedPrompt += c; break;
        }
    }

    std::string body = "{\"model\":\"" + modelUtf8 + "\",\"prompt\":\"" + escapedPrompt + "\",\"stream\":false}";

    // Отладочный вывод
    OutputDebugString(L"SendToOllama: тело запроса (первые 200 символов):\n");
    std::string bodyPreview = body.substr(0, min(200, body.size()));
    OutputDebugString(Utf8ToWstring(bodyPreview).c_str());
    OutputDebugString(L"\n");

    LPCWSTR headers = L"Content-Type: application/json\r\n";

    BOOL bResult = WinHttpSendRequest(hRequest, headers, wcslen(headers),
        (LPVOID)body.c_str(), (DWORD)body.size(), (DWORD)body.size(), 0);

    if (!bResult) {
        DWORD err = GetLastError();
        wchar_t errMsg[256];
        wsprintf(errMsg, L"SendToOllama: WinHttpSendRequest ошибка %d\n", err);
        OutputDebugString(errMsg);
        WinHttpCloseHandle(hRequest);
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        return L"";
    }

    bResult = WinHttpReceiveResponse(hRequest, NULL);
    if (!bResult) {
        DWORD err = GetLastError();
        wchar_t errMsg[256];
        wsprintf(errMsg, L"SendToOllama: WinHttpReceiveResponse ошибка %d\n", err);
        OutputDebugString(errMsg);
        WinHttpCloseHandle(hRequest);
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        return L"";
    }

    // Читаем ответ
    OutputDebugString(L"SendToOllama: чтение ответа...\n");
    DWORD dwSize = 0;
    DWORD dwDownloaded = 0;
    std::string response;

    do {
        dwSize = 0;
        if (!WinHttpQueryDataAvailable(hRequest, &dwSize)) {
            DWORD err = GetLastError();
            wchar_t errMsg[256];
            wsprintf(errMsg, L"SendToOllama: WinHttpQueryDataAvailable ошибка %d\n", err);
            OutputDebugString(errMsg);
            break;
        }
        if (dwSize == 0) break;

        std::vector<char> buffer(dwSize + 1);
        if (!WinHttpReadData(hRequest, buffer.data(), dwSize, &dwDownloaded)) {
            DWORD err = GetLastError();
            wchar_t errMsg[256];
            wsprintf(errMsg, L"SendToOllama: WinHttpReadData ошибка %d\n", err);
            OutputDebugString(errMsg);
            break;
        }
        response.append(buffer.data(), dwDownloaded);
    } while (dwSize > 0);

    OutputDebugString(L"SendToOllama: ответ получен, размер=");
    wchar_t buf[64];
    wsprintf(buf, L"%d\n", (int)response.size());
    OutputDebugString(buf);

    // ========== ОТЛАДКА: выводим полный ответ ==========
    OutputDebugString(L"Полный ответ от Ollama:\n");
    OutputDebugString(Utf8ToWstring(response).c_str());
    OutputDebugString(L"\n=== КОНЕЦ ОТВЕТА ===\n");

    // ========== ПРОСТОЙ ПАРСИНГ (более надёжный) ==========
    // Ищем "response":"
    const char* searchStr = "\"response\":\"";
    size_t responsePos = response.find(searchStr);

    if (responsePos != std::string::npos) {
        responsePos += strlen(searchStr);
        size_t endPos = response.find("\"", responsePos);

        if (endPos != std::string::npos) {
            std::string resp = response.substr(responsePos, endPos - responsePos);
            OutputDebugString(L"✅ Найдено поле response, длина=");
            wchar_t lenBuf[32];
            wsprintf(lenBuf, L"%d\n", (int)resp.length());
            OutputDebugString(lenBuf);

            // Раскодируем экранированные символы
            std::string unescaped;
            for (size_t i = 0; i < resp.length(); i++) {
                if (resp[i] == '\\' && i + 1 < resp.length()) {
                    switch (resp[i + 1]) {
                    case 'n': unescaped += '\n'; i++; break;
                    case 't': unescaped += '\t'; i++; break;
                    case 'r': unescaped += '\r'; i++; break;
                    case '"': unescaped += '"'; i++; break;
                    case '\\': unescaped += '\\'; i++; break;
                    default: unescaped += resp[i]; break;
                    }
                }
                else {
                    unescaped += resp[i];
                }
            }

            result = Utf8ToWstring(unescaped);
            OutputDebugString(L"✅ Извлечённый ответ ИИ:\n");
            OutputDebugString(result.c_str());
            OutputDebugString(L"\n");
        }
        else {
            OutputDebugString(L"❌ Не найдена закрывающая кавычка\n");
        }
    }
    else {
        OutputDebugString(L"❌ Не найдено \"response\":\" в ответе\n");
        // Пробуем альтернативный формат
        size_t altPos = response.find("\"response\" : \"");
        if (altPos != std::string::npos) {
            altPos += 13;
            size_t altEnd = response.find("\"", altPos);
            if (altEnd != std::string::npos) {
                std::string resp = response.substr(altPos, altEnd - altPos);
                result = Utf8ToWstring(resp);
                OutputDebugString(L"✅ Найдено через альтернативный формат\n");
            }
        }
    }

    OutputDebugString((L"📤 Возвращаем результат, длина: " + std::to_wstring(result.length()) + L"\n").c_str());

    WinHttpCloseHandle(hRequest);
    WinHttpCloseHandle(hConnect);
    WinHttpCloseHandle(hSession);

    return result;
}

// ========== ФОРМИРОВАНИЕ ПРОМПТА ==========

std::wstring AIAssistant::BuildPrompt(const std::wstring& query1C,
    const std::vector<std::wstring>& expectedFields) {

    // Убираем все переносы строк и спецсимволы
    std::wstring compactQuery = query1C;

    // Заменяем все проблемные символы
    for (size_t i = 0; i < compactQuery.size(); ++i) {
        wchar_t c = compactQuery[i];
        if (c == L'\n' || c == L'\r' || c == L'\t') {
            compactQuery[i] = L' ';
        }
    }

    // Убираем лишние пробелы
    std::wstring cleanedQuery;
    bool lastWasSpace = false;
    for (wchar_t c : compactQuery) {
        if (c == L' ') {
            if (!lastWasSpace) {
                cleanedQuery += c;
                lastWasSpace = true;
            }
        }
        else {
            cleanedQuery += c;
            lastWasSpace = false;
        }
    }

    // Формируем промпт БЕЗ квадратных скобок (они могут вызывать проблемы)
    std::wstring prompt =
        L"Ты эксперт по языку запросов 1С. Проанализируй следующий запрос на русском языке:\n\n" +
        query1C +
        L"\n\nТвоя задача:\n"
        L"1. Проверить синтаксис 1С запроса\n"
        L"2. Найти ошибки, если они есть\n"
        L"3. Перевести запрос в SQL (для SQLite)\n"
        L"4. Объяснить, что делает запрос\n\n"
        L"Пример правильного ответа:\n"
        L"СИНТАКСИС: ВЕРЕН\n"
        L"ОШИБКИ: нет\n"
        L"SQL: SELECT ID, Name FROM Employees\n"
        L"ОБЪЯСНЕНИЕ: Запрос выбирает коды и наименования сотрудников\n\n"
        L"Теперь проанализируй запрос выше. Ответь строго в указанном формате, без лишних слов.";

    return prompt;
}

// ========== ПАРСИНГ ОТВЕТА ==========

AIAnalysisResult AIAssistant::ParseAIResponse(const std::wstring& response,
    const std::wstring& originalQuery) {
    AIAnalysisResult result;
    result.aiProcessed = true;
    result.isSyntaxValid = false;
    result.similarityPercent = 0;
    result.rawAIResponse = response;

    std::wistringstream iss(response);
    std::wstring line;

    while (std::getline(iss, line)) {
        if (line.find(L"СИНТАКСИС:") != std::wstring::npos) {
            if (line.find(L"ВЕРЕН") != std::wstring::npos) {
                result.isSyntaxValid = true;
            }
        }
        else if (line.find(L"ОШИБКИ:") != std::wstring::npos) {
            result.syntaxErrors = line.substr(line.find(L":") + 1);
            size_t start = result.syntaxErrors.find_first_not_of(L" \t");
            if (start != std::wstring::npos) {
                result.syntaxErrors = result.syntaxErrors.substr(start);
            }
            if (result.syntaxErrors == L"нет" || result.syntaxErrors.empty()) {
                result.syntaxErrors = L"";
            }
        }
        else if (line.find(L"SQL:") != std::wstring::npos) {
            result.sqlTranslation = line.substr(line.find(L":") + 1);
            size_t start = result.sqlTranslation.find_first_not_of(L" \t");
            if (start != std::wstring::npos) {
                result.sqlTranslation = result.sqlTranslation.substr(start);
            }
        }
        else if (line.find(L"ОБЪЯСНЕНИЕ:") != std::wstring::npos) {
            result.explanation = line.substr(line.find(L":") + 1);
            size_t start = result.explanation.find_first_not_of(L" \t");
            if (start != std::wstring::npos) {
                result.explanation = result.explanation.substr(start);
            }
        }
        else if (line.find(L"РЕКОМЕНДАЦИИ:") != std::wstring::npos) {
            result.recommendation = line.substr(line.find(L":") + 1);
            size_t start = result.recommendation.find_first_not_of(L" \t");
            if (start != std::wstring::npos) {
                result.recommendation = result.recommendation.substr(start);
            }
        }
    }

    if (result.sqlTranslation.empty()) {
        result.sqlTranslation = originalQuery;
    }

    return result;
}

// ========== ОСНОВНОЙ МЕТОД (ТОЛЬКО ОДНА РЕАЛИЗАЦИЯ!) ==========

// ========== ОСНОВНОЙ МЕТОД ==========

// ========== ОСНОВНОЙ МЕТОД ==========

AIAnalysisResult AIAssistant::AnalyzeQuery(const std::wstring& query1C,
    const std::vector<std::wstring>& expectedFields) {

    OutputDebugString(L"🔍 AnalyzeQuery: РЕАЛЬНЫЙ ВЫЗОВ\n");
    OutputDebugString((L"Запрос для ИИ: " + query1C + L"\n").c_str());

    AIAnalysisResult result;
    result.aiProcessed = true;

    // ========== ПРОВЕРКА НА ПУСТОЙ ЗАПРОС ==========
    if (query1C.empty() || query1C.find(L"НЕТ ВЫБРАННЫХ ПОЛЕЙ") != std::wstring::npos) {
        result.isSyntaxValid = false;
        result.syntaxErrors = L"Визуальный конструктор пуст или не содержит выбранных полей.\n"
            L"Добавьте блоки в конструктор, чтобы сформировать запрос.";
        result.recommendation = L"1. Добавьте блок ВЫБРАТЬ*\n"
            L"2. Добавьте блок ИЗ и подключите таблицу\n"
            L"3. Добавьте поля, которые хотите выбрать\n"
            L"4. Соедините все блоки в цепочку";
        result.explanation = L"Запрос не может быть выполнен, так как отсутствуют необходимые элементы.";
        result.aiProcessed = true;
        return result;
    }



    if (!m_initialized) {
        result.syntaxErrors = L"ИИ не инициализирован. Запустите Ollama.";
        OutputDebugString(L"❌ ИИ не инициализирован\n");
        return result;
    }

    if (query1C.empty()) {
        result.syntaxErrors = L"Запрос пуст";
        OutputDebugString(L"❌ Запрос пуст\n");
        return result;
    }

    if (query1C.length() > 10000) {
        result.syntaxErrors = L"Запрос слишком длинный (макс. 10000 символов)";
        OutputDebugString(L"❌ Запрос слишком длинный\n");
        return result;
    }

    std::wstring prompt = BuildPrompt(query1C, expectedFields);
    OutputDebugString(L"📤 Отправка запроса в Ollama...\n");

    std::wstring aiResponse = SendToOllama(prompt);

    OutputDebugString((L"📥 Получен ответ от Ollama, длина: " + std::to_wstring(aiResponse.size()) + L"\n").c_str());

    if (aiResponse.empty()) {
        result.syntaxErrors = L"Нет ответа от ИИ. Проверьте, запущен ли Ollama.";
        OutputDebugString(L"❌ Ответ пустой!\n");
        return result;
    }

    OutputDebugString(L"📝 Парсинг ответа ИИ...\n");
    result = ParseAIResponse(aiResponse, query1C);

    // ВАЖНО: принудительно устанавливаем aiProcessed = true, если получили ответ
    if (!aiResponse.empty()) {
        result.aiProcessed = true;
        OutputDebugString(L"✅ Принудительно установлен aiProcessed = true\n");
    }

    // Отладочный вывод результата
    OutputDebugString(L"=== РЕЗУЛЬТАТ АНАЛИЗА ИИ ===\n");
    OutputDebugString((L"aiProcessed: " + std::wstring(result.aiProcessed ? L"true" : L"false") + L"\n").c_str());
    OutputDebugString((L"isSyntaxValid: " + std::wstring(result.isSyntaxValid ? L"true" : L"false") + L"\n").c_str());
    OutputDebugString((L"syntaxErrors: " + result.syntaxErrors + L"\n").c_str());
    OutputDebugString((L"sqlTranslation: " + result.sqlTranslation + L"\n").c_str());
    OutputDebugString((L"explanation: " + result.explanation + L"\n").c_str());

    return result;
}





// ========== БЫСТРАЯ ПРОВЕРКА ==========

bool AIAssistant::QuickValidate(const std::wstring& query1C, std::wstring& errorMsg) {
    AIAnalysisResult result = AnalyzeQuery(query1C);

    if (!result.aiProcessed) {
        errorMsg = result.syntaxErrors;
        return false;
    }

    errorMsg = result.syntaxErrors;
    return result.isSyntaxValid;
}

// ========== ПЕРЕВОД В SQL ==========

std::wstring AIAssistant::TranslateToSQL(const std::wstring& query1C) {
    AIAnalysisResult result = AnalyzeQuery(query1C);

    if (result.aiProcessed && !result.sqlTranslation.empty()) {
        return result.sqlTranslation;
    }

    return query1C;
}

 
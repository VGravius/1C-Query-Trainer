#include "main_backend.h"
#include "global.h"

#include "Database.h"
#include "GameWindow.h"
#include "StartWndProc.h"
#include "StatisticsWndProc.h"

void InitApp()
{
    CreateDatabase();
}

void StartGame()
{
    if (!hStartWindow)
        hStartWindow = CreateStartWindow(nullptr);
}

void OpenLevels()
{
    if (!hGameWindow)
        hGameWindow = CreateGameWindow();
}

void OpenStatistics(HWND hWnd)
{
    if (!hStatisticWindow)
        hStatisticWindow = CreateStatisticWindow(hWnd);
}
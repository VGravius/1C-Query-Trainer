#include "main.h"
#include "main_frontend.h"
#include "main_backend.h"

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int nCmdShow)
{
    InitApp();                     // backend
    return RunApp(hInst, nCmdShow); // frontend
}
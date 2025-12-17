#pragma once
#include <windows.h>

class TwinxService {
public:
    static void WINAPI ServiceMain(DWORD argc, LPWSTR* argv);
    static void WINAPI ServiceCtrlHandler(DWORD ctrl);
    static void Run();

private:
    static SERVICE_STATUS status;
    static SERVICE_STATUS_HANDLE statusHandle;
};

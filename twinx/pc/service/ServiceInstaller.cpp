#include <windows.h>

void installService() {
    SC_HANDLE scm = OpenSCManager(nullptr, nullptr, SC_MANAGER_CREATE_SERVICE);
    CreateService(
        scm,
        L"TwinxService",
        L"Twinx Core Service",
        SERVICE_ALL_ACCESS,
        SERVICE_WIN32_OWN_PROCESS,
        SERVICE_AUTO_START,
        SERVICE_ERROR_NORMAL,
        L"C:\\Program Files\\Twinx\\TwinxService.exe",
        nullptr, nullptr, nullptr, nullptr, nullptr
    );
}

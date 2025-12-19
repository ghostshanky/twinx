#include "ServiceMain.h"
#include "../core/SessionManager.h"
#include "../core/network/TcpServer.h"
#include "../core/network/UdpDiscovery.h"
#include "../ipc/NamedPipeServer.h"
#include <thread>
#include <vector>
#include <mutex>

SERVICE_STATUS TwinxService::status{};
SERVICE_STATUS_HANDLE TwinxService::statusHandle = nullptr;

void WINAPI TwinxService::ServiceMain(DWORD, LPWSTR*) {
    statusHandle = RegisterServiceCtrlHandlerW(L"TwinxService", &TwinxService::ServiceCtrlHandler);

    status.dwServiceType = SERVICE_WIN32_OWN_PROCESS;
    status.dwCurrentState = SERVICE_RUNNING;
    status.dwControlsAccepted = SERVICE_ACCEPT_STOP;

    SetServiceStatus(statusHandle, &status);

    Run();
}

void WINAPI TwinxService::ServiceCtrlHandler(DWORD ctrl) {
    if (ctrl == SERVICE_CONTROL_STOP) {
        status.dwCurrentState = SERVICE_STOPPED;
        SetServiceStatus(statusHandle, &status);
    }
}

void TwinxService::Run() {
    // Start LAN discovery broadcaster on its own thread (managed)
    // Start LAN discovery broadcaster on its own thread (managed)
    startDiscovery();

    // start named pipe IPC for UI
    NamedPipeServer::instance().start();

    // Keep track of session threads here; TcpServer will spawn threads
    // which will run the per-client SessionManager loop. Provide an onClient
    // handler that runs the session in the thread created by TcpServer.
    startTcpServer([](int clientSock) {
        SessionManager session(clientSock, "default-password", "Twinx-PC");
        session.start();
        
        // Wait for session to end
        while (session.isActive()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
        }
    });

    // Run until service stopped
    while (status.dwCurrentState != SERVICE_STOPPED) {
        Sleep(1000);
    }

    // Stop server and discovery cleanly
    stopTcpServer();
    stopDiscovery();
    NamedPipeServer::instance().stop();
}


// Forward declaration of the installer function
void installService();

// Entry point
extern "C" int wmain(int argc, wchar_t* argv[]) {
    // If command-line "install" is passed, install the service
    if (argc > 1 && lstrcmpiW(argv[1], L"install") == 0) {
        installService();
        return 0;
    }

    // Otherwise, start the service dispatcher
    SERVICE_TABLE_ENTRYW ServiceTable[] = {
        { (LPWSTR)L"TwinxService", (LPSERVICE_MAIN_FUNCTIONW)TwinxService::ServiceMain },
        { NULL, NULL }
    };

    if (!StartServiceCtrlDispatcherW(ServiceTable)) {
        return GetLastError();
    }

    return 0;
}

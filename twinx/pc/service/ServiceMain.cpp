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
    statusHandle = RegisterServiceCtrlHandler(L"TwinxService", ServiceCtrlHandler);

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
    startDiscovery();

    // start named pipe IPC for UI
    startNamedPipeServer();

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
    stopNamedPipeServer();
}

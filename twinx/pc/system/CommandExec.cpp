#include "CommandExec.h"
#include <windows.h>
#include <string>
#include <vector>
#include <sstream>
#include "../core/util/Log.h"

void CommandExec::run(const std::string& cmd) {
    // Use runAndCapture but discard output
    try {
        runAndCapture(cmd);
    } catch (...) {
        LOG_WARN("CommandExec::run: exception executing command");
    }
}

std::string CommandExec::runAndCapture(const std::string& cmd) {
    SECURITY_ATTRIBUTES sa;
    sa.nLength = sizeof(SECURITY_ATTRIBUTES);
    sa.bInheritHandle = TRUE;
    sa.lpSecurityDescriptor = NULL;

    HANDLE hStdOutRead = NULL;
    HANDLE hStdOutWrite = NULL;
    if (!CreatePipe(&hStdOutRead, &hStdOutWrite, &sa, 0)) {
        return "";
    }
    // Ensure the read handle is not inherited
    SetHandleInformation(hStdOutRead, HANDLE_FLAG_INHERIT, 0);

    STARTUPINFOA si;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    si.dwFlags |= STARTF_USESTDHANDLES;
    si.hStdOutput = hStdOutWrite;
    si.hStdError = hStdOutWrite;

    PROCESS_INFORMATION pi;
    ZeroMemory(&pi, sizeof(pi));

    std::string command = cmd;
    BOOL ok = CreateProcessA(NULL, &command[0], NULL, NULL, TRUE,
        CREATE_NO_WINDOW, NULL, NULL, &si, &pi);

    // Close the write end in the parent so we can read EOF
    CloseHandle(hStdOutWrite);

    std::string output;
    if (!ok) {
        CloseHandle(hStdOutRead);
        return output;
    }

    // Read process output
    const DWORD bufSize = 4096;
    std::vector<char> buffer(bufSize);
    DWORD bytesRead = 0;
    for (;;) {
        BOOL r = ReadFile(hStdOutRead, buffer.data(), bufSize, &bytesRead, NULL);
        if (!r || bytesRead == 0) break;
        output.append(buffer.data(), buffer.data() + bytesRead);
    }

    // Wait for process to exit
    WaitForSingleObject(pi.hProcess, INFINITE);

    DWORD exitCode = 0;
    GetExitCodeProcess(pi.hProcess, &exitCode);

    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    CloseHandle(hStdOutRead);

    std::ostringstream oss;
    oss << "[exit=" << exitCode << "]\n" << output;
    return oss.str();
}

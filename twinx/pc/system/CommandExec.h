#pragma once
#include <string>

class CommandExec {
public:
    // Run a command and wait for it to finish. Use when output is not needed.
    static void run(const std::string& cmd);

    // Run a command and capture stdout+stderr. Returns the captured output.
    static std::string runAndCapture(const std::string& cmd);
};

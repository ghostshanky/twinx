#pragma once
#include <functional>

// Start a TCP server on the configured port and call `onClient(socket)` for each accepted connection.
// This returns immediately and runs the accept loop on a background thread.
void startTcpServer(std::function<void(int)> onClient);

// Request the server to stop. Safe to call multiple times.
void stopTcpServer();

#pragma once

// Start/stop the discovery broadcaster. startDiscovery() returns immediately
// and runs the broadcaster on a background thread. Call stopDiscovery() to
// stop it and join the thread.
void startDiscovery();
void stopDiscovery();

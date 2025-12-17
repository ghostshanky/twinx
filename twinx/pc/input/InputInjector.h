#pragma once
#include <windows.h>

class InputInjector {
public:
    static void mouseMove(int x, int y);
    static void mouseClick();
    static void keyPress(WORD key);
};

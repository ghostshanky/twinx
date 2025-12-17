#pragma once
#include <iostream>

#define LOG_INFO(x)  (std::cerr << "[INFO] " << x << std::endl)
#define LOG_WARN(x)  (std::cerr << "[WARN] " << x << std::endl)
#define LOG_ERROR(x) (std::cerr << "[ERROR] " << x << std::endl)

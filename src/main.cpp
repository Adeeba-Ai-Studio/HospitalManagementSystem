#include "HospitalApp.h"
#include <iostream>

/**
 * @file main.cpp
 * @brief Entry point for the Hospital Management System (C++17 + DSA + MySQL 8).
 */
int main() {
    try {
        HospitalApp app;
        return app.run();
    } catch (const std::exception& ex) {
        std::cerr << "\n[FATAL ERROR] " << ex.what() << std::endl;
        return 1;
    }
}

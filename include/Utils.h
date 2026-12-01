#ifndef UTILS_H
#define UTILS_H

#include <string>

/**
 * @file Utils.h
 * @brief String, date/time, validation, and console helper functions.
 */
namespace Utils {
    void initConsole();
    void clearScreen();
    void pauseScreen();

    std::string trim(const std::string& str);
    std::string toLower(const std::string& str);
    std::string toUpper(const std::string& str);
    bool containsIgnoreCase(const std::string& text, const std::string& pattern);
    std::string truncate(const std::string& text, size_t maxLen);

    std::string currentDate();       // YYYY-MM-DD
    std::string currentTimestamp();  // YYYY-MM-DD HH:MM:SS
    std::string fileTimestamp();     // YYYYMMDD_HHMMSS

    bool isValidDate(const std::string& dateStr);
    bool isValidTime(const std::string& timeStr);
    bool isValidPhone(const std::string& phone);
    bool isValidEmail(const std::string& email);
    bool isValidBloodGroup(const std::string& bg);
    bool isValidGender(const std::string& gender);

    std::string readLine(const std::string& prompt);
    std::string readNonEmptyLine(const std::string& prompt);
    int readInt(const std::string& prompt, int minVal, int maxVal);
    double readDouble(const std::string& prompt, double minVal, double maxVal);
    std::string readPassword(const std::string& prompt);
    bool confirmAction(const std::string& prompt);

    std::string escapeCsv(const std::string& value);
    std::string escapeSql(const std::string& value);
}

#endif // UTILS_H

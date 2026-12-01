#include "Utils.h"
#include <algorithm>
#include <cctype>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <conio.h>
#include <io.h>
#include <cstdio>
#endif

namespace Utils {

void initConsole() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE) {
        DWORD dwMode = 0;
        if (GetConsoleMode(hOut, &dwMode)) {
            dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
            SetConsoleMode(hOut, dwMode);
        }
    }
#endif
}

void clearScreen() {
#ifdef _WIN32
    std::system("cls");
#else
    std::system("clear");
#endif
}

void pauseScreen() {
    std::cout << "\nPress ENTER to continue...";
    std::string dummy;
    std::getline(std::cin, dummy);
}

std::string trim(const std::string& str) {
    size_t first = str.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    size_t last = str.find_last_not_of(" \t\r\n");
    return str.substr(first, last - first + 1);
}

std::string toLower(const std::string& str) {
    std::string res = str;
    std::transform(res.begin(), res.end(), res.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return res;
}

std::string toUpper(const std::string& str) {
    std::string res = str;
    std::transform(res.begin(), res.end(), res.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return res;
}

bool containsIgnoreCase(const std::string& text, const std::string& pattern) {
    return toLower(text).find(toLower(pattern)) != std::string::npos;
}

std::string truncate(const std::string& text, size_t maxLen) {
    if (text.length() <= maxLen) return text;
    if (maxLen <= 3) return text.substr(0, maxLen);
    return text.substr(0, maxLen - 3) + "...";
}

std::string currentDate() {
    std::time_t now = std::time(nullptr);
    std::tm tmNow{};
#ifdef _WIN32
    localtime_s(&tmNow, &now);
#else
    localtime_r(&now, &tmNow);
#endif
    char buf[16];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d", &tmNow);
    return std::string(buf);
}

std::string currentTimestamp() {
    std::time_t now = std::time(nullptr);
    std::tm tmNow{};
#ifdef _WIN32
    localtime_s(&tmNow, &now);
#else
    localtime_r(&now, &tmNow);
#endif
    char buf[32];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &tmNow);
    return std::string(buf);
}

std::string fileTimestamp() {
    std::time_t now = std::time(nullptr);
    std::tm tmNow{};
#ifdef _WIN32
    localtime_s(&tmNow, &now);
#else
    localtime_r(&now, &tmNow);
#endif
    char buf[32];
    std::strftime(buf, sizeof(buf), "%Y%m%d_%H%M%S", &tmNow);
    return std::string(buf);
}

bool isValidDate(const std::string& dateStr) {
    if (dateStr.size() != 10 || dateStr[4] != '-' || dateStr[7] != '-') return false;
    for (size_t i = 0; i < 10; ++i) {
        if (i == 4 || i == 7) continue;
        if (!std::isdigit(static_cast<unsigned char>(dateStr[i]))) return false;
    }
    int year = std::stoi(dateStr.substr(0, 4));
    int month = std::stoi(dateStr.substr(5, 2));
    int day = std::stoi(dateStr.substr(8, 2));
    if (year < 1900 || year > 2100 || month < 1 || month > 12 || day < 1) return false;
    int daysInMonth[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    bool leap = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
    if (leap) daysInMonth[1] = 29;
    return day <= daysInMonth[month - 1];
}

bool isValidTime(const std::string& timeStr) {
    // Accepts HH:MM or HH:MM:SS
    if (timeStr.size() != 5 && timeStr.size() != 8) return false;
    if (timeStr[2] != ':') return false;
    if (timeStr.size() == 8 && timeStr[5] != ':') return false;
    for (size_t i = 0; i < timeStr.size(); ++i) {
        if (i == 2 || i == 5) continue;
        if (!std::isdigit(static_cast<unsigned char>(timeStr[i]))) return false;
    }
    int hh = std::stoi(timeStr.substr(0, 2));
    int mm = std::stoi(timeStr.substr(3, 2));
    int ss = (timeStr.size() == 8) ? std::stoi(timeStr.substr(6, 2)) : 0;
    return hh >= 0 && hh <= 23 && mm >= 0 && mm <= 59 && ss >= 0 && ss <= 59;
}

bool isValidPhone(const std::string& phone) {
    if (phone.size() < 7 || phone.size() > 20) return false;
    int digits = 0;
    for (char c : phone) {
        if (std::isdigit(static_cast<unsigned char>(c))) {
            ++digits;
        } else if (c != '+' && c != '-' && c != ' ' && c != '(' && c != ')') {
            return false;
        }
    }
    return digits >= 7;
}

bool isValidEmail(const std::string& email) {
    if (email.empty()) return true; // Optional for patients
    size_t atPos = email.find('@');
    if (atPos == std::string::npos || atPos == 0) return false;
    size_t dotPos = email.find('.', atPos);
    return dotPos != std::string::npos && dotPos > atPos + 1 && dotPos + 1 < email.size();
}

bool isValidBloodGroup(const std::string& bg) {
    std::string u = toUpper(trim(bg));
    return u == "A+" || u == "A-" || u == "B+" || u == "B-" ||
           u == "AB+" || u == "AB-" || u == "O+" || u == "O-";
}

bool isValidGender(const std::string& gender) {
    std::string l = toLower(trim(gender));
    return l == "male" || l == "female" || l == "other";
}

std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    std::getline(std::cin, line);
    return trim(line);
}

std::string readNonEmptyLine(const std::string& prompt) {
    while (true) {
        std::string line = readLine(prompt);
        if (!line.empty()) return line;
        std::cout << "  [!] Input cannot be empty. Please try again.\n";
    }
}

int readInt(const std::string& prompt, int minVal, int maxVal) {
    while (true) {
        std::string line = readLine(prompt);
        try {
            size_t pos = 0;
            int val = std::stoi(line, &pos);
            if (pos != line.size()) throw std::invalid_argument("trailing chars");
            if (val < minVal || val > maxVal) {
                std::cout << "  [!] Please enter a number between " << minVal
                          << " and " << maxVal << ".\n";
                continue;
            }
            return val;
        } catch (...) {
            std::cout << "  [!] Invalid integer. Please try again.\n";
        }
    }
}

double readDouble(const std::string& prompt, double minVal, double maxVal) {
    while (true) {
        std::string line = readLine(prompt);
        try {
            size_t pos = 0;
            double val = std::stod(line, &pos);
            if (pos != line.size()) throw std::invalid_argument("trailing chars");
            if (val < minVal || val > maxVal) {
                std::cout << "  [!] Please enter a value between " << minVal
                          << " and " << maxVal << ".\n";
                continue;
            }
            return val;
        } catch (...) {
            std::cout << "  [!] Invalid decimal number. Please try again.\n";
        }
    }
}

std::string readPassword(const std::string& prompt) {
    std::cout << prompt;
#ifdef _WIN32
    if (!_isatty(_fileno(stdin))) {
        std::string pwd;
        std::getline(std::cin, pwd);
        std::cout << '\n';
        return trim(pwd);
    }
    std::string pwd;
    int ch;
    while ((ch = _getch()) != '\r' && ch != '\n') {
        if (ch == '\b' || ch == 127) {
            if (!pwd.empty()) {
                pwd.pop_back();
                std::cout << "\b \b";
            }
        } else if (ch == 0 || ch == 224) {
            _getch(); // consume extended key
        } else if (std::isprint(ch)) {
            pwd.push_back(static_cast<char>(ch));
            std::cout << '*';
        }
    }
    std::cout << '\n';
    return pwd;
#else
    std::string pwd;
    std::getline(std::cin, pwd);
    return trim(pwd);
#endif
}

bool confirmAction(const std::string& prompt) {
    while (true) {
        std::string ans = toLower(readLine(prompt + " (y/n): "));
        if (ans == "y" || ans == "yes") return true;
        if (ans == "n" || ans == "no") return false;
        std::cout << "  [!] Please type 'y' or 'n'.\n";
    }
}

std::string escapeCsv(const std::string& value) {
    std::string out = "\"";
    for (char c : value) {
        if (c == '"') out += "\"\"";
        else out += c;
    }
    out += "\"";
    return out;
}

std::string escapeSql(const std::string& value) {
    std::string out;
    out.reserve(value.size() + 8);
    for (char c : value) {
        if (c == '\'') out += "\\'";
        else if (c == '\\') out += "\\\\";
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else out += c;
    }
    return out;
}

} // namespace Utils

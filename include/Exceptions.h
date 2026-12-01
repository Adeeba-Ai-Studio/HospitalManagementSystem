#ifndef EXCEPTIONS_H
#define EXCEPTIONS_H

#include <stdexcept>
#include <string>

/**
 * @file Exceptions.h
 * @brief Custom C++ exception hierarchy for Hospital Management System.
 *
 * Demonstrates OOP inheritance from std::runtime_error so each module
 * can throw and catch domain-specific errors cleanly.
 */

class HospitalException : public std::runtime_error {
public:
    explicit HospitalException(const std::string& message)
        : std::runtime_error(message) {}
};

class DatabaseException : public HospitalException {
public:
    explicit DatabaseException(const std::string& message)
        : HospitalException("Database Error: " + message) {}
};

class ValidationException : public HospitalException {
public:
    explicit ValidationException(const std::string& message)
        : HospitalException("Validation Error: " + message) {}
};

class AuthenticationException : public HospitalException {
public:
    explicit AuthenticationException(const std::string& message)
        : HospitalException("Authentication Error: " + message) {}
};

class NotFoundException : public HospitalException {
public:
    explicit NotFoundException(const std::string& message)
        : HospitalException("Not Found: " + message) {}
};

#endif // EXCEPTIONS_H

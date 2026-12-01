#include "Person.h"
#include "Exceptions.h"
#include "Utils.h"

Person::Person() : id_(0) {}

Person::Person(int id, const std::string& fullName, const std::string& phone, const std::string& email)
    : id_(id) {
    setFullName(fullName);
    setPhone(phone);
    setEmail(email);
}

Person::~Person() = default;

int Person::getId() const { return id_; }
const std::string& Person::getFullName() const { return fullName_; }
const std::string& Person::getPhone() const { return phone_; }
const std::string& Person::getEmail() const { return email_; }

void Person::setId(int id) {
    if (id < 0) throw ValidationException("ID cannot be negative.");
    id_ = id;
}

void Person::setFullName(const std::string& fullName) {
    std::string trimmed = Utils::trim(fullName);
    if (trimmed.size() < 2) {
        throw ValidationException("Full name must be at least 2 characters.");
    }
    fullName_ = trimmed;
}

void Person::setPhone(const std::string& phone) {
    std::string trimmed = Utils::trim(phone);
    if (!Utils::isValidPhone(trimmed)) {
        throw ValidationException("Invalid phone number format: " + phone);
    }
    phone_ = trimmed;
}

void Person::setEmail(const std::string& email) {
    std::string trimmed = Utils::trim(email);
    if (!Utils::isValidEmail(trimmed)) {
        throw ValidationException("Invalid email address: " + email);
    }
    email_ = trimmed;
}

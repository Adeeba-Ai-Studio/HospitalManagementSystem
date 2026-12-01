#include "Patient.h"
#include "Exceptions.h"
#include "Utils.h"
#include <iostream>

Patient::Patient() : Person(), age_(0) {}

Patient::Patient(int id,
                 const std::string& patientCode,
                 const std::string& fullName,
                 int age,
                 const std::string& gender,
                 const std::string& bloodGroup,
                 const std::string& phone,
                 const std::string& email,
                 const std::string& address,
                 const std::string& emergencyContact,
                 const std::string& registrationDate)
    : Person(id, fullName, phone, email) {
    setPatientCode(patientCode);
    setAge(age);
    setGender(gender);
    setBloodGroup(bloodGroup);
    setAddress(address);
    setEmergencyContact(emergencyContact);
    setRegistrationDate(registrationDate);
}

Patient::~Patient() = default;

const std::string& Patient::getPatientCode() const { return patientCode_; }
int Patient::getAge() const { return age_; }
const std::string& Patient::getGender() const { return gender_; }
const std::string& Patient::getBloodGroup() const { return bloodGroup_; }
const std::string& Patient::getAddress() const { return address_; }
const std::string& Patient::getEmergencyContact() const { return emergencyContact_; }
const std::string& Patient::getRegistrationDate() const { return registrationDate_; }

void Patient::setPatientCode(const std::string& code) {
    patientCode_ = Utils::trim(code);
}

void Patient::setAge(int age) {
    if (age < 0 || age > 130) {
        throw ValidationException("Patient age must be between 0 and 130.");
    }
    age_ = age;
}

void Patient::setGender(const std::string& gender) {
    std::string g = Utils::toLower(Utils::trim(gender));
    if (g == "male") gender_ = "Male";
    else if (g == "female") gender_ = "Female";
    else if (g == "other") gender_ = "Other";
    else throw ValidationException("Gender must be Male, Female, or Other.");
}

void Patient::setBloodGroup(const std::string& bloodGroup) {
    std::string bg = Utils::toUpper(Utils::trim(bloodGroup));
    if (!Utils::isValidBloodGroup(bg)) {
        throw ValidationException("Invalid blood group (allowed: A+, A-, B+, B-, AB+, AB-, O+, O-).");
    }
    bloodGroup_ = bg;
}

void Patient::setAddress(const std::string& address) {
    std::string addr = Utils::trim(address);
    if (addr.empty()) throw ValidationException("Address cannot be empty.");
    address_ = addr;
}

void Patient::setEmergencyContact(const std::string& emergencyContact) {
    std::string ec = Utils::trim(emergencyContact);
    if (!Utils::isValidPhone(ec)) {
        throw ValidationException("Invalid emergency contact phone number.");
    }
    emergencyContact_ = ec;
}

void Patient::setRegistrationDate(const std::string& registrationDate) {
    std::string d = Utils::trim(registrationDate);
    if (!Utils::isValidDate(d)) {
        throw ValidationException("Registration date must be YYYY-MM-DD.");
    }
    registrationDate_ = d;
}

std::string Patient::getRoleType() const {
    return "Patient";
}

void Patient::displaySummary() const {
    std::cout << "  [" << patientCode_ << "] " << fullName_
              << " | Age: " << age_
              << " | Gender: " << gender_
              << " | Blood: " << bloodGroup_
              << " | Phone: " << phone_ << "\n";
}

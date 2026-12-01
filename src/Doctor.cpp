#include "Doctor.h"
#include "Exceptions.h"
#include "Utils.h"
#include <iomanip>
#include <iostream>

Doctor::Doctor() : Person(), departmentId_(0), consultationFee_(0.0), availabilityStatus_("AVAILABLE") {}

Doctor::Doctor(int id,
               const std::string& doctorCode,
               const std::string& fullName,
               const std::string& specialization,
               int departmentId,
               const std::string& departmentName,
               const std::string& phone,
               const std::string& email,
               double consultationFee,
               const std::string& availabilityStatus)
    : Person(id, fullName, phone, email), departmentName_(departmentName) {
    setDoctorCode(doctorCode);
    setSpecialization(specialization);
    setDepartmentId(departmentId);
    setConsultationFee(consultationFee);
    setAvailabilityStatus(availabilityStatus);
}

Doctor::~Doctor() = default;

const std::string& Doctor::getDoctorCode() const { return doctorCode_; }
const std::string& Doctor::getSpecialization() const { return specialization_; }
int Doctor::getDepartmentId() const { return departmentId_; }
const std::string& Doctor::getDepartmentName() const { return departmentName_; }
double Doctor::getConsultationFee() const { return consultationFee_; }
const std::string& Doctor::getAvailabilityStatus() const { return availabilityStatus_; }

void Doctor::setDoctorCode(const std::string& code) {
    doctorCode_ = Utils::trim(code);
}

void Doctor::setSpecialization(const std::string& spec) {
    std::string s = Utils::trim(spec);
    if (s.size() < 2) throw ValidationException("Specialization cannot be empty.");
    specialization_ = s;
}

void Doctor::setDepartmentId(int deptId) {
    if (deptId <= 0) throw ValidationException("Department ID must be positive.");
    departmentId_ = deptId;
}

void Doctor::setDepartmentName(const std::string& deptName) {
    departmentName_ = Utils::trim(deptName);
}

void Doctor::setConsultationFee(double fee) {
    if (fee < 0.0 || fee > 100000.0) {
        throw ValidationException("Consultation fee must be between 0 and 100000.");
    }
    consultationFee_ = fee;
}

void Doctor::setAvailabilityStatus(const std::string& status) {
    std::string u = Utils::toUpper(Utils::trim(status));
    if (u != "AVAILABLE" && u != "ON_LEAVE" && u != "BUSY") {
        throw ValidationException("Availability status must be AVAILABLE, ON_LEAVE, or BUSY.");
    }
    availabilityStatus_ = u;
}

std::string Doctor::getRoleType() const {
    return "Doctor";
}

void Doctor::displaySummary() const {
    std::cout << "  [" << doctorCode_ << "] " << fullName_
              << " | " << specialization_
              << " | Dept: " << departmentName_
              << " | Fee: $" << std::fixed << std::setprecision(2) << consultationFee_
              << " | Status: " << availabilityStatus_ << "\n";
}

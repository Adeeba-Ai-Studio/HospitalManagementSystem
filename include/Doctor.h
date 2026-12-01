#ifndef DOCTOR_H
#define DOCTOR_H

#include "Person.h"
#include <string>

/**
 * @file Doctor.h
 * @brief Doctor entity derived from Person.
 */
class Doctor : public Person {
private:
    std::string doctorCode_;
    std::string specialization_;
    int departmentId_;
    std::string departmentName_;
    double consultationFee_;
    std::string availabilityStatus_; // AVAILABLE, ON_LEAVE, BUSY

public:
    Doctor();
    Doctor(int id,
           const std::string& doctorCode,
           const std::string& fullName,
           const std::string& specialization,
           int departmentId,
           const std::string& departmentName,
           const std::string& phone,
           const std::string& email,
           double consultationFee,
           const std::string& availabilityStatus);
    ~Doctor() override;

    // Getters
    const std::string& getDoctorCode() const;
    const std::string& getSpecialization() const;
    int getDepartmentId() const;
    const std::string& getDepartmentName() const;
    double getConsultationFee() const;
    const std::string& getAvailabilityStatus() const;

    // Validated Setters
    void setDoctorCode(const std::string& code);
    void setSpecialization(const std::string& spec);
    void setDepartmentId(int deptId);
    void setDepartmentName(const std::string& deptName);
    void setConsultationFee(double fee);
    void setAvailabilityStatus(const std::string& status);

    std::string getRoleType() const override;
    void displaySummary() const override;
};

#endif // DOCTOR_H

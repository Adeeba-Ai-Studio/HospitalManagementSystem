#ifndef PATIENT_H
#define PATIENT_H

#include "Person.h"
#include <string>

/**
 * @file Patient.h
 * @brief Patient entity derived from Person.
 */
class Patient : public Person {
private:
    std::string patientCode_;
    int age_;
    std::string gender_;
    std::string bloodGroup_;
    std::string address_;
    std::string emergencyContact_;
    std::string registrationDate_;

public:
    Patient();
    Patient(int id,
            const std::string& patientCode,
            const std::string& fullName,
            int age,
            const std::string& gender,
            const std::string& bloodGroup,
            const std::string& phone,
            const std::string& email,
            const std::string& address,
            const std::string& emergencyContact,
            const std::string& registrationDate);
    ~Patient() override;

    // Getters
    const std::string& getPatientCode() const;
    int getAge() const;
    const std::string& getGender() const;
    const std::string& getBloodGroup() const;
    const std::string& getAddress() const;
    const std::string& getEmergencyContact() const;
    const std::string& getRegistrationDate() const;

    // Validated Setters
    void setPatientCode(const std::string& code);
    void setAge(int age);
    void setGender(const std::string& gender);
    void setBloodGroup(const std::string& bloodGroup);
    void setAddress(const std::string& address);
    void setEmergencyContact(const std::string& emergencyContact);
    void setRegistrationDate(const std::string& registrationDate);

    std::string getRoleType() const override;
    void displaySummary() const override;
};

#endif // PATIENT_H

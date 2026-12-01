#ifndef PERSON_H
#define PERSON_H

#include <string>

/**
 * @file Person.h
 * @brief Abstract Base Class representing a person in the hospital.
 *
 * Demonstrates OOP Encapsulation, Abstraction, Constructors, Virtual Destructor,
 * and Pure Virtual Methods overridden by Patient and Doctor.
 */
class Person {
protected:
    int id_;
    std::string fullName_;
    std::string phone_;
    std::string email_;

public:
    Person();
    Person(int id, const std::string& fullName, const std::string& phone, const std::string& email);
    virtual ~Person();

    // Getters
    int getId() const;
    const std::string& getFullName() const;
    const std::string& getPhone() const;
    const std::string& getEmail() const;

    // Validated Setters
    void setId(int id);
    void setFullName(const std::string& fullName);
    void setPhone(const std::string& phone);
    void setEmail(const std::string& email);

    // Pure virtual methods (Polymorphism)
    virtual std::string getRoleType() const = 0;
    virtual void displaySummary() const = 0;
};

#endif // PERSON_H

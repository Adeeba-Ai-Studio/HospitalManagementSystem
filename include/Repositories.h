#ifndef REPOSITORIES_H
#define REPOSITORIES_H

#include "DSA.h"
#include "DatabaseManager.h"
#include "Doctor.h"
#include "Models.h"
#include "Patient.h"
#include "PatientLinkedList.h"
#include <string>

/**
 * @file Repositories.h
 * @brief Data Access Object (Repository) classes using MySQL Prepared Statements.
 *
 * Every database read, insert, update, delete, and dashboard metric query
 * goes through prepared statements (MYSQL_STMT) in DatabaseManager.
 */

class UserRepository {
private:
    DatabaseManager* db_;
public:
    explicit UserRepository(DatabaseManager* db);
    bool authenticate(const std::string& username, const std::string& password, User& outUser);
    bool createUser(const std::string& username, const std::string& password,
                    const std::string& fullName, const std::string& role);
    DynamicArray<User> getAllUsers();
};

class DepartmentRepository {
private:
    DatabaseManager* db_;
public:
    explicit DepartmentRepository(DatabaseManager* db);
    DynamicArray<Department> getAll();
    bool findById(int departmentId, Department& outDept);
    int create(const Department& dept);
};

class PatientRepository {
private:
    DatabaseManager* db_;
public:
    explicit PatientRepository(DatabaseManager* db);
    void loadIntoLinkedList(PatientLinkedList& list);
    DynamicArray<Patient> getAll();
    bool findById(int patientId, Patient& outPatient);
    DynamicArray<Patient> search(const std::string& keyword);
    int create(Patient& patient);
    bool update(const Patient& patient);
    bool remove(int patientId);
    std::string generateNextCode();
};

class DoctorRepository {
private:
    DatabaseManager* db_;
public:
    explicit DoctorRepository(DatabaseManager* db);
    DynamicArray<Doctor> getAll();
    bool findById(int doctorId, Doctor& outDoctor);
    DynamicArray<Doctor> search(const std::string& keyword);
    int create(Doctor& doctor);
    bool update(const Doctor& doctor);
    bool remove(int doctorId);
    std::string generateNextCode();
};

class AppointmentRepository {
private:
    DatabaseManager* db_;
public:
    explicit AppointmentRepository(DatabaseManager* db);
    DynamicArray<Appointment> getAll();
    DynamicArray<Appointment> getWaitingList();
    bool findById(int appointmentId, Appointment& outAppt);
    int create(Appointment& appt);
    bool updateDetails(const Appointment& appt);
    bool updateStatus(int appointmentId, const std::string& status, int queuePosition = 0);
    bool cancel(int appointmentId);
    std::string generateNextCode();
    int getNextQueuePosition();
};

class MedicalRecordRepository {
private:
    DatabaseManager* db_;
public:
    explicit MedicalRecordRepository(DatabaseManager* db);
    DynamicArray<MedicalRecord> getAll();
    DynamicArray<MedicalRecord> getByPatientId(int patientId);
    bool findById(int recordId, MedicalRecord& outRecord);
    int create(MedicalRecord& record);
    bool update(const MedicalRecord& record);
    bool remove(int recordId);
};

class ReportRepository {
private:
    DatabaseManager* db_;
public:
    explicit ReportRepository(DatabaseManager* db);
    DashboardStats getDashboardStats();
    DynamicArray<DepartmentReportRow> getDepartmentReport();
    DynamicArray<BloodGroupReportRow> getBloodGroupReport();
};

#endif // REPOSITORIES_H

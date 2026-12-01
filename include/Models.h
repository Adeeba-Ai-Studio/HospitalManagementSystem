#ifndef MODELS_H
#define MODELS_H

#include <string>

/**
 * @file Models.h
 * @brief Supporting domain models: User, Department, Appointment, MedicalRecord, DashboardStats.
 */

struct User {
    int userId = 0;
    std::string username;
    std::string passwordHash;
    std::string fullName;
    std::string role; // ADMIN, DOCTOR, RECEPTIONIST
    bool isActive = true;
};

struct Department {
    int departmentId = 0;
    std::string name;
    std::string location;
    std::string headDoctorName;
    std::string phoneExt;
};

struct Appointment {
    int appointmentId = 0;
    std::string appointmentCode;
    int patientId = 0;
    std::string patientName;
    int doctorId = 0;
    std::string doctorName;
    std::string appointmentDate; // YYYY-MM-DD
    std::string appointmentTime; // HH:MM:SS
    std::string status;          // WAITING, SCHEDULED, IN_PROGRESS, COMPLETED, CANCELLED
    std::string reason;
    int queuePosition = 0;
};

struct MedicalRecord {
    int recordId = 0;
    int patientId = 0;
    std::string patientName;
    int doctorId = 0;
    std::string doctorName;
    int appointmentId = 0; // 0 means NULL
    std::string visitDate;
    std::string diagnosis;
    std::string prescription;
    std::string notes;
    std::string followUpDate; // empty means NULL
};

struct DashboardStats {
    int totalPatients = 0;
    int totalDoctors = 0;
    int availableDoctors = 0;
    int totalDepartments = 0;
    int totalAppointments = 0;
    int waitingAppointments = 0;
    int scheduledAppointments = 0;
    int completedAppointments = 0;
    int todaysAppointments = 0;
    int totalMedicalRecords = 0;
    double completedRevenue = 0.0;
};

struct DepartmentReportRow {
    int departmentId = 0;
    std::string departmentName;
    int doctorCount = 0;
    int appointmentCount = 0;
};

struct BloodGroupReportRow {
    std::string bloodGroup;
    int patientCount = 0;
};

#endif // MODELS_H

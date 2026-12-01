#ifndef HOSPITAL_APP_H
#define HOSPITAL_APP_H

#include "ActivityStack.h"
#include "AppointmentQueue.h"
#include "DatabaseManager.h"
#include "Models.h"
#include "PatientLinkedList.h"
#include <string>

/**
 * @file HospitalApp.h
 * @brief Main application controller coordinating UI, OOP models, DSA structures, and MySQL CRUD.
 */
class HospitalApp {
private:
    DatabaseManager db_;
    User currentUser_;
    bool loggedIn_ = false;
    std::string configPath_ = "config/db.cfg";

    // Native C++ DSA structures maintained in memory alongside MySQL
    PatientLinkedList patientList_;
    AppointmentQueue waitingQueue_;
    ActivityStack activityStack_;

    void syncInMemoryDSA();
    void logActivity(const std::string& action, const std::string& details);

    bool connectToDatabaseFlow();
    bool loginFlow();

    // Menu Handlers
    void mainMenuLoop();
    void patientMenu();
    void doctorMenu();
    void appointmentMenu();
    void medicalRecordMenu();
    void departmentAndUserMenu();
    void reportsAndDsaMenu();
    void backupMenu();
    void databaseSettingsMenu();

    // Patient sub-actions
    void addPatient();
    void viewAllPatients();
    void searchPatients();
    void updatePatient();
    void deletePatient();
    void sortPatientsDemo();
    void recursivePatientDemo();

    // Doctor sub-actions
    void addDoctor();
    void viewAllDoctors();
    void searchDoctors();
    void updateDoctor();
    void deleteDoctor();
    void sortDoctorsByFeeDemo();

    // Appointment sub-actions
    void bookAppointment();
    void viewAllAppointments();
    void viewWaitingQueue();
    void callNextWaitingPatient();
    void updateAppointment();
    void cancelAppointment();

    // Medical Record sub-actions
    void addMedicalRecord();
    void viewAllMedicalRecords();
    void viewPatientMedicalHistory();
    void updateMedicalRecord();
    void deleteMedicalRecord();

    // Reports & DSA Explorer sub-actions
    void showMysqlReports();
    void runSearchComparisonDemo();
    void runSortComparisonDemo();
    void viewActivityStack();

public:
    HospitalApp();
    ~HospitalApp();

    int run();
};

#endif // HOSPITAL_APP_H

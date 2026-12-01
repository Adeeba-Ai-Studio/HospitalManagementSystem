#ifndef CONSOLE_UI_H
#define CONSOLE_UI_H

#include "ActivityStack.h"
#include "DSA.h"
#include "Doctor.h"
#include "Models.h"
#include "Patient.h"
#include <string>

/**
 * @file ConsoleUI.h
 * @brief Formatted ASCII console presentation layer (tables, headers, dashboard, badges).
 */
namespace ConsoleUI {
    void printAppBanner();
    void printSectionHeader(const std::string& title);
    void printSuccess(const std::string& msg);
    void printWarning(const std::string& msg);
    void printError(const std::string& msg);
    void printInfo(const std::string& msg);

    void printDashboard(const DashboardStats& stats,
                        const User& currentUser,
                        const std::string& serverVersion,
                        int linkedListSize,
                        int waitingQueueSize,
                        int activityStackSize);

    void printPatientsTable(const DynamicArray<Patient>& patients);
    void printPatientDetails(const Patient& p);

    void printDoctorsTable(const DynamicArray<Doctor>& doctors);
    void printDoctorDetails(const Doctor& d);

    void printDepartmentsTable(const DynamicArray<Department>& depts);
    void printAppointmentsTable(const DynamicArray<Appointment>& appts);
    void printMedicalRecordsTable(const DynamicArray<MedicalRecord>& records);
    void printUsersTable(const DynamicArray<User>& users);

    void printActivityHistory(const DynamicArray<ActivityEntry>& entries);
    void printDepartmentReport(const DynamicArray<DepartmentReportRow>& rows);
    void printBloodGroupReport(const DynamicArray<BloodGroupReportRow>& rows);
}

#endif // CONSOLE_UI_H

#include "ConsoleUI.h"
#include "Utils.h"
#include <iomanip>
#include <iostream>
#include <sstream>

namespace ConsoleUI {

static const char* C_RESET  = "\033[0m";
static const char* C_CYAN   = "\033[96m";
static const char* C_GREEN  = "\033[92m";
static const char* C_YELLOW = "\033[93m";
static const char* C_RED    = "\033[91m";
static const char* C_BLUE   = "\033[94m";
static const char* C_BOLD   = "\033[1m";

void printAppBanner() {
    std::cout << C_CYAN << C_BOLD;
    std::cout << "+==================================================================================+\n";
    std::cout << "|               HOSPITAL MANAGEMENT SYSTEM  (C++17 + DSA + MySQL 8)                |\n";
    std::cout << "|          OOP Architecture | Prepared Statements | Native Data Structures         |\n";
    std::cout << "+==================================================================================+\n";
    std::cout << C_RESET;
}

void printSectionHeader(const std::string& title) {
    std::cout << "\n" << C_BLUE << C_BOLD;
    std::cout << "+----------------------------------------------------------------------------------+\n";
    std::cout << "| " << std::left << std::setw(80) << title << " |\n";
    std::cout << "+----------------------------------------------------------------------------------+\n";
    std::cout << C_RESET;
}

void printSuccess(const std::string& msg) {
    std::cout << C_GREEN << "  [OK] " << msg << C_RESET << "\n";
}

void printWarning(const std::string& msg) {
    std::cout << C_YELLOW << "  [!] " << msg << C_RESET << "\n";
}

void printError(const std::string& msg) {
    std::cout << C_RED << "  [ERROR] " << msg << C_RESET << "\n";
}

void printInfo(const std::string& msg) {
    std::cout << C_CYAN << "  [INFO] " << msg << C_RESET << "\n";
}

void printDashboard(const DashboardStats& stats,
                    const User& currentUser,
                    const std::string& serverVersion,
                    int linkedListSize,
                    int waitingQueueSize,
                    int activityStackSize) {
    printAppBanner();
    std::cout << "  Logged in: " << C_BOLD << currentUser.fullName << C_RESET
              << " (" << C_CYAN << currentUser.role << C_RESET << ")"
              << "   |   MySQL Server: " << C_GREEN << serverVersion << C_RESET
              << "   |   Date: " << Utils::currentDate() << "\n";

    std::cout << "\n" << C_BOLD << "  LIVE HOSPITAL DASHBOARD (Queried from MySQL)" << C_RESET << "\n";
    std::cout << "  +--------------------------+--------------------------+--------------------------+\n";
    std::cout << "  | Patients: " << std::left << std::setw(14) << stats.totalPatients
              << "| Doctors: " << std::setw(15)
              << (std::to_string(stats.totalDoctors) + " (" + std::to_string(stats.availableDoctors) + " avail)")
              << "| Departments: " << std::setw(11) << stats.totalDepartments << "|\n";

    std::ostringstream revOss;
    revOss << "$" << std::fixed << std::setprecision(2) << stats.completedRevenue;

    std::cout << "  | Appointments: " << std::setw(10) << stats.totalAppointments
              << "| Waiting Queue: " << std::setw(9) << stats.waitingAppointments
              << "| Today's Visits: " << std::setw(8) << stats.todaysAppointments << "|\n";

    std::cout << "  | Completed: " << std::setw(13) << stats.completedAppointments
              << "| Medical Records: " << std::setw(7) << stats.totalMedicalRecords
              << "| Completed Rev: " << std::setw(9) << revOss.str() << "|\n";
    std::cout << "  +--------------------------+--------------------------+--------------------------+\n";
    std::cout << C_CYAN << "  In-Memory DSA State -> LinkedList: " << linkedListSize
              << " patients | FIFO Queue: " << waitingQueueSize
              << " waiting | Activity Stack: " << activityStackSize << " actions\n" << C_RESET;
}

void printPatientsTable(const DynamicArray<Patient>& patients) {
    if (patients.empty()) {
        printWarning("No patient records found.");
        return;
    }
    std::cout << "\n  +----+----------+----------------------+-----+--------+-------+---------------+------------+\n";
    std::cout << "  | ID | Code     | Full Name            | Age | Gender | Blood | Phone         | Reg Date   |\n";
    std::cout << "  +----+----------+----------------------+-----+--------+-------+---------------+------------+\n";
    for (int i = 0; i < patients.size(); ++i) {
        const Patient& p = patients[i];
        std::cout << "  | " << std::right << std::setw(2) << p.getId() << " "
                  << "| " << std::left << std::setw(8) << Utils::truncate(p.getPatientCode(), 8) << " "
                  << "| " << std::setw(20) << Utils::truncate(p.getFullName(), 20) << " "
                  << "| " << std::right << std::setw(3) << p.getAge() << " "
                  << "| " << std::left << std::setw(6) << Utils::truncate(p.getGender(), 6) << " "
                  << "| " << std::setw(5) << Utils::truncate(p.getBloodGroup(), 5) << " "
                  << "| " << std::setw(13) << Utils::truncate(p.getPhone(), 13) << " "
                  << "| " << std::setw(10) << Utils::truncate(p.getRegistrationDate(), 10) << " |\n";
    }
    std::cout << "  +----+----------+----------------------+-----+--------+-------+---------------+------------+\n";
    std::cout << "  Total records: " << patients.size() << "\n";
}

void printPatientDetails(const Patient& p) {
    std::cout << "\n  +-------------------- PATIENT PROFILE --------------------+\n";
    std::cout << "  | Patient ID        : " << std::left << std::setw(35) << p.getId() << "|\n";
    std::cout << "  | Patient Code      : " << std::setw(35) << p.getPatientCode() << "|\n";
    std::cout << "  | Full Name         : " << std::setw(35) << Utils::truncate(p.getFullName(), 35) << "|\n";
    std::cout << "  | Age / Gender      : " << std::setw(35) << (std::to_string(p.getAge()) + " / " + p.getGender()) << "|\n";
    std::cout << "  | Blood Group       : " << std::setw(35) << p.getBloodGroup() << "|\n";
    std::cout << "  | Phone             : " << std::setw(35) << p.getPhone() << "|\n";
    std::cout << "  | Email             : " << std::setw(35) << (p.getEmail().empty() ? "-" : Utils::truncate(p.getEmail(), 35)) << "|\n";
    std::cout << "  | Address           : " << std::setw(35) << Utils::truncate(p.getAddress(), 35) << "|\n";
    std::cout << "  | Emergency Contact : " << std::setw(35) << p.getEmergencyContact() << "|\n";
    std::cout << "  | Registration Date : " << std::setw(35) << p.getRegistrationDate() << "|\n";
    std::cout << "  +---------------------------------------------------------+\n";
}

void printDoctorsTable(const DynamicArray<Doctor>& doctors) {
    if (doctors.empty()) {
        printWarning("No doctor records found.");
        return;
    }
    std::cout << "\n  +----+----------+--------------------+--------------------+--------------+---------+-----------+\n";
    std::cout << "  | ID | Code     | Doctor Name        | Specialization     | Department   | Fee ($) | Status    |\n";
    std::cout << "  +----+----------+--------------------+--------------------+--------------+---------+-----------+\n";
    for (int i = 0; i < doctors.size(); ++i) {
        const Doctor& d = doctors[i];
        std::ostringstream feeOss;
        feeOss << std::fixed << std::setprecision(2) << d.getConsultationFee();
        std::cout << "  | " << std::right << std::setw(2) << d.getId() << " "
                  << "| " << std::left << std::setw(8) << Utils::truncate(d.getDoctorCode(), 8) << " "
                  << "| " << std::setw(18) << Utils::truncate(d.getFullName(), 18) << " "
                  << "| " << std::setw(18) << Utils::truncate(d.getSpecialization(), 18) << " "
                  << "| " << std::setw(12) << Utils::truncate(d.getDepartmentName(), 12) << " "
                  << "| " << std::right << std::setw(7) << feeOss.str() << " "
                  << "| " << std::left << std::setw(9) << Utils::truncate(d.getAvailabilityStatus(), 9) << " |\n";
    }
    std::cout << "  +----+----------+--------------------+--------------------+--------------+---------+-----------+\n";
    std::cout << "  Total doctors: " << doctors.size() << "\n";
}

void printDoctorDetails(const Doctor& d) {
    std::ostringstream feeOss;
    feeOss << "$" << std::fixed << std::setprecision(2) << d.getConsultationFee();
    std::cout << "\n  +-------------------- DOCTOR PROFILE ---------------------+\n";
    std::cout << "  | Doctor ID      : " << std::left << std::setw(38) << d.getId() << "|\n";
    std::cout << "  | Doctor Code    : " << std::setw(38) << d.getDoctorCode() << "|\n";
    std::cout << "  | Full Name      : " << std::setw(38) << Utils::truncate(d.getFullName(), 38) << "|\n";
    std::cout << "  | Specialization : " << std::setw(38) << Utils::truncate(d.getSpecialization(), 38) << "|\n";
    std::cout << "  | Department     : " << std::setw(38) << Utils::truncate(d.getDepartmentName(), 38) << "|\n";
    std::cout << "  | Phone          : " << std::setw(38) << d.getPhone() << "|\n";
    std::cout << "  | Email          : " << std::setw(38) << Utils::truncate(d.getEmail(), 38) << "|\n";
    std::cout << "  | Fee            : " << std::setw(38) << feeOss.str() << "|\n";
    std::cout << "  | Availability   : " << std::setw(38) << d.getAvailabilityStatus() << "|\n";
    std::cout << "  +---------------------------------------------------------+\n";
}

void printDepartmentsTable(const DynamicArray<Department>& depts) {
    if (depts.empty()) {
        printWarning("No departments found.");
        return;
    }
    std::cout << "\n  +----+--------------------+--------------------+----------------------+----------+\n";
    std::cout << "  | ID | Department Name    | Location           | Head Doctor          | Ext      |\n";
    std::cout << "  +----+--------------------+--------------------+----------------------+----------+\n";
    for (int i = 0; i < depts.size(); ++i) {
        const Department& d = depts[i];
        std::cout << "  | " << std::right << std::setw(2) << d.departmentId << " "
                  << "| " << std::left << std::setw(18) << Utils::truncate(d.name, 18) << " "
                  << "| " << std::setw(18) << Utils::truncate(d.location, 18) << " "
                  << "| " << std::setw(20) << Utils::truncate(d.headDoctorName, 20) << " "
                  << "| " << std::setw(8) << Utils::truncate(d.phoneExt, 8) << " |\n";
    }
    std::cout << "  +----+--------------------+--------------------+----------------------+----------+\n";
}

void printAppointmentsTable(const DynamicArray<Appointment>& appts) {
    if (appts.empty()) {
        printWarning("No appointments found.");
        return;
    }
    std::cout << "\n  +----+----------+------------------+------------------+------------+----------+-------------+---+\n";
    std::cout << "  | ID | Code     | Patient          | Doctor           | Date       | Time     | Status      | Q |\n";
    std::cout << "  +----+----------+------------------+------------------+------------+----------+-------------+---+\n";
    for (int i = 0; i < appts.size(); ++i) {
        const Appointment& a = appts[i];
        std::cout << "  | " << std::right << std::setw(2) << a.appointmentId << " "
                  << "| " << std::left << std::setw(8) << Utils::truncate(a.appointmentCode, 8) << " "
                  << "| " << std::setw(16) << Utils::truncate(a.patientName, 16) << " "
                  << "| " << std::setw(16) << Utils::truncate(a.doctorName, 16) << " "
                  << "| " << std::setw(10) << Utils::truncate(a.appointmentDate, 10) << " "
                  << "| " << std::setw(8) << Utils::truncate(a.appointmentTime, 8) << " "
                  << "| " << std::setw(11) << Utils::truncate(a.status, 11) << " "
                  << "| " << std::right << std::setw(1) << a.queuePosition << " |\n";
    }
    std::cout << "  +----+----------+------------------+------------------+------------+----------+-------------+---+\n";
    std::cout << "  Total appointments: " << appts.size() << "\n";
}

void printMedicalRecordsTable(const DynamicArray<MedicalRecord>& records) {
    if (records.empty()) {
        printWarning("No medical records found.");
        return;
    }
    std::cout << "\n  +----+------------------+------------------+------------+----------------------+----------------------+\n";
    std::cout << "  | ID | Patient          | Doctor           | Visit Date | Diagnosis            | Prescription         |\n";
    std::cout << "  +----+------------------+------------------+------------+----------------------+----------------------+\n";
    for (int i = 0; i < records.size(); ++i) {
        const MedicalRecord& r = records[i];
        std::cout << "  | " << std::right << std::setw(2) << r.recordId << " "
                  << "| " << std::left << std::setw(16) << Utils::truncate(r.patientName, 16) << " "
                  << "| " << std::setw(16) << Utils::truncate(r.doctorName, 16) << " "
                  << "| " << std::setw(10) << Utils::truncate(r.visitDate, 10) << " "
                  << "| " << std::setw(20) << Utils::truncate(r.diagnosis, 20) << " "
                  << "| " << std::setw(20) << Utils::truncate(r.prescription, 20) << " |\n";
    }
    std::cout << "  +----+------------------+------------------+------------+----------------------+----------------------+\n";
    std::cout << "  Total medical records: " << records.size() << "\n";
}

void printUsersTable(const DynamicArray<User>& users) {
    if (users.empty()) {
        printWarning("No users found.");
        return;
    }
    std::cout << "\n  +----+--------------+------------------------+--------------+--------+\n";
    std::cout << "  | ID | Username     | Full Name              | Role         | Active |\n";
    std::cout << "  +----+--------------+------------------------+--------------+--------+\n";
    for (int i = 0; i < users.size(); ++i) {
        const User& u = users[i];
        std::cout << "  | " << std::right << std::setw(2) << u.userId << " "
                  << "| " << std::left << std::setw(12) << Utils::truncate(u.username, 12) << " "
                  << "| " << std::setw(22) << Utils::truncate(u.fullName, 22) << " "
                  << "| " << std::setw(12) << Utils::truncate(u.role, 12) << " "
                  << "| " << std::setw(6) << (u.isActive ? "Yes" : "No") << " |\n";
    }
    std::cout << "  +----+--------------+------------------------+--------------+--------+\n";
}

void printActivityHistory(const DynamicArray<ActivityEntry>& entries) {
    if (entries.empty()) {
        printWarning("Activity stack is empty.");
        return;
    }
    std::cout << "\n  +---------------------+--------------+--------------------+--------------------------------+\n";
    std::cout << "  | Timestamp           | User         | Action             | Details                        |\n";
    std::cout << "  +---------------------+--------------+--------------------+--------------------------------+\n";
    for (int i = 0; i < entries.size(); ++i) {
        const ActivityEntry& e = entries[i];
        std::cout << "  | " << std::left << std::setw(19) << Utils::truncate(e.timestamp, 19) << " "
                  << "| " << std::setw(12) << Utils::truncate(e.username, 12) << " "
                  << "| " << std::setw(18) << Utils::truncate(e.action, 18) << " "
                  << "| " << std::setw(30) << Utils::truncate(e.details, 30) << " |\n";
    }
    std::cout << "  +---------------------+--------------+--------------------+--------------------------------+\n";
}

void printDepartmentReport(const DynamicArray<DepartmentReportRow>& rows) {
    std::cout << "\n  +----+----------------------+---------+--------------+\n";
    std::cout << "  | ID | Department           | Doctors | Appointments |\n";
    std::cout << "  +----+----------------------+---------+--------------+\n";
    for (int i = 0; i < rows.size(); ++i) {
        std::cout << "  | " << std::right << std::setw(2) << rows[i].departmentId << " "
                  << "| " << std::left << std::setw(20) << Utils::truncate(rows[i].departmentName, 20) << " "
                  << "| " << std::right << std::setw(7) << rows[i].doctorCount << " "
                  << "| " << std::setw(12) << rows[i].appointmentCount << " |\n";
    }
    std::cout << "  +----+----------------------+---------+--------------+\n";
}

void printBloodGroupReport(const DynamicArray<BloodGroupReportRow>& rows) {
    std::cout << "\n  +-------------+----------+\n";
    std::cout << "  | Blood Group | Patients |\n";
    std::cout << "  +-------------+----------+\n";
    for (int i = 0; i < rows.size(); ++i) {
        std::cout << "  | " << std::left << std::setw(11) << rows[i].bloodGroup << " "
                  << "| " << std::right << std::setw(8) << rows[i].patientCount << " |\n";
    }
    std::cout << "  +-------------+----------+\n";
}

} // namespace ConsoleUI

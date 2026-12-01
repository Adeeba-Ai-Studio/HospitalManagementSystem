#include "HospitalApp.h"
#include "Algorithms.h"
#include "BackupManager.h"
#include "ConsoleUI.h"
#include "Exceptions.h"
#include "Repositories.h"
#include "Utils.h"
#include <iomanip>
#include <iostream>

HospitalApp::HospitalApp() = default;
HospitalApp::~HospitalApp() = default;

void HospitalApp::logActivity(const std::string& action, const std::string& details) {
    std::string uname = loggedIn_ ? currentUser_.username : "guest";
    activityStack_.push(uname, action, details);
}

void HospitalApp::syncInMemoryDSA() {
    PatientRepository patRepo(&db_);
    patRepo.loadIntoLinkedList(patientList_);

    waitingQueue_.clear();
    AppointmentRepository apptRepo(&db_);
    DynamicArray<Appointment> waiting = apptRepo.getWaitingList();
    for (int i = 0; i < waiting.size(); ++i) {
        waitingQueue_.enqueue(waiting[i]);
    }
}

bool HospitalApp::connectToDatabaseFlow() {
    DbConfig cfg = DbConfig::loadFromFile(configPath_);
    db_.setConfig(cfg);

    while (true) {
        try {
            ConsoleUI::printInfo("Connecting to MySQL at " + cfg.host + ":" +
                                 std::to_string(cfg.port) + " (" + cfg.database + ")...");
            db_.connect();
            ConsoleUI::printSuccess("Connected to MySQL Server " + db_.getServerInfo());
            return true;
        } catch (const DatabaseException& ex) {
            ConsoleUI::printError(ex.what());
            std::cout << "\n  Options:\n"
                      << "  1. Reconfigure MySQL connection settings\n"
                      << "  2. Retry connection\n"
                      << "  0. Exit\n";
            int ch = Utils::readInt("  Select option: ", 0, 2);
            if (ch == 0) return false;
            if (ch == 1) {
                cfg.host = Utils::readNonEmptyLine("  MySQL Host [" + cfg.host + "]: ");
                cfg.port = static_cast<unsigned int>(Utils::readInt("  MySQL Port (default 3306): ", 1, 65535));
                cfg.user = Utils::readNonEmptyLine("  MySQL Username: ");
                cfg.password = Utils::readPassword("  MySQL Password (leave blank if none): ");
                cfg.database = Utils::readNonEmptyLine("  Database Name [" + cfg.database + "]: ");
                db_.setConfig(cfg);
                if (Utils::confirmAction("  Save credentials to " + configPath_ + "?")) {
                    cfg.saveToFile(configPath_);
                }
            }
        }
    }
}

bool HospitalApp::loginFlow() {
    UserRepository userRepo(&db_);
    for (int attempt = 1; attempt <= 3; ++attempt) {
        Utils::clearScreen();
        ConsoleUI::printAppBanner();
        ConsoleUI::printSectionHeader("USER LOGIN (Attempt " + std::to_string(attempt) + " of 3)");
        std::cout << "  Default demo accounts: admin/admin123 | dr.carter/doctor123 | reception/recept123\n\n";

        std::string username = Utils::readNonEmptyLine("  Username: ");
        std::string password = Utils::readPassword("  Password: ");

        try {
            User user;
            if (userRepo.authenticate(username, password, user)) {
                currentUser_ = user;
                loggedIn_ = true;
                syncInMemoryDSA();
                logActivity("LOGIN", "Signed in as " + user.role);
                ConsoleUI::printSuccess("Welcome, " + user.fullName + " (" + user.role + ")!");
                Utils::pauseScreen();
                return true;
            } else {
                ConsoleUI::printError("Invalid username or password, or account inactive.");
                if (attempt < 3) Utils::pauseScreen();
            }
        } catch (const HospitalException& ex) {
            ConsoleUI::printError(ex.what());
            if (attempt < 3) Utils::pauseScreen();
        }
    }
    ConsoleUI::printError("Maximum login attempts exceeded. Exiting application.");
    return false;
}

int HospitalApp::run() {
    Utils::initConsole();
    if (!connectToDatabaseFlow()) {
        return 1;
    }

    while (true) {
        if (!loginFlow()) {
            return 1;
        }
        mainMenuLoop();
        if (!loggedIn_) {
            // User chose Logout; ask whether to sign in again or exit
            if (!Utils::confirmAction("  Do you want to log in with another account?")) {
                break;
            }
        } else {
            break;
        }
    }
    ConsoleUI::printInfo("Thank you for using Hospital Management System. Goodbye!");
    return 0;
}

void HospitalApp::mainMenuLoop() {
    ReportRepository reportRepo(&db_);
    while (loggedIn_) {
        Utils::clearScreen();
        try {
            DashboardStats stats = reportRepo.getDashboardStats();
            ConsoleUI::printDashboard(stats,
                                      currentUser_,
                                      db_.getServerInfo(),
                                      patientList_.size(),
                                      waitingQueue_.size(),
                                      activityStack_.size());
        } catch (const HospitalException& ex) {
            ConsoleUI::printAppBanner();
            ConsoleUI::printError(std::string("Dashboard query failed: ") + ex.what());
        }

        std::cout << "\n  MAIN MENU\n"
                  << "  1. Patient Management (Linked List + CRUD + Search/Sort)\n"
                  << "  2. Doctor Management (CRUD + Selection Sort + Recursion)\n"
                  << "  3. Appointments & Waiting Queue (FIFO Queue + CRUD)\n"
                  << "  4. Medical Records Management\n"
                  << "  5. Departments & Staff Users\n"
                  << "  6. Reports & Live DSA Explorer (Binary Search / Sort / Stack)\n"
                  << "  7. File Backups & Restore (CSV / SQL)\n"
                  << "  8. Database Connectivity & Settings\n"
                  << "  9. Logout\n"
                  << "  0. Exit Application\n";

        int choice = Utils::readInt("\n  Enter choice [0-9]: ", 0, 9);
        switch (choice) {
            case 1: patientMenu(); break;
            case 2: doctorMenu(); break;
            case 3: appointmentMenu(); break;
            case 4: medicalRecordMenu(); break;
            case 5: departmentAndUserMenu(); break;
            case 6: reportsAndDsaMenu(); break;
            case 7: backupMenu(); break;
            case 8: databaseSettingsMenu(); break;
            case 9:
                logActivity("LOGOUT", "User logged out");
                loggedIn_ = false;
                break;
            case 0:
                logActivity("EXIT", "Application closed");
                return;
        }
    }
}

// ============================================================================
// 1. Patient Management
// ============================================================================
void HospitalApp::patientMenu() {
    while (true) {
        Utils::clearScreen();
        ConsoleUI::printSectionHeader("PATIENT MANAGEMENT (Singly Linked List + MySQL)");
        std::cout << "  1. Add New Patient\n"
                  << "  2. View All Patients (from Linked List)\n"
                  << "  3. Search Patient (SQL / Linear Search / Binary Search)\n"
                  << "  4. Update Patient\n"
                  << "  5. Delete Patient (with Confirmation)\n"
                  << "  6. Sort Patients (Bubble Sort & Selection Sort)\n"
                  << "  7. Recursive Linked List Traversal & Count\n"
                  << "  0. Back to Main Menu\n";
        int ch = Utils::readInt("\n  Choice: ", 0, 7);
        if (ch == 0) return;

        try {
            switch (ch) {
                case 1: addPatient(); break;
                case 2: viewAllPatients(); break;
                case 3: searchPatients(); break;
                case 4: updatePatient(); break;
                case 5: deletePatient(); break;
                case 6: sortPatientsDemo(); break;
                case 7: recursivePatientDemo(); break;
            }
        } catch (const HospitalException& ex) {
            ConsoleUI::printError(ex.what());
        }
        Utils::pauseScreen();
    }
}

void HospitalApp::addPatient() {
    ConsoleUI::printSectionHeader("ADD NEW PATIENT");
    PatientRepository repo(&db_);
    std::string code = repo.generateNextCode();
    std::cout << "  Assigned Patient Code: " << code << "\n";

    std::string name = Utils::readNonEmptyLine("  Full Name: ");
    int age = Utils::readInt("  Age (0-130): ", 0, 130);
    std::string gender = Utils::readNonEmptyLine("  Gender (Male/Female/Other): ");
    std::string blood = Utils::readNonEmptyLine("  Blood Group (A+,A-,B+,B-,AB+,AB-,O+,O-): ");
    std::string phone = Utils::readNonEmptyLine("  Phone (e.g. 555-1020): ");
    std::string email = Utils::readLine("  Email (optional, press Enter to skip): ");
    std::string address = Utils::readNonEmptyLine("  Address: ");
    std::string emergency = Utils::readNonEmptyLine("  Emergency Contact Phone: ");
    std::string regDate = Utils::currentDate();

    Patient p(0, code, name, age, gender, blood, phone, email, address, emergency, regDate);
    int newId = repo.create(p);
    patientList_.insertBack(p);
    logActivity("ADD_PATIENT", "ID=" + std::to_string(newId) + " (" + p.getFullName() + ")");
    ConsoleUI::printSuccess("Patient added successfully with ID " + std::to_string(newId) + " and Code " + code);
}

void HospitalApp::viewAllPatients() {
    ConsoleUI::printSectionHeader("ALL PATIENTS (In-Memory Singly Linked List)");
    DynamicArray<Patient> arr = patientList_.toDynamicArray();
    ConsoleUI::printPatientsTable(arr);
}

void HospitalApp::searchPatients() {
    ConsoleUI::printSectionHeader("SEARCH PATIENT");
    std::cout << "  1. Search by Name / Code / Phone (Linear Search on Linked List)\n"
              << "  2. Search by Exact Patient ID (Binary Search on Selection-Sorted Array)\n"
              << "  3. Search via MySQL Prepared Statement (LIKE query)\n";
    int mode = Utils::readInt("  Select search mode: ", 1, 3);

    if (mode == 1) {
        std::string kw = Utils::readNonEmptyLine("  Enter name, code, or phone keyword: ");
        DynamicArray<Patient> matches = patientList_.searchByNameLinear(kw);
        ConsoleUI::printPatientsTable(matches);
        logActivity("SEARCH_PATIENT", "Linear search: " + kw);
    } else if (mode == 2) {
        int id = Utils::readInt("  Enter Patient ID: ", 1, 1000000);
        DynamicArray<Patient> arr = patientList_.toDynamicArray();
        AlgorithmStats sortStats{}, bsStats{};
        Algorithms::selectionSortPatientsById(arr, &sortStats);
        int idx = Algorithms::binarySearchPatientById(arr, id, &bsStats);
        ConsoleUI::printInfo("Binary Search completed in " + std::to_string(bsStats.comparisons) +
                             " comparison(s) over " + std::to_string(arr.size()) + " sorted records.");
        if (idx >= 0) {
            ConsoleUI::printPatientDetails(arr[idx]);
        } else {
            ConsoleUI::printWarning("No patient found with ID " + std::to_string(id));
        }
        logActivity("BINARY_SEARCH", "Patient ID=" + std::to_string(id));
    } else {
        std::string kw = Utils::readNonEmptyLine("  Enter SQL search keyword: ");
        PatientRepository repo(&db_);
        DynamicArray<Patient> matches = repo.search(kw);
        ConsoleUI::printPatientsTable(matches);
    }
}

void HospitalApp::updatePatient() {
    ConsoleUI::printSectionHeader("UPDATE PATIENT");
    viewAllPatients();
    int id = Utils::readInt("\n  Enter Patient ID to update (0 to cancel): ", 0, 1000000);
    if (id == 0) return;

    PatientRepository repo(&db_);
    Patient p;
    if (!repo.findById(id, p)) {
        throw NotFoundException("Patient ID " + std::to_string(id) + " not found.");
    }
    ConsoleUI::printPatientDetails(p);
    std::cout << "  Leave field blank to keep existing value.\n";

    std::string s = Utils::readLine("  Full Name [" + p.getFullName() + "]: ");
    if (!s.empty()) p.setFullName(s);

    s = Utils::readLine("  Age [" + std::to_string(p.getAge()) + "]: ");
    if (!s.empty()) p.setAge(std::stoi(s));

    s = Utils::readLine("  Gender [" + p.getGender() + "]: ");
    if (!s.empty()) p.setGender(s);

    s = Utils::readLine("  Blood Group [" + p.getBloodGroup() + "]: ");
    if (!s.empty()) p.setBloodGroup(s);

    s = Utils::readLine("  Phone [" + p.getPhone() + "]: ");
    if (!s.empty()) p.setPhone(s);

    s = Utils::readLine("  Email [" + p.getEmail() + "]: ");
    if (!s.empty()) p.setEmail(s);

    s = Utils::readLine("  Address [" + p.getAddress() + "]: ");
    if (!s.empty()) p.setAddress(s);

    s = Utils::readLine("  Emergency Contact [" + p.getEmergencyContact() + "]: ");
    if (!s.empty()) p.setEmergencyContact(s);

    if (repo.update(p)) {
        patientList_.updateById(p);
        logActivity("UPDATE_PATIENT", "ID=" + std::to_string(id));
        ConsoleUI::printSuccess("Patient record updated in MySQL and Linked List.");
    }
}

void HospitalApp::deletePatient() {
    ConsoleUI::printSectionHeader("DELETE PATIENT");
    viewAllPatients();
    int id = Utils::readInt("\n  Enter Patient ID to delete (0 to cancel): ", 0, 1000000);
    if (id == 0) return;

    PatientRepository repo(&db_);
    Patient p;
    if (!repo.findById(id, p)) {
        throw NotFoundException("Patient ID " + std::to_string(id) + " does not exist.");
    }
    ConsoleUI::printPatientDetails(p);
    ConsoleUI::printWarning("Deleting a patient also deletes their appointments and medical records (CASCADE).");
    if (!Utils::confirmAction("  Are you sure you want to permanently delete this patient?")) {
        ConsoleUI::printInfo("Deletion cancelled.");
        return;
    }

    if (repo.remove(id)) {
        syncInMemoryDSA();
        logActivity("DELETE_PATIENT", "Deleted ID=" + std::to_string(id) + " (" + p.getFullName() + ")");
        ConsoleUI::printSuccess("Patient deleted successfully.");
    }
}

void HospitalApp::sortPatientsDemo() {
    ConsoleUI::printSectionHeader("SORT PATIENTS (DSA Algorithms)");
    std::cout << "  1. Bubble Sort by Age (Ascending)\n"
              << "  2. Bubble Sort by Full Name (A-Z)\n"
              << "  3. Selection Sort by Patient ID (Ascending)\n";
    int mode = Utils::readInt("  Select sort method: ", 1, 3);

    DynamicArray<Patient> arr = patientList_.toDynamicArray();
    AlgorithmStats stats{};
    if (mode == 1) {
        Algorithms::bubbleSortPatientsByAge(arr, true, &stats);
        ConsoleUI::printInfo("Bubble Sort (Age): " + std::to_string(stats.comparisons) +
                             " comparisons, " + std::to_string(stats.swaps) + " swaps.");
    } else if (mode == 2) {
        Algorithms::bubbleSortPatientsByName(arr, &stats);
        ConsoleUI::printInfo("Bubble Sort (Name): " + std::to_string(stats.comparisons) +
                             " comparisons, " + std::to_string(stats.swaps) + " swaps.");
    } else {
        Algorithms::selectionSortPatientsById(arr, &stats);
        ConsoleUI::printInfo("Selection Sort (ID): " + std::to_string(stats.comparisons) +
                             " comparisons, " + std::to_string(stats.swaps) + " swaps.");
    }
    ConsoleUI::printPatientsTable(arr);
    logActivity("SORT_PATIENTS", "Sorted " + std::to_string(arr.size()) + " records");
}

void HospitalApp::recursivePatientDemo() {
    ConsoleUI::printSectionHeader("RECURSIVE LINKED LIST OPERATIONS");
    int recCount = patientList_.countRecursive();
    ConsoleUI::printInfo("Recursive node count (countNodesRecursive): " + std::to_string(recCount));
    std::cout << "\n  Displaying Linked List in REVERSE order via Recursion:\n";
    patientList_.displayReverseRecursive();
    logActivity("RECURSION_DEMO", "Counted & reverse-printed " + std::to_string(recCount) + " nodes");
}

// ============================================================================
// 2. Doctor Management
// ============================================================================
void HospitalApp::doctorMenu() {
    while (true) {
        Utils::clearScreen();
        ConsoleUI::printSectionHeader("DOCTOR MANAGEMENT");
        std::cout << "  1. Add New Doctor\n"
                  << "  2. View All Doctors\n"
                  << "  3. Search Doctor (SQL / Binary Search by ID)\n"
                  << "  4. Update Doctor\n"
                  << "  5. Delete Doctor (with Confirmation)\n"
                  << "  6. Sort Doctors by Fee (Selection Sort + Recursive Fee Sum)\n"
                  << "  0. Back to Main Menu\n";
        int ch = Utils::readInt("\n  Choice: ", 0, 6);
        if (ch == 0) return;

        try {
            switch (ch) {
                case 1: addDoctor(); break;
                case 2: viewAllDoctors(); break;
                case 3: searchDoctors(); break;
                case 4: updateDoctor(); break;
                case 5: deleteDoctor(); break;
                case 6: sortDoctorsByFeeDemo(); break;
            }
        } catch (const HospitalException& ex) {
            ConsoleUI::printError(ex.what());
        }
        Utils::pauseScreen();
    }
}

void HospitalApp::addDoctor() {
    ConsoleUI::printSectionHeader("ADD NEW DOCTOR");
    DepartmentRepository deptRepo(&db_);
    DynamicArray<Department> depts = deptRepo.getAll();
    if (depts.empty()) {
        throw ValidationException("No departments exist. Create a department first.");
    }
    ConsoleUI::printDepartmentsTable(depts);

    DoctorRepository docRepo(&db_);
    std::string code = docRepo.generateNextCode();
    std::cout << "\n  Assigned Doctor Code: " << code << "\n";

    std::string name = Utils::readNonEmptyLine("  Full Name (e.g. Dr. Nadia Khan): ");
    std::string spec = Utils::readNonEmptyLine("  Specialization: ");
    int deptId = Utils::readInt("  Department ID from table above: ", 1, 1000000);
    Department dCheck;
    if (!deptRepo.findById(deptId, dCheck)) {
        throw NotFoundException("Department ID " + std::to_string(deptId) + " does not exist.");
    }
    std::string phone = Utils::readNonEmptyLine("  Phone: ");
    std::string email = Utils::readNonEmptyLine("  Email: ");
    double fee = Utils::readDouble("  Consultation Fee ($): ", 0.0, 100000.0);
    std::string status = Utils::readNonEmptyLine("  Availability (AVAILABLE/BUSY/ON_LEAVE): ");

    Doctor doc(0, code, name, spec, deptId, dCheck.name, phone, email, fee, status);
    int newId = docRepo.create(doc);
    logActivity("ADD_DOCTOR", "ID=" + std::to_string(newId) + " (" + doc.getFullName() + ")");
    ConsoleUI::printSuccess("Doctor created with ID " + std::to_string(newId) + " and Code " + code);
}

void HospitalApp::viewAllDoctors() {
    ConsoleUI::printSectionHeader("ALL DOCTORS");
    DoctorRepository repo(&db_);
    ConsoleUI::printDoctorsTable(repo.getAll());
}

void HospitalApp::searchDoctors() {
    ConsoleUI::printSectionHeader("SEARCH DOCTOR");
    std::cout << "  1. Search by Name / Code / Specialization / Department (MySQL)\n"
              << "  2. Binary Search by Exact Doctor ID (on Selection-Sorted Array)\n";
    int mode = Utils::readInt("  Choice: ", 1, 2);

    DoctorRepository repo(&db_);
    if (mode == 1) {
        std::string kw = Utils::readNonEmptyLine("  Enter search keyword: ");
        ConsoleUI::printDoctorsTable(repo.search(kw));
    } else {
        int id = Utils::readInt("  Enter Doctor ID: ", 1, 1000000);
        DynamicArray<Doctor> docs = repo.getAll();
        AlgorithmStats sortStats{}, bsStats{};
        Algorithms::selectionSortDoctorsById(docs, &sortStats);
        int idx = Algorithms::binarySearchDoctorById(docs, id, &bsStats);
        ConsoleUI::printInfo("Binary Search took " + std::to_string(bsStats.comparisons) + " comparison(s).");
        if (idx >= 0) {
            ConsoleUI::printDoctorDetails(docs[idx]);
        } else {
            ConsoleUI::printWarning("Doctor ID " + std::to_string(id) + " not found.");
        }
    }
}

void HospitalApp::updateDoctor() {
    ConsoleUI::printSectionHeader("UPDATE DOCTOR");
    viewAllDoctors();
    int id = Utils::readInt("\n  Enter Doctor ID to update (0 to cancel): ", 0, 1000000);
    if (id == 0) return;

    DoctorRepository repo(&db_);
    Doctor doc;
    if (!repo.findById(id, doc)) {
        throw NotFoundException("Doctor ID " + std::to_string(id) + " not found.");
    }
    ConsoleUI::printDoctorDetails(doc);
    std::cout << "  Leave blank to keep current value.\n";

    std::string s = Utils::readLine("  Full Name [" + doc.getFullName() + "]: ");
    if (!s.empty()) doc.setFullName(s);

    s = Utils::readLine("  Specialization [" + doc.getSpecialization() + "]: ");
    if (!s.empty()) doc.setSpecialization(s);

    s = Utils::readLine("  Department ID [" + std::to_string(doc.getDepartmentId()) + "]: ");
    if (!s.empty()) doc.setDepartmentId(std::stoi(s));

    s = Utils::readLine("  Phone [" + doc.getPhone() + "]: ");
    if (!s.empty()) doc.setPhone(s);

    s = Utils::readLine("  Email [" + doc.getEmail() + "]: ");
    if (!s.empty()) doc.setEmail(s);

    s = Utils::readLine("  Consultation Fee [" + std::to_string(doc.getConsultationFee()) + "]: ");
    if (!s.empty()) doc.setConsultationFee(std::stod(s));

    s = Utils::readLine("  Status (AVAILABLE/BUSY/ON_LEAVE) [" + doc.getAvailabilityStatus() + "]: ");
    if (!s.empty()) doc.setAvailabilityStatus(s);

    if (repo.update(doc)) {
        logActivity("UPDATE_DOCTOR", "ID=" + std::to_string(id));
        ConsoleUI::printSuccess("Doctor record updated.");
    }
}

void HospitalApp::deleteDoctor() {
    ConsoleUI::printSectionHeader("DELETE DOCTOR");
    viewAllDoctors();
    int id = Utils::readInt("\n  Enter Doctor ID to delete (0 to cancel): ", 0, 1000000);
    if (id == 0) return;

    DoctorRepository repo(&db_);
    Doctor doc;
    if (!repo.findById(id, doc)) {
        throw NotFoundException("Doctor ID " + std::to_string(id) + " not found.");
    }
    ConsoleUI::printDoctorDetails(doc);
    if (!Utils::confirmAction("  Confirm permanent deletion of this doctor?")) {
        ConsoleUI::printInfo("Deletion cancelled.");
        return;
    }

    if (repo.remove(id)) {
        logActivity("DELETE_DOCTOR", "Deleted ID=" + std::to_string(id));
        ConsoleUI::printSuccess("Doctor deleted.");
    }
}

void HospitalApp::sortDoctorsByFeeDemo() {
    ConsoleUI::printSectionHeader("SORT DOCTORS BY FEE (Selection Sort + Recursion)");
    DoctorRepository repo(&db_);
    DynamicArray<Doctor> docs = repo.getAll();
    AlgorithmStats stats{};
    Algorithms::selectionSortDoctorsByFee(docs, true, &stats);
    double totalFees = Algorithms::sumDoctorFeesRecursive(docs, 0);

    ConsoleUI::printInfo("Selection Sort completed: " + std::to_string(stats.comparisons) +
                         " comparisons, " + std::to_string(stats.swaps) + " swaps.");
    ConsoleUI::printDoctorsTable(docs);
    std::cout << std::fixed << std::setprecision(2);
    ConsoleUI::printInfo("Recursive sum of all doctors' consultation fees: $" + std::to_string(totalFees));
}

// ============================================================================
// 3. Appointments & Waiting Queue
// ============================================================================
void HospitalApp::appointmentMenu() {
    while (true) {
        Utils::clearScreen();
        ConsoleUI::printSectionHeader("APPOINTMENT MANAGEMENT & FIFO WAITING QUEUE");
        std::cout << "  1. Book New Appointment\n"
                  << "  2. View All Appointments\n"
                  << "  3. View Waiting Queue (FIFO Queue)\n"
                  << "  4. Call Next Patient from Waiting Queue (Dequeue -> IN_PROGRESS)\n"
                  << "  5. Update / Complete Appointment\n"
                  << "  6. Cancel Appointment (with Confirmation)\n"
                  << "  0. Back to Main Menu\n";
        int ch = Utils::readInt("\n  Choice: ", 0, 6);
        if (ch == 0) return;

        try {
            switch (ch) {
                case 1: bookAppointment(); break;
                case 2: viewAllAppointments(); break;
                case 3: viewWaitingQueue(); break;
                case 4: callNextWaitingPatient(); break;
                case 5: updateAppointment(); break;
                case 6: cancelAppointment(); break;
            }
        } catch (const HospitalException& ex) {
            ConsoleUI::printError(ex.what());
        }
        Utils::pauseScreen();
    }
}

void HospitalApp::bookAppointment() {
    ConsoleUI::printSectionHeader("BOOK NEW APPOINTMENT");
    viewAllPatients();
    int patId = Utils::readInt("\n  Enter Patient ID: ", 1, 1000000);
    PatientRepository patRepo(&db_);
    Patient pat;
    if (!patRepo.findById(patId, pat)) {
        throw NotFoundException("Patient ID not found.");
    }

    viewAllDoctors();
    int docId = Utils::readInt("\n  Enter Doctor ID: ", 1, 1000000);
    DoctorRepository docRepo(&db_);
    Doctor doc;
    if (!docRepo.findById(docId, doc)) {
        throw NotFoundException("Doctor ID not found.");
    }

    std::string date = Utils::readLine("  Appointment Date (YYYY-MM-DD) [" + Utils::currentDate() + "]: ");
    if (date.empty()) date = Utils::currentDate();
    if (!Utils::isValidDate(date)) throw ValidationException("Invalid date format (expected YYYY-MM-DD).");

    std::string time = Utils::readNonEmptyLine("  Appointment Time (HH:MM, 24-hour e.g. 14:30): ");
    if (!Utils::isValidTime(time)) throw ValidationException("Invalid time format (expected HH:MM).");
    if (time.size() == 5) time += ":00";

    std::string reason = Utils::readNonEmptyLine("  Reason for Visit: ");
    bool addToQueue = Utils::confirmAction("  Add directly to live Waiting Queue (status = WAITING)?");

    AppointmentRepository apptRepo(&db_);
    Appointment appt;
    appt.appointmentCode = apptRepo.generateNextCode();
    appt.patientId = patId;
    appt.patientName = pat.getFullName();
    appt.doctorId = docId;
    appt.doctorName = doc.getFullName();
    appt.appointmentDate = date;
    appt.appointmentTime = time;
    appt.status = addToQueue ? "WAITING" : "SCHEDULED";
    appt.reason = reason;
    appt.queuePosition = addToQueue ? apptRepo.getNextQueuePosition() : 0;

    int newId = apptRepo.create(appt);
    if (addToQueue) {
        waitingQueue_.enqueue(appt);
    }
    logActivity("BOOK_APPT", appt.appointmentCode + " for " + pat.getFullName());
    ConsoleUI::printSuccess("Appointment booked! ID=" + std::to_string(newId) +
                            " Code=" + appt.appointmentCode + " Status=" + appt.status);
}

void HospitalApp::viewAllAppointments() {
    ConsoleUI::printSectionHeader("ALL APPOINTMENTS");
    AppointmentRepository repo(&db_);
    ConsoleUI::printAppointmentsTable(repo.getAll());
}

void HospitalApp::viewWaitingQueue() {
    ConsoleUI::printSectionHeader("APPOINTMENT WAITING QUEUE (FIFO)");
    Appointment next;
    if (waitingQueue_.peek(next)) {
        ConsoleUI::printInfo("Next in queue: [" + next.appointmentCode + "] " +
                             next.patientName + " -> " + next.doctorName +
                             " (" + next.reason + ")");
    }
    ConsoleUI::printAppointmentsTable(waitingQueue_.toDynamicArray());
}

void HospitalApp::callNextWaitingPatient() {
    ConsoleUI::printSectionHeader("CALL NEXT PATIENT FROM QUEUE");
    Appointment next;
    if (!waitingQueue_.dequeue(next)) {
        ConsoleUI::printWarning("Waiting queue is currently empty.");
        return;
    }

    AppointmentRepository repo(&db_);
    repo.updateStatus(next.appointmentId, "IN_PROGRESS", 0);
    logActivity("DEQUEUE_APPT", "Called " + next.appointmentCode + " (" + next.patientName + ")");
    ConsoleUI::printSuccess("Called next patient from FIFO queue:");
    std::cout << "    Code    : " << next.appointmentCode << "\n"
              << "    Patient : " << next.patientName << "\n"
              << "    Doctor  : " << next.doctorName << "\n"
              << "    Reason  : " << next.reason << "\n"
              << "    Status  : Updated to IN_PROGRESS in MySQL.\n";
}

void HospitalApp::updateAppointment() {
    ConsoleUI::printSectionHeader("UPDATE APPOINTMENT");
    viewAllAppointments();
    int id = Utils::readInt("\n  Enter Appointment ID to update (0 to cancel): ", 0, 1000000);
    if (id == 0) return;

    AppointmentRepository repo(&db_);
    Appointment appt;
    if (!repo.findById(id, appt)) {
        throw NotFoundException("Appointment ID not found.");
    }

    std::cout << "  Current Status: " << appt.status << "\n"
              << "  Allowed Statuses: WAITING, SCHEDULED, IN_PROGRESS, COMPLETED, CANCELLED\n";
    std::string s = Utils::readLine("  New Status [" + appt.status + "]: ");
    if (!s.empty()) {
        std::string u = Utils::toUpper(s);
        if (u != "WAITING" && u != "SCHEDULED" && u != "IN_PROGRESS" &&
            u != "COMPLETED" && u != "CANCELLED") {
            throw ValidationException("Invalid appointment status.");
        }
        appt.status = u;
        appt.queuePosition = (u == "WAITING") ? repo.getNextQueuePosition() : 0;
    }

    s = Utils::readLine("  New Date YYYY-MM-DD [" + appt.appointmentDate + "]: ");
    if (!s.empty()) {
        if (!Utils::isValidDate(s)) throw ValidationException("Invalid date.");
        appt.appointmentDate = s;
    }

    s = Utils::readLine("  New Time HH:MM:SS [" + appt.appointmentTime + "]: ");
    if (!s.empty()) {
        if (!Utils::isValidTime(s)) throw ValidationException("Invalid time.");
        if (s.size() == 5) s += ":00";
        appt.appointmentTime = s;
    }

    s = Utils::readLine("  New Reason [" + appt.reason + "]: ");
    if (!s.empty()) appt.reason = s;

    if (repo.updateDetails(appt)) {
        syncInMemoryDSA();
        logActivity("UPDATE_APPT", appt.appointmentCode + " -> " + appt.status);
        ConsoleUI::printSuccess("Appointment updated.");
    }
}

void HospitalApp::cancelAppointment() {
    ConsoleUI::printSectionHeader("CANCEL APPOINTMENT");
    viewAllAppointments();
    int id = Utils::readInt("\n  Enter Appointment ID to cancel (0 to go back): ", 0, 1000000);
    if (id == 0) return;

    AppointmentRepository repo(&db_);
    Appointment appt;
    if (!repo.findById(id, appt)) {
        throw NotFoundException("Appointment ID not found.");
    }

    if (!Utils::confirmAction("  Confirm cancellation of appointment " + appt.appointmentCode +
                              " for " + appt.patientName + "?")) {
        ConsoleUI::printInfo("Cancellation aborted.");
        return;
    }

    if (repo.cancel(id)) {
        waitingQueue_.removeById(id);
        logActivity("CANCEL_APPT", appt.appointmentCode);
        ConsoleUI::printSuccess("Appointment marked as CANCELLED.");
    }
}

// ============================================================================
// 4. Medical Records
// ============================================================================
void HospitalApp::medicalRecordMenu() {
    while (true) {
        Utils::clearScreen();
        ConsoleUI::printSectionHeader("MEDICAL RECORDS MANAGEMENT");
        std::cout << "  1. Add New Medical Record\n"
                  << "  2. View All Medical Records\n"
                  << "  3. View Medical History by Patient ID\n"
                  << "  4. Update Medical Record\n"
                  << "  5. Delete Medical Record (with Confirmation)\n"
                  << "  0. Back to Main Menu\n";
        int ch = Utils::readInt("\n  Choice: ", 0, 5);
        if (ch == 0) return;

        try {
            switch (ch) {
                case 1: addMedicalRecord(); break;
                case 2: viewAllMedicalRecords(); break;
                case 3: viewPatientMedicalHistory(); break;
                case 4: updateMedicalRecord(); break;
                case 5: deleteMedicalRecord(); break;
            }
        } catch (const HospitalException& ex) {
            ConsoleUI::printError(ex.what());
        }
        Utils::pauseScreen();
    }
}

void HospitalApp::addMedicalRecord() {
    ConsoleUI::printSectionHeader("ADD MEDICAL RECORD");
    viewAllPatients();
    int patId = Utils::readInt("\n  Enter Patient ID: ", 1, 1000000);
    PatientRepository patRepo(&db_);
    Patient p;
    if (!patRepo.findById(patId, p)) throw NotFoundException("Patient not found.");

    viewAllDoctors();
    int docId = Utils::readInt("\n  Enter Doctor ID: ", 1, 1000000);
    DoctorRepository docRepo(&db_);
    Doctor d;
    if (!docRepo.findById(docId, d)) throw NotFoundException("Doctor not found.");

    int apptId = Utils::readInt("  Related Appointment ID (0 if none): ", 0, 1000000);
    std::string visitDate = Utils::readLine("  Visit Date YYYY-MM-DD [" + Utils::currentDate() + "]: ");
    if (visitDate.empty()) visitDate = Utils::currentDate();
    if (!Utils::isValidDate(visitDate)) throw ValidationException("Invalid visit date.");

    std::string diagnosis = Utils::readNonEmptyLine("  Diagnosis: ");
    std::string prescription = Utils::readNonEmptyLine("  Prescription: ");
    std::string notes = Utils::readLine("  Clinical Notes (optional): ");
    std::string followUp = Utils::readLine("  Follow-Up Date YYYY-MM-DD (optional): ");
    if (!followUp.empty() && !Utils::isValidDate(followUp)) {
        throw ValidationException("Invalid follow-up date format.");
    }

    MedicalRecord rec;
    rec.patientId = patId;
    rec.doctorId = docId;
    rec.appointmentId = apptId;
    rec.visitDate = visitDate;
    rec.diagnosis = diagnosis;
    rec.prescription = prescription;
    rec.notes = notes;
    rec.followUpDate = followUp;

    MedicalRecordRepository repo(&db_);
    int newId = repo.create(rec);
    logActivity("ADD_MEDREC", "Record ID=" + std::to_string(newId) + " for " + p.getFullName());
    ConsoleUI::printSuccess("Medical record saved with ID " + std::to_string(newId));
}

void HospitalApp::viewAllMedicalRecords() {
    ConsoleUI::printSectionHeader("ALL MEDICAL RECORDS");
    MedicalRecordRepository repo(&db_);
    ConsoleUI::printMedicalRecordsTable(repo.getAll());
}

void HospitalApp::viewPatientMedicalHistory() {
    ConsoleUI::printSectionHeader("PATIENT MEDICAL HISTORY");
    int patId = Utils::readInt("  Enter Patient ID: ", 1, 1000000);
    MedicalRecordRepository repo(&db_);
    ConsoleUI::printMedicalRecordsTable(repo.getByPatientId(patId));
}

void HospitalApp::updateMedicalRecord() {
    ConsoleUI::printSectionHeader("UPDATE MEDICAL RECORD");
    viewAllMedicalRecords();
    int id = Utils::readInt("\n  Enter Record ID to update (0 to cancel): ", 0, 1000000);
    if (id == 0) return;

    MedicalRecordRepository repo(&db_);
    MedicalRecord rec;
    if (!repo.findById(id, rec)) throw NotFoundException("Medical record not found.");

    std::cout << "  Leave blank to keep existing value.\n";
    std::string s = Utils::readLine("  Diagnosis [" + rec.diagnosis + "]: ");
    if (!s.empty()) rec.diagnosis = s;

    s = Utils::readLine("  Prescription [" + rec.prescription + "]: ");
    if (!s.empty()) rec.prescription = s;

    s = Utils::readLine("  Notes [" + rec.notes + "]: ");
    if (!s.empty()) rec.notes = s;

    s = Utils::readLine("  Follow-Up Date [" + rec.followUpDate + "]: ");
    if (!s.empty()) {
        if (!Utils::isValidDate(s)) throw ValidationException("Invalid follow-up date.");
        rec.followUpDate = s;
    }

    if (repo.update(rec)) {
        logActivity("UPDATE_MEDREC", "Record ID=" + std::to_string(id));
        ConsoleUI::printSuccess("Medical record updated.");
    }
}

void HospitalApp::deleteMedicalRecord() {
    ConsoleUI::printSectionHeader("DELETE MEDICAL RECORD");
    viewAllMedicalRecords();
    int id = Utils::readInt("\n  Enter Record ID to delete (0 to cancel): ", 0, 1000000);
    if (id == 0) return;

    MedicalRecordRepository repo(&db_);
    MedicalRecord rec;
    if (!repo.findById(id, rec)) throw NotFoundException("Medical record not found.");

    if (!Utils::confirmAction("  Confirm deletion of medical record #" + std::to_string(id) + "?")) {
        ConsoleUI::printInfo("Deletion cancelled.");
        return;
    }
    if (repo.remove(id)) {
        logActivity("DELETE_MEDREC", "Deleted Record ID=" + std::to_string(id));
        ConsoleUI::printSuccess("Medical record deleted.");
    }
}

// ============================================================================
// 5. Departments & Staff Users
// ============================================================================
void HospitalApp::departmentAndUserMenu() {
    while (true) {
        Utils::clearScreen();
        ConsoleUI::printSectionHeader("DEPARTMENTS & STAFF USERS");
        std::cout << "  1. View All Departments\n"
                  << "  2. Add New Department (ADMIN only)\n"
                  << "  3. View Staff Users (ADMIN only)\n"
                  << "  4. Create Staff User (ADMIN only)\n"
                  << "  0. Back to Main Menu\n";
        int ch = Utils::readInt("\n  Choice: ", 0, 4);
        if (ch == 0) return;

        try {
            DepartmentRepository deptRepo(&db_);
            UserRepository userRepo(&db_);
            if (ch == 1) {
                ConsoleUI::printDepartmentsTable(deptRepo.getAll());
            } else if (ch == 2) {
                if (currentUser_.role != "ADMIN") {
                    throw AuthenticationException("Only ADMIN users can create departments.");
                }
                Department d;
                d.name = Utils::readNonEmptyLine("  Department Name: ");
                d.location = Utils::readNonEmptyLine("  Location (e.g. Block B - Floor 2): ");
                d.headDoctorName = Utils::readLine("  Head Doctor Name (optional): ");
                d.phoneExt = Utils::readLine("  Phone Extension (optional): ");
                int newId = deptRepo.create(d);
                logActivity("ADD_DEPT", d.name);
                ConsoleUI::printSuccess("Department added with ID " + std::to_string(newId));
            } else if (ch == 3) {
                if (currentUser_.role != "ADMIN") {
                    throw AuthenticationException("Only ADMIN users can view staff accounts.");
                }
                ConsoleUI::printUsersTable(userRepo.getAllUsers());
            } else if (ch == 4) {
                if (currentUser_.role != "ADMIN") {
                    throw AuthenticationException("Only ADMIN users can create staff accounts.");
                }
                std::string uname = Utils::readNonEmptyLine("  Username: ");
                std::string pwd = Utils::readPassword("  Password: ");
                if (pwd.size() < 4) throw ValidationException("Password must be at least 4 characters.");
                std::string fullName = Utils::readNonEmptyLine("  Full Name: ");
                std::string role = Utils::toUpper(Utils::readNonEmptyLine("  Role (ADMIN/DOCTOR/RECEPTIONIST): "));
                if (role != "ADMIN" && role != "DOCTOR" && role != "RECEPTIONIST") {
                    throw ValidationException("Role must be ADMIN, DOCTOR, or RECEPTIONIST.");
                }
                userRepo.createUser(uname, pwd, fullName, role);
                logActivity("CREATE_USER", uname + " (" + role + ")");
                ConsoleUI::printSuccess("User '" + uname + "' created with SHA-256 hashed password.");
            }
        } catch (const HospitalException& ex) {
            ConsoleUI::printError(ex.what());
        }
        Utils::pauseScreen();
    }
}

// ============================================================================
// 6. Reports & DSA Live Explorer
// ============================================================================
void HospitalApp::reportsAndDsaMenu() {
    while (true) {
        Utils::clearScreen();
        ConsoleUI::printSectionHeader("REPORTS & DSA LIVE EXPLORER");
        std::cout << "  1. Live MySQL Reports (Department Workload & Blood Groups)\n"
                  << "  2. DSA Search Benchmark (Linear Search vs Binary Search)\n"
                  << "  3. DSA Sort Benchmark (Bubble Sort vs Selection Sort)\n"
                  << "  4. View Activity History Stack (LIFO) / Pop Latest Action\n"
                  << "  0. Back to Main Menu\n";
        int ch = Utils::readInt("\n  Choice: ", 0, 4);
        if (ch == 0) return;

        try {
            switch (ch) {
                case 1: showMysqlReports(); break;
                case 2: runSearchComparisonDemo(); break;
                case 3: runSortComparisonDemo(); break;
                case 4: viewActivityStack(); break;
            }
        } catch (const HospitalException& ex) {
            ConsoleUI::printError(ex.what());
        }
        Utils::pauseScreen();
    }
}

void HospitalApp::showMysqlReports() {
    ConsoleUI::printSectionHeader("LIVE MYSQL REPORTS");
    ReportRepository repo(&db_);
    std::cout << "\n  [1] Department Doctors & Appointments Summary:\n";
    ConsoleUI::printDepartmentReport(repo.getDepartmentReport());
    std::cout << "\n  [2] Patient Blood Group Distribution:\n";
    ConsoleUI::printBloodGroupReport(repo.getBloodGroupReport());
    logActivity("VIEW_REPORTS", "Generated MySQL aggregate reports");
}

void HospitalApp::runSearchComparisonDemo() {
    ConsoleUI::printSectionHeader("LINEAR SEARCH O(n) vs BINARY SEARCH O(log n)");
    DynamicArray<Patient> arr = patientList_.toDynamicArray();
    if (arr.empty()) {
        ConsoleUI::printWarning("No patients in list to search.");
        return;
    }
    ConsoleUI::printPatientsTable(arr);
    int targetId = Utils::readInt("\n  Enter Patient ID to benchmark: ", 1, 1000000);

    AlgorithmStats linStats{};
    int linIdx = Algorithms::linearSearchPatientById(arr, targetId, &linStats);

    DynamicArray<Patient> sortedArr = arr;
    Algorithms::selectionSortPatientsById(sortedArr);

    AlgorithmStats binIterStats{}, binRecStats{};
    int binIdx = Algorithms::binarySearchPatientById(sortedArr, targetId, &binIterStats);
    int binRecIdx = Algorithms::binarySearchPatientByIdRecursive(
        sortedArr, targetId, 0, sortedArr.size() - 1, &binRecStats);

    std::cout << "\n  Benchmark Results over N = " << arr.size() << " patients:\n"
              << "  - Linear Search (Unsorted)     : index=" << linIdx
              << ", comparisons=" << linStats.comparisons << "\n"
              << "  - Binary Search (Iterative)    : index=" << binIdx
              << ", comparisons=" << binIterStats.comparisons << "\n"
              << "  - Binary Search (Recursive)    : index=" << binRecIdx
              << ", comparisons=" << binRecStats.comparisons << "\n";
    if (binIdx >= 0) {
        ConsoleUI::printPatientDetails(sortedArr[binIdx]);
    } else {
        ConsoleUI::printWarning("Target ID was not found.");
    }
    logActivity("DSA_SEARCH_DEMO", "Target ID=" + std::to_string(targetId));
}

void HospitalApp::runSortComparisonDemo() {
    ConsoleUI::printSectionHeader("BUBBLE SORT vs SELECTION SORT BENCHMARK");
    DynamicArray<Patient> arrBubble = patientList_.toDynamicArray();
    DynamicArray<Patient> arrSelect = patientList_.toDynamicArray();
    if (arrBubble.empty()) {
        ConsoleUI::printWarning("No patients available to sort.");
        return;
    }

    AlgorithmStats bubbleStats{}, selectStats{};
    Algorithms::bubbleSortPatientsByAge(arrBubble, true, &bubbleStats);
    Algorithms::selectionSortPatientsById(arrSelect, &selectStats);

    std::cout << "  Sorting N = " << arrBubble.size() << " patient records:\n"
              << "  - Bubble Sort (by Age)        : comparisons=" << bubbleStats.comparisons
              << ", swaps=" << bubbleStats.swaps << "\n"
              << "  - Selection Sort (by ID)      : comparisons=" << selectStats.comparisons
              << ", swaps=" << selectStats.swaps << "\n";

    std::cout << "\n  Bubble-Sorted by Age:\n";
    ConsoleUI::printPatientsTable(arrBubble);
    logActivity("DSA_SORT_DEMO", "Benchmarked Bubble vs Selection Sort");
}

void HospitalApp::viewActivityStack() {
    ConsoleUI::printSectionHeader("SESSION ACTIVITY HISTORY (LIFO STACK)");
    ConsoleUI::printActivityHistory(activityStack_.toDynamicArray());
    if (!activityStack_.empty() && Utils::confirmAction("  Pop the most recent entry from the stack?")) {
        ActivityEntry popped;
        if (activityStack_.pop(popped)) {
            ConsoleUI::printSuccess("Popped top action: [" + popped.timestamp + "] " +
                                    popped.action + " - " + popped.details);
        }
    }
}

// ============================================================================
// 7. Backup & File Handling
// ============================================================================
void HospitalApp::backupMenu() {
    BackupManager backup(&db_, "backups");
    while (true) {
        Utils::clearScreen();
        ConsoleUI::printSectionHeader("FILE HANDLING & BACKUPS");
        std::cout << "  1. Export Full CSV Backup\n"
                  << "  2. Export Full SQL Backup\n"
                  << "  3. List & Preview Backup Files\n"
                  << "  4. Restore Database from SQL Backup File (ADMIN only)\n"
                  << "  0. Back to Main Menu\n";
        int ch = Utils::readInt("\n  Choice: ", 0, 4);
        if (ch == 0) return;

        try {
            if (ch == 1) {
                std::string path = backup.exportCsvBackup();
                logActivity("BACKUP_CSV", path);
                ConsoleUI::printSuccess("CSV backup exported to: " + path);
            } else if (ch == 2) {
                std::string path = backup.exportSqlBackup();
                logActivity("BACKUP_SQL", path);
                ConsoleUI::printSuccess("SQL backup exported to: " + path);
            } else if (ch == 3) {
                DynamicArray<std::string> files = backup.listBackupFiles();
                if (files.empty()) {
                    ConsoleUI::printWarning("No backup files found in backups/.");
                } else {
                    std::cout << "\n  Available backup files:\n";
                    for (int i = 0; i < files.size(); ++i) {
                        std::cout << "    " << (i + 1) << ". " << files[i] << "\n";
                    }
                    int idx = Utils::readInt("  Select file number to preview (0 to skip): ", 0, files.size());
                    if (idx > 0) {
                        std::cout << "\n" << backup.readBackupPreview(files[idx - 1], 35) << "\n";
                    }
                }
            } else if (ch == 4) {
                if (currentUser_.role != "ADMIN") {
                    throw AuthenticationException("Only ADMIN users can restore database backups.");
                }
                DynamicArray<std::string> files = backup.listBackupFiles();
                if (files.empty()) {
                    ConsoleUI::printWarning("No backup files available in backups/.");
                } else {
                    for (int i = 0; i < files.size(); ++i) {
                        std::cout << "    " << (i + 1) << ". " << files[i] << "\n";
                    }
                    int idx = Utils::readInt("  Select SQL backup file number to restore (0 to cancel): ", 0, files.size());
                    if (idx > 0) {
                        const std::string& chosen = files[idx - 1];
                        if (chosen.size() < 4 || chosen.substr(chosen.size() - 4) != ".sql") {
                            throw ValidationException("Please select a .sql backup file for restoration.");
                        }
                        if (Utils::confirmAction("  WARNING: This overwrites current hospital data. Continue?")) {
                            int count = backup.restoreSqlBackup(chosen);
                            syncInMemoryDSA();
                            logActivity("RESTORE_SQL", chosen);
                            ConsoleUI::printSuccess("Restored backup (" + std::to_string(count) + " SQL statements executed).");
                        }
                    }
                }
            }
        } catch (const HospitalException& ex) {
            ConsoleUI::printError(ex.what());
        }
        Utils::pauseScreen();
    }
}

// ============================================================================
// 8. Database Settings
// ============================================================================
void HospitalApp::databaseSettingsMenu() {
    Utils::clearScreen();
    ConsoleUI::printSectionHeader("DATABASE CONNECTIVITY & SETTINGS");
    const DbConfig& cfg = db_.getConfig();
    std::cout << "  Current Config (" << configPath_ << "):\n"
              << "    Host     : " << cfg.host << "\n"
              << "    Port     : " << cfg.port << "\n"
              << "    User     : " << cfg.user << "\n"
              << "    Database : " << cfg.database << "\n"
              << "    Status   : " << (db_.ping() ? "CONNECTED (Ping OK)" : "DISCONNECTED") << "\n"
              << "    Server   : " << db_.getServerInfo() << "\n\n";

    if (Utils::confirmAction("  Do you want to update & reconnect database settings?")) {
        DbConfig updated = cfg;
        updated.host = Utils::readNonEmptyLine("  New Host [" + cfg.host + "]: ");
        updated.port = static_cast<unsigned int>(Utils::readInt("  New Port: ", 1, 65535));
        updated.user = Utils::readNonEmptyLine("  New User: ");
        updated.password = Utils::readPassword("  New Password: ");
        updated.database = Utils::readNonEmptyLine("  New Database [" + cfg.database + "]: ");
        db_.setConfig(updated);
        try {
            db_.connect();
            updated.saveToFile(configPath_);
            syncInMemoryDSA();
            ConsoleUI::printSuccess("Reconnected and saved config to " + configPath_);
        } catch (const DatabaseException& ex) {
            ConsoleUI::printError(ex.what());
        }
    }
    Utils::pauseScreen();
}

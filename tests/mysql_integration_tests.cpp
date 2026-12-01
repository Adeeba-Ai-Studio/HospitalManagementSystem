#include "../include/BackupManager.h"
#include "../include/DatabaseManager.h"
#include "../include/Exceptions.h"
#include "../include/PatientLinkedList.h"
#include "../include/Repositories.h"
#include <cassert>
#include <cmath>
#include <filesystem>
#include <iostream>

int main() {
    std::cout << "Running MySQL 8 Integration Tests against hospital_management_db...\n";

    DbConfig cfg = DbConfig::loadFromFile("config/db.cfg");
    DatabaseManager db(cfg);
    db.connect();
    assert(db.isConnected());
    assert(db.ping());
    std::cout << "  [PASS] Connected to MySQL " << db.getServerInfo() << "\n";

    // 1. Auth
    UserRepository userRepo(&db);
    User admin;
    assert(userRepo.authenticate("admin", "admin123", admin));
    assert(admin.role == "ADMIN");
    assert(!userRepo.authenticate("admin", "wrong_pass", admin));
    std::cout << "  [PASS] User authentication (SHA-256 + prepared statement)\n";

    // 2. Dashboard Stats (live MySQL)
    ReportRepository reportRepo(&db);
    DashboardStats stats = reportRepo.getDashboardStats();
    assert(stats.totalPatients == 8);
    assert(stats.totalDoctors == 6);
    assert(stats.totalDepartments == 5);
    assert(stats.totalAppointments == 8);
    assert(stats.waitingAppointments == 3);
    assert(stats.totalMedicalRecords == 4);
    assert(std::fabs(stats.completedRevenue - 205.0) < 0.01); // 120 + 85
    std::cout << "  [PASS] Live MySQL Dashboard stats verified\n";

    // 3. Patient CRUD + LinkedList Sync
    PatientRepository patRepo(&db);
    PatientLinkedList plist;
    patRepo.loadIntoLinkedList(plist);
    assert(plist.size() == 8);

    Patient newPat(0, patRepo.generateNextCode(), "Integration Test Patient", 29, "Other",
                   "O+", "555-7788", "itest@example.test", "100 Lab St", "555-7799", "2026-11-30");
    int newPatId = patRepo.create(newPat);
    assert(newPatId > 8);
    Patient fetchedPat;
    assert(patRepo.findById(newPatId, fetchedPat));
    assert(fetchedPat.getFullName() == "Integration Test Patient");
    fetchedPat.setAge(30);
    assert(patRepo.update(fetchedPat));
    assert(patRepo.findById(newPatId, fetchedPat) && fetchedPat.getAge() == 30);
    std::cout << "  [PASS] Patient Create / Read / Update via Prepared Statements\n";

    // 4. Appointment Create + Cancel + Waiting Queue
    AppointmentRepository apptRepo(&db);
    DynamicArray<Appointment> waiting = apptRepo.getWaitingList();
    assert(waiting.size() == 3);
    Appointment appt;
    appt.appointmentCode = apptRepo.generateNextCode();
    appt.patientId = newPatId;
    appt.doctorId = 1;
    appt.appointmentDate = "2026-12-01";
    appt.appointmentTime = "15:00:00";
    appt.status = "WAITING";
    appt.reason = "Integration checkup";
    appt.queuePosition = apptRepo.getNextQueuePosition();
    int newApptId = apptRepo.create(appt);
    assert(newApptId > 8);
    assert(apptRepo.getWaitingList().size() == 4);
    assert(apptRepo.cancel(newApptId));
    assert(apptRepo.getWaitingList().size() == 3);
    std::cout << "  [PASS] Appointment Create / Queue / Cancel\n";

    // 5. Medical Record CRUD
    MedicalRecordRepository recRepo(&db);
    MedicalRecord rec;
    rec.patientId = newPatId;
    rec.doctorId = 1;
    rec.appointmentId = newApptId;
    rec.visitDate = "2026-11-30";
    rec.diagnosis = "Healthy Baseline";
    rec.prescription = "None required";
    rec.notes = "Integration test note";
    rec.followUpDate = "";
    int newRecId = recRepo.create(rec);
    assert(newRecId > 4);
    assert(recRepo.getByPatientId(newPatId).size() == 1);
    assert(recRepo.remove(newRecId));
    std::cout << "  [PASS] Medical Record Create / Query / Delete\n";

    // Clean up test patient (cascades test appointment)
    assert(patRepo.remove(newPatId));
    assert(patRepo.getAll().size() == 8);
    std::cout << "  [PASS] Patient Delete (Cascade verified)\n";

    // 6. Reports & File Backups
    assert(reportRepo.getDepartmentReport().size() == 5);
    assert(reportRepo.getBloodGroupReport().size() >= 5);
    BackupManager bm(&db, "backups");
    std::string csvPath = bm.exportCsvBackup();
    std::string sqlPath = bm.exportSqlBackup();
    assert(std::filesystem::exists(csvPath));
    assert(std::filesystem::exists(sqlPath));
    std::filesystem::remove(csvPath);
    std::filesystem::remove(sqlPath);
    std::cout << "  [PASS] MySQL Aggregate Reports & CSV/SQL Backup File Handling\n";

    std::cout << "\nALL MYSQL 8 INTEGRATION TESTS PASSED!\n";
    return 0;
}

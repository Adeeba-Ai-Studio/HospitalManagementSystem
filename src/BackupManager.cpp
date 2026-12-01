#include "BackupManager.h"
#include "Exceptions.h"
#include "Repositories.h"
#include "Utils.h"
#include <filesystem>
#include <fstream>
#include <sstream>

namespace fs = std::filesystem;

BackupManager::BackupManager(DatabaseManager* db, const std::string& backupDir)
    : db_(db), backupDir_(backupDir) {}

void BackupManager::ensureBackupDir() const {
    std::error_code ec;
    fs::create_directories(backupDir_, ec);
    if (ec) {
        throw HospitalException("Failed to create backup directory '" + backupDir_ + "': " + ec.message());
    }
}

std::string BackupManager::exportCsvBackup() {
    ensureBackupDir();
    std::string filePath = backupDir_ + "/hms_backup_" + Utils::fileTimestamp() + ".csv";
    std::ofstream out(filePath);
    if (!out.is_open()) {
        throw HospitalException("Cannot open file for writing: " + filePath);
    }

    DepartmentRepository deptRepo(db_);
    DoctorRepository docRepo(db_);
    PatientRepository patRepo(db_);
    AppointmentRepository apptRepo(db_);
    MedicalRecordRepository recRepo(db_);

    out << "# HOSPITAL MANAGEMENT SYSTEM CSV BACKUP\n";
    out << "# Generated: " << Utils::currentTimestamp() << "\n\n";

    // Departments
    out << "[DEPARTMENTS]\n";
    out << "department_id,name,location,head_doctor_name,phone_ext\n";
    auto depts = deptRepo.getAll();
    for (int i = 0; i < depts.size(); ++i) {
        out << depts[i].departmentId << ","
            << Utils::escapeCsv(depts[i].name) << ","
            << Utils::escapeCsv(depts[i].location) << ","
            << Utils::escapeCsv(depts[i].headDoctorName) << ","
            << Utils::escapeCsv(depts[i].phoneExt) << "\n";
    }

    // Doctors
    out << "\n[DOCTORS]\n";
    out << "doctor_id,doctor_code,full_name,specialization,department_id,phone,email,consultation_fee,availability_status\n";
    auto docs = docRepo.getAll();
    for (int i = 0; i < docs.size(); ++i) {
        out << docs[i].getId() << ","
            << Utils::escapeCsv(docs[i].getDoctorCode()) << ","
            << Utils::escapeCsv(docs[i].getFullName()) << ","
            << Utils::escapeCsv(docs[i].getSpecialization()) << ","
            << docs[i].getDepartmentId() << ","
            << Utils::escapeCsv(docs[i].getPhone()) << ","
            << Utils::escapeCsv(docs[i].getEmail()) << ","
            << docs[i].getConsultationFee() << ","
            << Utils::escapeCsv(docs[i].getAvailabilityStatus()) << "\n";
    }

    // Patients
    out << "\n[PATIENTS]\n";
    out << "patient_id,patient_code,full_name,age,gender,blood_group,phone,email,address,emergency_contact,registration_date\n";
    auto pats = patRepo.getAll();
    for (int i = 0; i < pats.size(); ++i) {
        out << pats[i].getId() << ","
            << Utils::escapeCsv(pats[i].getPatientCode()) << ","
            << Utils::escapeCsv(pats[i].getFullName()) << ","
            << pats[i].getAge() << ","
            << Utils::escapeCsv(pats[i].getGender()) << ","
            << Utils::escapeCsv(pats[i].getBloodGroup()) << ","
            << Utils::escapeCsv(pats[i].getPhone()) << ","
            << Utils::escapeCsv(pats[i].getEmail()) << ","
            << Utils::escapeCsv(pats[i].getAddress()) << ","
            << Utils::escapeCsv(pats[i].getEmergencyContact()) << ","
            << Utils::escapeCsv(pats[i].getRegistrationDate()) << "\n";
    }

    // Appointments
    out << "\n[APPOINTMENTS]\n";
    out << "appointment_id,appointment_code,patient_id,doctor_id,appointment_date,appointment_time,status,reason,queue_position\n";
    auto appts = apptRepo.getAll();
    for (int i = 0; i < appts.size(); ++i) {
        out << appts[i].appointmentId << ","
            << Utils::escapeCsv(appts[i].appointmentCode) << ","
            << appts[i].patientId << ","
            << appts[i].doctorId << ","
            << Utils::escapeCsv(appts[i].appointmentDate) << ","
            << Utils::escapeCsv(appts[i].appointmentTime) << ","
            << Utils::escapeCsv(appts[i].status) << ","
            << Utils::escapeCsv(appts[i].reason) << ","
            << appts[i].queuePosition << "\n";
    }

    // Medical Records
    out << "\n[MEDICAL_RECORDS]\n";
    out << "record_id,patient_id,doctor_id,appointment_id,visit_date,diagnosis,prescription,notes,follow_up_date\n";
    auto recs = recRepo.getAll();
    for (int i = 0; i < recs.size(); ++i) {
        out << recs[i].recordId << ","
            << recs[i].patientId << ","
            << recs[i].doctorId << ","
            << recs[i].appointmentId << ","
            << Utils::escapeCsv(recs[i].visitDate) << ","
            << Utils::escapeCsv(recs[i].diagnosis) << ","
            << Utils::escapeCsv(recs[i].prescription) << ","
            << Utils::escapeCsv(recs[i].notes) << ","
            << Utils::escapeCsv(recs[i].followUpDate) << "\n";
    }

    out.close();
    return filePath;
}

std::string BackupManager::exportSqlBackup() {
    ensureBackupDir();
    std::string filePath = backupDir_ + "/hms_backup_" + Utils::fileTimestamp() + ".sql";
    std::ofstream out(filePath);
    if (!out.is_open()) {
        throw HospitalException("Cannot open SQL backup file for writing: " + filePath);
    }

    DepartmentRepository deptRepo(db_);
    DoctorRepository docRepo(db_);
    PatientRepository patRepo(db_);
    AppointmentRepository apptRepo(db_);
    MedicalRecordRepository recRepo(db_);

    out << "-- Hospital Management System SQL Backup\n";
    out << "-- Generated: " << Utils::currentTimestamp() << "\n\n";
    out << "SET FOREIGN_KEY_CHECKS = 0;\n";
    out << "DELETE FROM medical_records;\n";
    out << "DELETE FROM appointments;\n";
    out << "DELETE FROM patients;\n";
    out << "DELETE FROM doctors;\n";
    out << "DELETE FROM departments;\n\n";

    auto depts = deptRepo.getAll();
    for (int i = 0; i < depts.size(); ++i) {
        out << "INSERT INTO departments (department_id, name, location, head_doctor_name, phone_ext) VALUES ("
            << depts[i].departmentId << ", '"
            << Utils::escapeSql(depts[i].name) << "', '"
            << Utils::escapeSql(depts[i].location) << "', "
            << (depts[i].headDoctorName.empty() ? "NULL" : "'" + Utils::escapeSql(depts[i].headDoctorName) + "'") << ", "
            << (depts[i].phoneExt.empty() ? "NULL" : "'" + Utils::escapeSql(depts[i].phoneExt) + "'") << ");\n";
    }
    out << "\n";

    auto docs = docRepo.getAll();
    for (int i = 0; i < docs.size(); ++i) {
        out << "INSERT INTO doctors (doctor_id, doctor_code, full_name, specialization, department_id, phone, email, consultation_fee, availability_status) VALUES ("
            << docs[i].getId() << ", '"
            << Utils::escapeSql(docs[i].getDoctorCode()) << "', '"
            << Utils::escapeSql(docs[i].getFullName()) << "', '"
            << Utils::escapeSql(docs[i].getSpecialization()) << "', "
            << docs[i].getDepartmentId() << ", '"
            << Utils::escapeSql(docs[i].getPhone()) << "', '"
            << Utils::escapeSql(docs[i].getEmail()) << "', "
            << docs[i].getConsultationFee() << ", '"
            << Utils::escapeSql(docs[i].getAvailabilityStatus()) << "');\n";
    }
    out << "\n";

    auto pats = patRepo.getAll();
    for (int i = 0; i < pats.size(); ++i) {
        out << "INSERT INTO patients (patient_id, patient_code, full_name, age, gender, blood_group, phone, email, address, emergency_contact, registration_date) VALUES ("
            << pats[i].getId() << ", '"
            << Utils::escapeSql(pats[i].getPatientCode()) << "', '"
            << Utils::escapeSql(pats[i].getFullName()) << "', "
            << pats[i].getAge() << ", '"
            << Utils::escapeSql(pats[i].getGender()) << "', '"
            << Utils::escapeSql(pats[i].getBloodGroup()) << "', '"
            << Utils::escapeSql(pats[i].getPhone()) << "', "
            << (pats[i].getEmail().empty() ? "NULL" : "'" + Utils::escapeSql(pats[i].getEmail()) + "'") << ", '"
            << Utils::escapeSql(pats[i].getAddress()) << "', '"
            << Utils::escapeSql(pats[i].getEmergencyContact()) << "', '"
            << Utils::escapeSql(pats[i].getRegistrationDate()) << "');\n";
    }
    out << "\n";

    auto appts = apptRepo.getAll();
    for (int i = 0; i < appts.size(); ++i) {
        out << "INSERT INTO appointments (appointment_id, appointment_code, patient_id, doctor_id, appointment_date, appointment_time, status, reason, queue_position) VALUES ("
            << appts[i].appointmentId << ", '"
            << Utils::escapeSql(appts[i].appointmentCode) << "', "
            << appts[i].patientId << ", "
            << appts[i].doctorId << ", '"
            << Utils::escapeSql(appts[i].appointmentDate) << "', '"
            << Utils::escapeSql(appts[i].appointmentTime) << "', '"
            << Utils::escapeSql(appts[i].status) << "', '"
            << Utils::escapeSql(appts[i].reason) << "', "
            << appts[i].queuePosition << ");\n";
    }
    out << "\n";

    auto recs = recRepo.getAll();
    for (int i = 0; i < recs.size(); ++i) {
        out << "INSERT INTO medical_records (record_id, patient_id, doctor_id, appointment_id, visit_date, diagnosis, prescription, notes, follow_up_date) VALUES ("
            << recs[i].recordId << ", "
            << recs[i].patientId << ", "
            << recs[i].doctorId << ", "
            << (recs[i].appointmentId > 0 ? std::to_string(recs[i].appointmentId) : "NULL") << ", '"
            << Utils::escapeSql(recs[i].visitDate) << "', '"
            << Utils::escapeSql(recs[i].diagnosis) << "', '"
            << Utils::escapeSql(recs[i].prescription) << "', "
            << (recs[i].notes.empty() ? "NULL" : "'" + Utils::escapeSql(recs[i].notes) + "'") << ", "
            << (recs[i].followUpDate.empty() ? "NULL" : "'" + Utils::escapeSql(recs[i].followUpDate) + "'") << ");\n";
    }

    out << "\nSET FOREIGN_KEY_CHECKS = 1;\n";
    out.close();
    return filePath;
}

DynamicArray<std::string> BackupManager::listBackupFiles() const {
    DynamicArray<std::string> files;
    std::error_code ec;
    if (!fs::exists(backupDir_, ec)) return files;

    for (const auto& entry : fs::directory_iterator(backupDir_, ec)) {
        if (entry.is_regular_file()) {
            files.pushBack(entry.path().string());
        }
    }
    return files;
}

std::string BackupManager::readBackupPreview(const std::string& filePath, int maxLines) const {
    std::ifstream in(filePath);
    if (!in.is_open()) {
        throw HospitalException("Cannot open backup file: " + filePath);
    }
    std::ostringstream oss;
    std::string line;
    int count = 0;
    while (count < maxLines && std::getline(in, line)) {
        oss << line << "\n";
        ++count;
    }
    if (std::getline(in, line)) {
        oss << "... (truncated preview; more lines in file) ...\n";
    }
    return oss.str();
}

int BackupManager::restoreSqlBackup(const std::string& filePath) {
    std::ifstream in(filePath);
    if (!in.is_open()) {
        throw HospitalException("Cannot open SQL backup file: " + filePath);
    }

    int executedCount = 0;
    std::string line;
    std::string statement;
    while (std::getline(in, line)) {
        std::string trimmed = Utils::trim(line);
        if (trimmed.empty() || trimmed.rfind("--", 0) == 0) continue;
        statement += trimmed + " ";
        if (!trimmed.empty() && trimmed.back() == ';') {
            db_->executeRaw(statement);
            statement.clear();
            ++executedCount;
        }
    }
    return executedCount;
}

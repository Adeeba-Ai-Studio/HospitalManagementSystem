#include "Repositories.h"
#include "Exceptions.h"
#include "Sha256.h"
#include "Utils.h"
#include <iomanip>
#include <sstream>

// ============================================================================
// Helper to format sequential codes like PAT-1009
// ============================================================================
static std::string formatNextCode(const std::string& prefix, int nextNum) {
    std::ostringstream oss;
    oss << prefix << "-" << std::setw(4) << std::setfill('0') << nextNum;
    return oss.str();
}

// ============================================================================
// UserRepository
// ============================================================================
UserRepository::UserRepository(DatabaseManager* db) : db_(db) {}

bool UserRepository::authenticate(const std::string& username, const std::string& password, User& outUser) {
    std::string hash = Sha256::hash(password);
    auto stmt = db_->prepare(
        "SELECT user_id, username, password_hash, full_name, role, is_active "
        "FROM users WHERE username = ? AND password_hash = ? AND is_active = 1 LIMIT 1"
    );
    stmt->bindString(username);
    stmt->bindString(hash);
    stmt->executeQuery();

    if (!stmt->fetchNext()) {
        return false;
    }
    outUser.userId = stmt->getInt(0);
    outUser.username = stmt->getString(1);
    outUser.passwordHash = stmt->getString(2);
    outUser.fullName = stmt->getString(3);
    outUser.role = stmt->getString(4);
    outUser.isActive = (stmt->getInt(5) != 0);
    return true;
}

bool UserRepository::createUser(const std::string& username, const std::string& password,
                                const std::string& fullName, const std::string& role) {
    std::string hash = Sha256::hash(password);
    auto stmt = db_->prepare(
        "INSERT INTO users (username, password_hash, full_name, role, is_active) "
        "VALUES (?, ?, ?, ?, 1)"
    );
    stmt->bindString(username);
    stmt->bindString(hash);
    stmt->bindString(fullName);
    stmt->bindString(Utils::toUpper(role));
    return stmt->executeUpdate() > 0;
}

DynamicArray<User> UserRepository::getAllUsers() {
    DynamicArray<User> users;
    auto stmt = db_->prepare(
        "SELECT user_id, username, full_name, role, is_active FROM users ORDER BY user_id ASC"
    );
    stmt->executeQuery();
    while (stmt->fetchNext()) {
        User u;
        u.userId = stmt->getInt(0);
        u.username = stmt->getString(1);
        u.fullName = stmt->getString(2);
        u.role = stmt->getString(3);
        u.isActive = (stmt->getInt(4) != 0);
        users.pushBack(u);
    }
    return users;
}

// ============================================================================
// DepartmentRepository
// ============================================================================
DepartmentRepository::DepartmentRepository(DatabaseManager* db) : db_(db) {}

DynamicArray<Department> DepartmentRepository::getAll() {
    DynamicArray<Department> list;
    auto stmt = db_->prepare(
        "SELECT department_id, name, location, IFNULL(head_doctor_name, ''), IFNULL(phone_ext, '') "
        "FROM departments ORDER BY department_id ASC"
    );
    stmt->executeQuery();
    while (stmt->fetchNext()) {
        Department d;
        d.departmentId = stmt->getInt(0);
        d.name = stmt->getString(1);
        d.location = stmt->getString(2);
        d.headDoctorName = stmt->getString(3);
        d.phoneExt = stmt->getString(4);
        list.pushBack(d);
    }
    return list;
}

bool DepartmentRepository::findById(int departmentId, Department& outDept) {
    auto stmt = db_->prepare(
        "SELECT department_id, name, location, IFNULL(head_doctor_name, ''), IFNULL(phone_ext, '') "
        "FROM departments WHERE department_id = ? LIMIT 1"
    );
    stmt->bindInt(departmentId);
    stmt->executeQuery();
    if (!stmt->fetchNext()) return false;
    outDept.departmentId = stmt->getInt(0);
    outDept.name = stmt->getString(1);
    outDept.location = stmt->getString(2);
    outDept.headDoctorName = stmt->getString(3);
    outDept.phoneExt = stmt->getString(4);
    return true;
}

int DepartmentRepository::create(const Department& dept) {
    auto stmt = db_->prepare(
        "INSERT INTO departments (name, location, head_doctor_name, phone_ext) VALUES (?, ?, ?, ?)"
    );
    stmt->bindString(dept.name);
    stmt->bindString(dept.location);
    if (dept.headDoctorName.empty()) stmt->bindNull();
    else stmt->bindString(dept.headDoctorName);
    if (dept.phoneExt.empty()) stmt->bindNull();
    else stmt->bindString(dept.phoneExt);
    stmt->executeUpdate();
    return static_cast<int>(stmt->lastInsertId());
}

// ============================================================================
// PatientRepository
// ============================================================================
PatientRepository::PatientRepository(DatabaseManager* db) : db_(db) {}

static Patient readPatientRow(const PreparedStatement& stmt) {
    return Patient(
        stmt.getInt(0),
        stmt.getString(1),
        stmt.getString(2),
        stmt.getInt(3),
        stmt.getString(4),
        stmt.getString(5),
        stmt.getString(6),
        stmt.getString(7),
        stmt.getString(8),
        stmt.getString(9),
        stmt.getString(10)
    );
}

void PatientRepository::loadIntoLinkedList(PatientLinkedList& list) {
    list.clear();
    auto stmt = db_->prepare(
        "SELECT patient_id, patient_code, full_name, age, gender, blood_group, "
        "phone, IFNULL(email, ''), address, emergency_contact, registration_date "
        "FROM patients ORDER BY patient_id ASC"
    );
    stmt->executeQuery();
    while (stmt->fetchNext()) {
        list.insertBack(readPatientRow(*stmt));
    }
}

DynamicArray<Patient> PatientRepository::getAll() {
    DynamicArray<Patient> list;
    auto stmt = db_->prepare(
        "SELECT patient_id, patient_code, full_name, age, gender, blood_group, "
        "phone, IFNULL(email, ''), address, emergency_contact, registration_date "
        "FROM patients ORDER BY patient_id ASC"
    );
    stmt->executeQuery();
    while (stmt->fetchNext()) {
        list.pushBack(readPatientRow(*stmt));
    }
    return list;
}

bool PatientRepository::findById(int patientId, Patient& outPatient) {
    auto stmt = db_->prepare(
        "SELECT patient_id, patient_code, full_name, age, gender, blood_group, "
        "phone, IFNULL(email, ''), address, emergency_contact, registration_date "
        "FROM patients WHERE patient_id = ? LIMIT 1"
    );
    stmt->bindInt(patientId);
    stmt->executeQuery();
    if (!stmt->fetchNext()) return false;
    outPatient = readPatientRow(*stmt);
    return true;
}

DynamicArray<Patient> PatientRepository::search(const std::string& keyword) {
    DynamicArray<Patient> list;
    std::string pattern = "%" + keyword + "%";
    auto stmt = db_->prepare(
        "SELECT patient_id, patient_code, full_name, age, gender, blood_group, "
        "phone, IFNULL(email, ''), address, emergency_contact, registration_date "
        "FROM patients "
        "WHERE full_name LIKE ? OR patient_code LIKE ? OR phone LIKE ? OR blood_group LIKE ? "
        "ORDER BY patient_id ASC"
    );
    stmt->bindString(pattern);
    stmt->bindString(pattern);
    stmt->bindString(pattern);
    stmt->bindString(pattern);
    stmt->executeQuery();
    while (stmt->fetchNext()) {
        list.pushBack(readPatientRow(*stmt));
    }
    return list;
}

std::string PatientRepository::generateNextCode() {
    auto stmt = db_->prepare("SELECT IFNULL(MAX(patient_id), 0) + 1001 FROM patients");
    stmt->executeQuery();
    int nextNum = 1001;
    if (stmt->fetchNext()) {
        nextNum = stmt->getInt(0);
    }
    return formatNextCode("PAT", nextNum);
}

int PatientRepository::create(Patient& patient) {
    if (patient.getPatientCode().empty()) {
        patient.setPatientCode(generateNextCode());
    }
    auto stmt = db_->prepare(
        "INSERT INTO patients (patient_code, full_name, age, gender, blood_group, "
        "phone, email, address, emergency_contact, registration_date) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"
    );
    stmt->bindString(patient.getPatientCode());
    stmt->bindString(patient.getFullName());
    stmt->bindInt(patient.getAge());
    stmt->bindString(patient.getGender());
    stmt->bindString(patient.getBloodGroup());
    stmt->bindString(patient.getPhone());
    if (patient.getEmail().empty()) stmt->bindNull();
    else stmt->bindString(patient.getEmail());
    stmt->bindString(patient.getAddress());
    stmt->bindString(patient.getEmergencyContact());
    stmt->bindString(patient.getRegistrationDate());

    stmt->executeUpdate();
    int newId = static_cast<int>(stmt->lastInsertId());
    patient.setId(newId);
    return newId;
}

bool PatientRepository::update(const Patient& patient) {
    auto stmt = db_->prepare(
        "UPDATE patients SET full_name = ?, age = ?, gender = ?, blood_group = ?, "
        "phone = ?, email = ?, address = ?, emergency_contact = ? "
        "WHERE patient_id = ?"
    );
    stmt->bindString(patient.getFullName());
    stmt->bindInt(patient.getAge());
    stmt->bindString(patient.getGender());
    stmt->bindString(patient.getBloodGroup());
    stmt->bindString(patient.getPhone());
    if (patient.getEmail().empty()) stmt->bindNull();
    else stmt->bindString(patient.getEmail());
    stmt->bindString(patient.getAddress());
    stmt->bindString(patient.getEmergencyContact());
    stmt->bindInt(patient.getId());

    return stmt->executeUpdate() > 0;
}

bool PatientRepository::remove(int patientId) {
    auto stmt = db_->prepare("DELETE FROM patients WHERE patient_id = ?");
    stmt->bindInt(patientId);
    return stmt->executeUpdate() > 0;
}

// ============================================================================
// DoctorRepository
// ============================================================================
DoctorRepository::DoctorRepository(DatabaseManager* db) : db_(db) {}

static Doctor readDoctorRow(const PreparedStatement& stmt) {
    return Doctor(
        stmt.getInt(0),
        stmt.getString(1),
        stmt.getString(2),
        stmt.getString(3),
        stmt.getInt(4),
        stmt.getString(5),
        stmt.getString(6),
        stmt.getString(7),
        stmt.getDouble(8),
        stmt.getString(9)
    );
}

DynamicArray<Doctor> DoctorRepository::getAll() {
    DynamicArray<Doctor> list;
    auto stmt = db_->prepare(
        "SELECT d.doctor_id, d.doctor_code, d.full_name, d.specialization, d.department_id, "
        "IFNULL(dep.name, 'General'), d.phone, d.email, d.consultation_fee, d.availability_status "
        "FROM doctors d "
        "LEFT JOIN departments dep ON d.department_id = dep.department_id "
        "ORDER BY d.doctor_id ASC"
    );
    stmt->executeQuery();
    while (stmt->fetchNext()) {
        list.pushBack(readDoctorRow(*stmt));
    }
    return list;
}

bool DoctorRepository::findById(int doctorId, Doctor& outDoctor) {
    auto stmt = db_->prepare(
        "SELECT d.doctor_id, d.doctor_code, d.full_name, d.specialization, d.department_id, "
        "IFNULL(dep.name, 'General'), d.phone, d.email, d.consultation_fee, d.availability_status "
        "FROM doctors d "
        "LEFT JOIN departments dep ON d.department_id = dep.department_id "
        "WHERE d.doctor_id = ? LIMIT 1"
    );
    stmt->bindInt(doctorId);
    stmt->executeQuery();
    if (!stmt->fetchNext()) return false;
    outDoctor = readDoctorRow(*stmt);
    return true;
}

DynamicArray<Doctor> DoctorRepository::search(const std::string& keyword) {
    DynamicArray<Doctor> list;
    std::string pattern = "%" + keyword + "%";
    auto stmt = db_->prepare(
        "SELECT d.doctor_id, d.doctor_code, d.full_name, d.specialization, d.department_id, "
        "IFNULL(dep.name, 'General'), d.phone, d.email, d.consultation_fee, d.availability_status "
        "FROM doctors d "
        "LEFT JOIN departments dep ON d.department_id = dep.department_id "
        "WHERE d.full_name LIKE ? OR d.doctor_code LIKE ? OR d.specialization LIKE ? OR dep.name LIKE ? "
        "ORDER BY d.doctor_id ASC"
    );
    stmt->bindString(pattern);
    stmt->bindString(pattern);
    stmt->bindString(pattern);
    stmt->bindString(pattern);
    stmt->executeQuery();
    while (stmt->fetchNext()) {
        list.pushBack(readDoctorRow(*stmt));
    }
    return list;
}

std::string DoctorRepository::generateNextCode() {
    auto stmt = db_->prepare("SELECT IFNULL(MAX(doctor_id), 0) + 1001 FROM doctors");
    stmt->executeQuery();
    int nextNum = 1001;
    if (stmt->fetchNext()) {
        nextNum = stmt->getInt(0);
    }
    return formatNextCode("DOC", nextNum);
}

int DoctorRepository::create(Doctor& doctor) {
    if (doctor.getDoctorCode().empty()) {
        doctor.setDoctorCode(generateNextCode());
    }
    auto stmt = db_->prepare(
        "INSERT INTO doctors (doctor_code, full_name, specialization, department_id, "
        "phone, email, consultation_fee, availability_status) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?)"
    );
    stmt->bindString(doctor.getDoctorCode());
    stmt->bindString(doctor.getFullName());
    stmt->bindString(doctor.getSpecialization());
    stmt->bindInt(doctor.getDepartmentId());
    stmt->bindString(doctor.getPhone());
    stmt->bindString(doctor.getEmail());
    stmt->bindDouble(doctor.getConsultationFee());
    stmt->bindString(doctor.getAvailabilityStatus());
    stmt->executeUpdate();

    int newId = static_cast<int>(stmt->lastInsertId());
    doctor.setId(newId);
    return newId;
}

bool DoctorRepository::update(const Doctor& doctor) {
    auto stmt = db_->prepare(
        "UPDATE doctors SET full_name = ?, specialization = ?, department_id = ?, "
        "phone = ?, email = ?, consultation_fee = ?, availability_status = ? "
        "WHERE doctor_id = ?"
    );
    stmt->bindString(doctor.getFullName());
    stmt->bindString(doctor.getSpecialization());
    stmt->bindInt(doctor.getDepartmentId());
    stmt->bindString(doctor.getPhone());
    stmt->bindString(doctor.getEmail());
    stmt->bindDouble(doctor.getConsultationFee());
    stmt->bindString(doctor.getAvailabilityStatus());
    stmt->bindInt(doctor.getId());
    return stmt->executeUpdate() > 0;
}

bool DoctorRepository::remove(int doctorId) {
    auto stmt = db_->prepare("DELETE FROM doctors WHERE doctor_id = ?");
    stmt->bindInt(doctorId);
    return stmt->executeUpdate() > 0;
}

// ============================================================================
// AppointmentRepository
// ============================================================================
AppointmentRepository::AppointmentRepository(DatabaseManager* db) : db_(db) {}

static Appointment readAppointmentRow(const PreparedStatement& stmt) {
    Appointment a;
    a.appointmentId = stmt.getInt(0);
    a.appointmentCode = stmt.getString(1);
    a.patientId = stmt.getInt(2);
    a.patientName = stmt.getString(3);
    a.doctorId = stmt.getInt(4);
    a.doctorName = stmt.getString(5);
    a.appointmentDate = stmt.getString(6);
    a.appointmentTime = stmt.getString(7);
    a.status = stmt.getString(8);
    a.reason = stmt.getString(9);
    a.queuePosition = stmt.getInt(10);
    return a;
}

DynamicArray<Appointment> AppointmentRepository::getAll() {
    DynamicArray<Appointment> list;
    auto stmt = db_->prepare(
        "SELECT a.appointment_id, a.appointment_code, a.patient_id, p.full_name, "
        "a.doctor_id, d.full_name, a.appointment_date, a.appointment_time, "
        "a.status, a.reason, a.queue_position "
        "FROM appointments a "
        "INNER JOIN patients p ON a.patient_id = p.patient_id "
        "INNER JOIN doctors d ON a.doctor_id = d.doctor_id "
        "ORDER BY a.appointment_date DESC, a.appointment_time ASC, a.appointment_id ASC"
    );
    stmt->executeQuery();
    while (stmt->fetchNext()) {
        list.pushBack(readAppointmentRow(*stmt));
    }
    return list;
}

DynamicArray<Appointment> AppointmentRepository::getWaitingList() {
    DynamicArray<Appointment> list;
    auto stmt = db_->prepare(
        "SELECT a.appointment_id, a.appointment_code, a.patient_id, p.full_name, "
        "a.doctor_id, d.full_name, a.appointment_date, a.appointment_time, "
        "a.status, a.reason, a.queue_position "
        "FROM appointments a "
        "INNER JOIN patients p ON a.patient_id = p.patient_id "
        "INNER JOIN doctors d ON a.doctor_id = d.doctor_id "
        "WHERE a.status = 'WAITING' "
        "ORDER BY a.queue_position ASC, a.appointment_date ASC, a.appointment_time ASC"
    );
    stmt->executeQuery();
    while (stmt->fetchNext()) {
        list.pushBack(readAppointmentRow(*stmt));
    }
    return list;
}

bool AppointmentRepository::findById(int appointmentId, Appointment& outAppt) {
    auto stmt = db_->prepare(
        "SELECT a.appointment_id, a.appointment_code, a.patient_id, p.full_name, "
        "a.doctor_id, d.full_name, a.appointment_date, a.appointment_time, "
        "a.status, a.reason, a.queue_position "
        "FROM appointments a "
        "INNER JOIN patients p ON a.patient_id = p.patient_id "
        "INNER JOIN doctors d ON a.doctor_id = d.doctor_id "
        "WHERE a.appointment_id = ? LIMIT 1"
    );
    stmt->bindInt(appointmentId);
    stmt->executeQuery();
    if (!stmt->fetchNext()) return false;
    outAppt = readAppointmentRow(*stmt);
    return true;
}

std::string AppointmentRepository::generateNextCode() {
    auto stmt = db_->prepare("SELECT IFNULL(MAX(appointment_id), 0) + 1001 FROM appointments");
    stmt->executeQuery();
    int nextNum = 1001;
    if (stmt->fetchNext()) {
        nextNum = stmt->getInt(0);
    }
    return formatNextCode("APT", nextNum);
}

int AppointmentRepository::getNextQueuePosition() {
    auto stmt = db_->prepare("SELECT IFNULL(MAX(queue_position), 0) + 1 FROM appointments WHERE status = 'WAITING'");
    stmt->executeQuery();
    if (stmt->fetchNext()) return stmt->getInt(0);
    return 1;
}

int AppointmentRepository::create(Appointment& appt) {
    if (appt.appointmentCode.empty()) {
        appt.appointmentCode = generateNextCode();
    }
    if (appt.status == "WAITING" && appt.queuePosition <= 0) {
        appt.queuePosition = getNextQueuePosition();
    }
    auto stmt = db_->prepare(
        "INSERT INTO appointments (appointment_code, patient_id, doctor_id, appointment_date, "
        "appointment_time, status, reason, queue_position) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?)"
    );
    stmt->bindString(appt.appointmentCode);
    stmt->bindInt(appt.patientId);
    stmt->bindInt(appt.doctorId);
    stmt->bindString(appt.appointmentDate);
    stmt->bindString(appt.appointmentTime);
    stmt->bindString(appt.status);
    stmt->bindString(appt.reason);
    stmt->bindInt(appt.queuePosition);
    stmt->executeUpdate();

    appt.appointmentId = static_cast<int>(stmt->lastInsertId());
    return appt.appointmentId;
}

bool AppointmentRepository::updateDetails(const Appointment& appt) {
    auto stmt = db_->prepare(
        "UPDATE appointments SET doctor_id = ?, appointment_date = ?, appointment_time = ?, "
        "status = ?, reason = ?, queue_position = ? WHERE appointment_id = ?"
    );
    stmt->bindInt(appt.doctorId);
    stmt->bindString(appt.appointmentDate);
    stmt->bindString(appt.appointmentTime);
    stmt->bindString(appt.status);
    stmt->bindString(appt.reason);
    stmt->bindInt(appt.queuePosition);
    stmt->bindInt(appt.appointmentId);
    return stmt->executeUpdate() > 0;
}

bool AppointmentRepository::updateStatus(int appointmentId, const std::string& status, int queuePosition) {
    auto stmt = db_->prepare(
        "UPDATE appointments SET status = ?, queue_position = ? WHERE appointment_id = ?"
    );
    stmt->bindString(status);
    stmt->bindInt(queuePosition);
    stmt->bindInt(appointmentId);
    return stmt->executeUpdate() > 0;
}

bool AppointmentRepository::cancel(int appointmentId) {
    return updateStatus(appointmentId, "CANCELLED", 0);
}

// ============================================================================
// MedicalRecordRepository
// ============================================================================
MedicalRecordRepository::MedicalRecordRepository(DatabaseManager* db) : db_(db) {}

static MedicalRecord readMedRecRow(const PreparedStatement& stmt) {
    MedicalRecord r;
    r.recordId = stmt.getInt(0);
    r.patientId = stmt.getInt(1);
    r.patientName = stmt.getString(2);
    r.doctorId = stmt.getInt(3);
    r.doctorName = stmt.getString(4);
    r.appointmentId = stmt.isNull(5) ? 0 : stmt.getInt(5);
    r.visitDate = stmt.getString(6);
    r.diagnosis = stmt.getString(7);
    r.prescription = stmt.getString(8);
    r.notes = stmt.getString(9);
    r.followUpDate = stmt.getString(10);
    return r;
}

DynamicArray<MedicalRecord> MedicalRecordRepository::getAll() {
    DynamicArray<MedicalRecord> list;
    auto stmt = db_->prepare(
        "SELECT m.record_id, m.patient_id, p.full_name, m.doctor_id, d.full_name, "
        "m.appointment_id, m.visit_date, m.diagnosis, m.prescription, "
        "IFNULL(m.notes, ''), IFNULL(DATE_FORMAT(m.follow_up_date, '%Y-%m-%d'), '') "
        "FROM medical_records m "
        "INNER JOIN patients p ON m.patient_id = p.patient_id "
        "INNER JOIN doctors d ON m.doctor_id = d.doctor_id "
        "ORDER BY m.visit_date DESC, m.record_id DESC"
    );
    stmt->executeQuery();
    while (stmt->fetchNext()) {
        list.pushBack(readMedRecRow(*stmt));
    }
    return list;
}

DynamicArray<MedicalRecord> MedicalRecordRepository::getByPatientId(int patientId) {
    DynamicArray<MedicalRecord> list;
    auto stmt = db_->prepare(
        "SELECT m.record_id, m.patient_id, p.full_name, m.doctor_id, d.full_name, "
        "m.appointment_id, m.visit_date, m.diagnosis, m.prescription, "
        "IFNULL(m.notes, ''), IFNULL(DATE_FORMAT(m.follow_up_date, '%Y-%m-%d'), '') "
        "FROM medical_records m "
        "INNER JOIN patients p ON m.patient_id = p.patient_id "
        "INNER JOIN doctors d ON m.doctor_id = d.doctor_id "
        "WHERE m.patient_id = ? "
        "ORDER BY m.visit_date DESC, m.record_id DESC"
    );
    stmt->bindInt(patientId);
    stmt->executeQuery();
    while (stmt->fetchNext()) {
        list.pushBack(readMedRecRow(*stmt));
    }
    return list;
}

bool MedicalRecordRepository::findById(int recordId, MedicalRecord& outRecord) {
    auto stmt = db_->prepare(
        "SELECT m.record_id, m.patient_id, p.full_name, m.doctor_id, d.full_name, "
        "m.appointment_id, m.visit_date, m.diagnosis, m.prescription, "
        "IFNULL(m.notes, ''), IFNULL(DATE_FORMAT(m.follow_up_date, '%Y-%m-%d'), '') "
        "FROM medical_records m "
        "INNER JOIN patients p ON m.patient_id = p.patient_id "
        "INNER JOIN doctors d ON m.doctor_id = d.doctor_id "
        "WHERE m.record_id = ? LIMIT 1"
    );
    stmt->bindInt(recordId);
    stmt->executeQuery();
    if (!stmt->fetchNext()) return false;
    outRecord = readMedRecRow(*stmt);
    return true;
}

int MedicalRecordRepository::create(MedicalRecord& record) {
    auto stmt = db_->prepare(
        "INSERT INTO medical_records (patient_id, doctor_id, appointment_id, visit_date, "
        "diagnosis, prescription, notes, follow_up_date) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?)"
    );
    stmt->bindInt(record.patientId);
    stmt->bindInt(record.doctorId);
    if (record.appointmentId > 0) stmt->bindInt(record.appointmentId);
    else stmt->bindNull();
    stmt->bindString(record.visitDate);
    stmt->bindString(record.diagnosis);
    stmt->bindString(record.prescription);
    if (record.notes.empty()) stmt->bindNull();
    else stmt->bindString(record.notes);
    if (record.followUpDate.empty()) stmt->bindNull();
    else stmt->bindString(record.followUpDate);

    stmt->executeUpdate();
    record.recordId = static_cast<int>(stmt->lastInsertId());
    return record.recordId;
}

bool MedicalRecordRepository::update(const MedicalRecord& record) {
    auto stmt = db_->prepare(
        "UPDATE medical_records SET diagnosis = ?, prescription = ?, notes = ?, follow_up_date = ? "
        "WHERE record_id = ?"
    );
    stmt->bindString(record.diagnosis);
    stmt->bindString(record.prescription);
    if (record.notes.empty()) stmt->bindNull();
    else stmt->bindString(record.notes);
    if (record.followUpDate.empty()) stmt->bindNull();
    else stmt->bindString(record.followUpDate);
    stmt->bindInt(record.recordId);
    return stmt->executeUpdate() > 0;
}

bool MedicalRecordRepository::remove(int recordId) {
    auto stmt = db_->prepare("DELETE FROM medical_records WHERE record_id = ?");
    stmt->bindInt(recordId);
    return stmt->executeUpdate() > 0;
}

// ============================================================================
// ReportRepository (Live MySQL Dashboard & Aggregate Queries)
// ============================================================================
ReportRepository::ReportRepository(DatabaseManager* db) : db_(db) {}

DashboardStats ReportRepository::getDashboardStats() {
    DashboardStats stats;
    {
        auto stmt = db_->prepare("SELECT COUNT(*) FROM patients");
        stmt->executeQuery();
        if (stmt->fetchNext()) stats.totalPatients = stmt->getInt(0);
    }
    {
        auto stmt = db_->prepare(
            "SELECT COUNT(*), SUM(CASE WHEN availability_status = 'AVAILABLE' THEN 1 ELSE 0 END) FROM doctors"
        );
        stmt->executeQuery();
        if (stmt->fetchNext()) {
            stats.totalDoctors = stmt->getInt(0);
            stats.availableDoctors = stmt->getInt(1);
        }
    }
    {
        auto stmt = db_->prepare("SELECT COUNT(*) FROM departments");
        stmt->executeQuery();
        if (stmt->fetchNext()) stats.totalDepartments = stmt->getInt(0);
    }
    {
        auto stmt = db_->prepare(
            "SELECT COUNT(*), "
            "IFNULL(SUM(CASE WHEN status = 'WAITING' THEN 1 ELSE 0 END), 0), "
            "IFNULL(SUM(CASE WHEN status = 'SCHEDULED' THEN 1 ELSE 0 END), 0), "
            "IFNULL(SUM(CASE WHEN status = 'COMPLETED' THEN 1 ELSE 0 END), 0), "
            "IFNULL(SUM(CASE WHEN appointment_date = CURDATE() THEN 1 ELSE 0 END), 0) "
            "FROM appointments"
        );
        stmt->executeQuery();
        if (stmt->fetchNext()) {
            stats.totalAppointments = stmt->getInt(0);
            stats.waitingAppointments = stmt->getInt(1);
            stats.scheduledAppointments = stmt->getInt(2);
            stats.completedAppointments = stmt->getInt(3);
            stats.todaysAppointments = stmt->getInt(4);
        }
    }
    {
        auto stmt = db_->prepare("SELECT COUNT(*) FROM medical_records");
        stmt->executeQuery();
        if (stmt->fetchNext()) stats.totalMedicalRecords = stmt->getInt(0);
    }
    {
        auto stmt = db_->prepare(
            "SELECT IFNULL(SUM(d.consultation_fee), 0.0) "
            "FROM appointments a "
            "INNER JOIN doctors d ON a.doctor_id = d.doctor_id "
            "WHERE a.status = 'COMPLETED'"
        );
        stmt->executeQuery();
        if (stmt->fetchNext()) stats.completedRevenue = stmt->getDouble(0);
    }
    return stats;
}

DynamicArray<DepartmentReportRow> ReportRepository::getDepartmentReport() {
    DynamicArray<DepartmentReportRow> rows;
    auto stmt = db_->prepare(
        "SELECT dep.department_id, dep.name, "
        "COUNT(DISTINCT d.doctor_id) AS doc_count, "
        "COUNT(a.appointment_id) AS appt_count "
        "FROM departments dep "
        "LEFT JOIN doctors d ON dep.department_id = d.department_id "
        "LEFT JOIN appointments a ON d.doctor_id = a.doctor_id "
        "GROUP BY dep.department_id, dep.name "
        "ORDER BY dep.department_id ASC"
    );
    stmt->executeQuery();
    while (stmt->fetchNext()) {
        DepartmentReportRow r;
        r.departmentId = stmt->getInt(0);
        r.departmentName = stmt->getString(1);
        r.doctorCount = stmt->getInt(2);
        r.appointmentCount = stmt->getInt(3);
        rows.pushBack(r);
    }
    return rows;
}

DynamicArray<BloodGroupReportRow> ReportRepository::getBloodGroupReport() {
    DynamicArray<BloodGroupReportRow> rows;
    auto stmt = db_->prepare(
        "SELECT blood_group, COUNT(*) AS cnt "
        "FROM patients "
        "GROUP BY blood_group "
        "ORDER BY cnt DESC, blood_group ASC"
    );
    stmt->executeQuery();
    while (stmt->fetchNext()) {
        BloodGroupReportRow r;
        r.bloodGroup = stmt->getString(0);
        r.patientCount = stmt->getInt(1);
        rows.pushBack(r);
    }
    return rows;
}

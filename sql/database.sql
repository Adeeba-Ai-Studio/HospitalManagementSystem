-- ============================================================================
-- Hospital Management System Database Schema
-- Database: hospital_management_db
-- Engine: MySQL Server 8.0+ (InnoDB, utf8mb4)
-- ============================================================================

DROP DATABASE IF EXISTS hospital_management_db;
CREATE DATABASE hospital_management_db
    CHARACTER SET utf8mb4
    COLLATE utf8mb4_unicode_ci;

USE hospital_management_db;

-- ----------------------------------------------------------------------------
-- 1. Users Table (Authentication & Role-Based Access)
-- ----------------------------------------------------------------------------
CREATE TABLE users (
    user_id       INT AUTO_INCREMENT PRIMARY KEY,
    username      VARCHAR(50)  NOT NULL UNIQUE,
    password_hash VARCHAR(64)  NOT NULL COMMENT 'SHA-256 hex digest',
    full_name     VARCHAR(100) NOT NULL,
    role          ENUM('ADMIN', 'DOCTOR', 'RECEPTIONIST') NOT NULL DEFAULT 'RECEPTIONIST',
    is_active     TINYINT(1)   NOT NULL DEFAULT 1,
    created_at    TIMESTAMP    NOT NULL DEFAULT CURRENT_TIMESTAMP,
    INDEX idx_users_username (username),
    INDEX idx_users_role (role)
) ENGINE=InnoDB;

-- ----------------------------------------------------------------------------
-- 2. Departments Table
-- ----------------------------------------------------------------------------
CREATE TABLE departments (
    department_id    INT AUTO_INCREMENT PRIMARY KEY,
    name             VARCHAR(100) NOT NULL UNIQUE,
    location         VARCHAR(100) NOT NULL,
    head_doctor_name VARCHAR(100) NULL,
    phone_ext        VARCHAR(20)  NULL,
    created_at       TIMESTAMP    NOT NULL DEFAULT CURRENT_TIMESTAMP,
    INDEX idx_departments_name (name)
) ENGINE=InnoDB;

-- ----------------------------------------------------------------------------
-- 3. Doctors Table
-- ----------------------------------------------------------------------------
CREATE TABLE doctors (
    doctor_id           INT AUTO_INCREMENT PRIMARY KEY,
    doctor_code         VARCHAR(20)   NOT NULL UNIQUE,
    full_name           VARCHAR(100)  NOT NULL,
    specialization      VARCHAR(100)  NOT NULL,
    department_id       INT           NOT NULL,
    phone               VARCHAR(20)   NOT NULL,
    email               VARCHAR(100)  NOT NULL UNIQUE,
    consultation_fee    DECIMAL(10,2) NOT NULL DEFAULT 50.00,
    availability_status ENUM('AVAILABLE', 'ON_LEAVE', 'BUSY') NOT NULL DEFAULT 'AVAILABLE',
    created_at          TIMESTAMP     NOT NULL DEFAULT CURRENT_TIMESTAMP,
    CONSTRAINT fk_doctors_department
        FOREIGN KEY (department_id) REFERENCES departments(department_id)
        ON DELETE RESTRICT
        ON UPDATE CASCADE,
    INDEX idx_doctors_name (full_name),
    INDEX idx_doctors_specialization (specialization),
    INDEX idx_doctors_department (department_id),
    INDEX idx_doctors_status (availability_status)
) ENGINE=InnoDB;

-- ----------------------------------------------------------------------------
-- 4. Patients Table
-- ----------------------------------------------------------------------------
CREATE TABLE patients (
    patient_id        INT AUTO_INCREMENT PRIMARY KEY,
    patient_code      VARCHAR(20)  NOT NULL UNIQUE,
    full_name         VARCHAR(100) NOT NULL,
    age               INT          NOT NULL,
    gender            ENUM('Male', 'Female', 'Other') NOT NULL,
    blood_group       VARCHAR(5)   NOT NULL,
    phone             VARCHAR(20)  NOT NULL,
    email             VARCHAR(100) NULL,
    address           VARCHAR(255) NOT NULL,
    emergency_contact VARCHAR(20)  NOT NULL,
    registration_date DATE         NOT NULL,
    created_at        TIMESTAMP    NOT NULL DEFAULT CURRENT_TIMESTAMP,
    CONSTRAINT chk_patient_age CHECK (age >= 0 AND age <= 130),
    INDEX idx_patients_name (full_name),
    INDEX idx_patients_phone (phone),
    INDEX idx_patients_blood_group (blood_group),
    INDEX idx_patients_reg_date (registration_date)
) ENGINE=InnoDB;

-- ----------------------------------------------------------------------------
-- 5. Appointments Table
-- ----------------------------------------------------------------------------
CREATE TABLE appointments (
    appointment_id   INT AUTO_INCREMENT PRIMARY KEY,
    appointment_code VARCHAR(20)  NOT NULL UNIQUE,
    patient_id       INT          NOT NULL,
    doctor_id        INT          NOT NULL,
    appointment_date DATE         NOT NULL,
    appointment_time TIME         NOT NULL,
    status           ENUM('WAITING', 'SCHEDULED', 'IN_PROGRESS', 'COMPLETED', 'CANCELLED')
                     NOT NULL DEFAULT 'WAITING',
    reason           VARCHAR(255) NOT NULL,
    queue_position   INT          NOT NULL DEFAULT 0,
    created_at       TIMESTAMP    NOT NULL DEFAULT CURRENT_TIMESTAMP,
    CONSTRAINT fk_appointments_patient
        FOREIGN KEY (patient_id) REFERENCES patients(patient_id)
        ON DELETE CASCADE
        ON UPDATE CASCADE,
    CONSTRAINT fk_appointments_doctor
        FOREIGN KEY (doctor_id) REFERENCES doctors(doctor_id)
        ON DELETE RESTRICT
        ON UPDATE CASCADE,
    INDEX idx_appointments_patient (patient_id),
    INDEX idx_appointments_doctor (doctor_id),
    INDEX idx_appointments_date (appointment_date),
    INDEX idx_appointments_status (status),
    INDEX idx_appointments_doc_date (doctor_id, appointment_date)
) ENGINE=InnoDB;

-- ----------------------------------------------------------------------------
-- 6. Medical Records Table
-- ----------------------------------------------------------------------------
CREATE TABLE medical_records (
    record_id      INT AUTO_INCREMENT PRIMARY KEY,
    patient_id     INT          NOT NULL,
    doctor_id      INT          NOT NULL,
    appointment_id INT          NULL,
    visit_date     DATE         NOT NULL,
    diagnosis      VARCHAR(255) NOT NULL,
    prescription   TEXT         NOT NULL,
    notes          TEXT         NULL,
    follow_up_date DATE         NULL,
    created_at     TIMESTAMP    NOT NULL DEFAULT CURRENT_TIMESTAMP,
    CONSTRAINT fk_medrec_patient
        FOREIGN KEY (patient_id) REFERENCES patients(patient_id)
        ON DELETE CASCADE
        ON UPDATE CASCADE,
    CONSTRAINT fk_medrec_doctor
        FOREIGN KEY (doctor_id) REFERENCES doctors(doctor_id)
        ON DELETE RESTRICT
        ON UPDATE CASCADE,
    CONSTRAINT fk_medrec_appointment
        FOREIGN KEY (appointment_id) REFERENCES appointments(appointment_id)
        ON DELETE SET NULL
        ON UPDATE CASCADE,
    INDEX idx_medrec_patient (patient_id),
    INDEX idx_medrec_doctor (doctor_id),
    INDEX idx_medrec_visit_date (visit_date)
) ENGINE=InnoDB;

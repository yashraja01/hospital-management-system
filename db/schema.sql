-- Hospital Management System - database schema
-- This is the single source of truth for the DB. Both the C++ engine and the
-- Flask API run this file to create the tables if the database doesn't exist yet.

PRAGMA foreign_keys = ON;

CREATE TABLE IF NOT EXISTS patients (
    id      INTEGER PRIMARY KEY AUTOINCREMENT,
    name    TEXT    NOT NULL,
    email   TEXT    NOT NULL,
    phone   TEXT    NOT NULL,
    age     INTEGER NOT NULL,
    gender  TEXT    NOT NULL,
    notes   TEXT    DEFAULT ''
);

CREATE TABLE IF NOT EXISTS doctors (
    id             INTEGER PRIMARY KEY AUTOINCREMENT,
    name           TEXT    NOT NULL,
    email          TEXT    NOT NULL,
    phone          TEXT    NOT NULL,
    specialization TEXT    NOT NULL,
    department     TEXT    NOT NULL
);

CREATE TABLE IF NOT EXISTS appointments (
    id         INTEGER PRIMARY KEY AUTOINCREMENT,
    patient_id INTEGER NOT NULL,
    doctor_id  INTEGER NOT NULL,
    date       TEXT    NOT NULL,   -- YYYY-MM-DD
    time       TEXT    NOT NULL,   -- HH:MM
    status     TEXT    NOT NULL DEFAULT 'Scheduled',
    reason     TEXT    DEFAULT '',
    FOREIGN KEY (patient_id) REFERENCES patients(id),
    FOREIGN KEY (doctor_id)  REFERENCES doctors(id),
    -- a doctor can't be in two places at once: no two appointments at the
    -- same date+time for the same doctor
    UNIQUE (doctor_id, date, time)
);

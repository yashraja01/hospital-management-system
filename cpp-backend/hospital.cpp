#include "hospital.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <stdexcept>

// ============================================================================
// File-local helpers: validation, CSV quoting, and small SQLite conveniences.
// Kept in an anonymous namespace so they're private to this file.
// ============================================================================
namespace {

bool allDigits(const std::string& s) {
    if (s.empty()) return false;
    for (char c : s)
        if (!std::isdigit(static_cast<unsigned char>(c))) return false;
    return true;
}

// --- validation: throw with a human-readable message on bad input -----------
// Every add-path runs these, so the rules live in exactly one place and the
// Flask layer mirrors the same checks in Python.

void requireNonEmpty(const std::string& field, const std::string& v) {
    if (v.empty()) throw std::runtime_error(field + " cannot be empty");
}

void requireEmail(const std::string& v) {
    // Deliberately simple: one '@', a '.' after it, no spaces. Catches the
    // obvious mistakes without going down the full-RFC rabbit hole.
    std::size_t at = v.find('@');
    bool ok = at != std::string::npos && at > 0 && at + 1 < v.size()
              && v.find('@', at + 1) == std::string::npos
              && v.find('.', at) != std::string::npos && v.back() != '.'
              && v.find(' ') == std::string::npos;
    if (!ok) throw std::runtime_error("'" + v + "' is not a valid email address");
}

void requirePhone(const std::string& v) {
    if (!allDigits(v) || v.size() < 7 || v.size() > 15)
        throw std::runtime_error("Phone must be 7-15 digits (got '" + v + "')");
}

void requireAge(int age) {
    if (age < 0 || age > 120)
        throw std::runtime_error("Age must be between 0 and 120");
}

void requireDate(const std::string& v) {
    // strictly YYYY-MM-DD, and a real calendar date (leap years included)
    static const int daysInMonth[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    bool ok = v.size() == 10 && v[4] == '-' && v[7] == '-'
              && allDigits(v.substr(0,4)) && allDigits(v.substr(5,2))
              && allDigits(v.substr(8,2));
    if (ok) {
        int year = std::stoi(v.substr(0,4));
        int month = std::stoi(v.substr(5,2));
        int day = std::stoi(v.substr(8,2));
        int maxDay = (month >= 1 && month <= 12) ? daysInMonth[month-1] : 0;
        if (month == 2 && ((year%4==0 && year%100!=0) || year%400==0)) maxDay = 29;
        ok = month >= 1 && month <= 12 && day >= 1 && day <= maxDay;
    }
    if (!ok) throw std::runtime_error(
        "Date must be a real date in YYYY-MM-DD format (got '" + v + "')");
}

void requireTime(const std::string& v) {
    // strictly HH:MM, 24-hour
    bool ok = v.size() == 5 && v[2] == ':'
              && allDigits(v.substr(0,2)) && allDigits(v.substr(3,2));
    if (ok) {
        int hh = std::stoi(v.substr(0,2)), mm = std::stoi(v.substr(3,2));
        ok = hh <= 23 && mm <= 59;
    }
    if (!ok) throw std::runtime_error(
        "Time must be in HH:MM 24-hour format (got '" + v + "')");
}

// --- CSV: quote one field per RFC 4180 (wrap in quotes, double any quote) ----
std::string csv(const std::string& field) {
    std::string out = "\"";
    for (char c : field) out += (c == '"') ? "\"\"" : std::string(1, c);
    return out + "\"";
}

// --- SQLite conveniences ----------------------------------------------------
void bindText(sqlite3_stmt* s, int i, const std::string& v) {
    sqlite3_bind_text(s, i, v.c_str(), -1, SQLITE_TRANSIENT);
}

std::string colText(sqlite3_stmt* s, int i) {
    const unsigned char* p = sqlite3_column_text(s, i);
    return p ? reinterpret_cast<const char*>(p) : "";
}

void execScript(sqlite3* db, const std::string& path) {
    std::ifstream in(path.c_str());
    if (!in) throw std::runtime_error("Could not open script file '" + path + "'");
    std::stringstream ss;
    ss << in.rdbuf();
    char* err = nullptr;
    if (sqlite3_exec(db, ss.str().c_str(), nullptr, nullptr, &err) != SQLITE_OK) {
        std::string msg = err ? err : "unknown error";
        sqlite3_free(err);
        throw std::runtime_error("SQL error: " + msg);
    }
}

} // namespace

// ============================================================================
// Domain model: polymorphic display()
// ============================================================================

void Person::display() const {
    std::cout << "[" << id_ << "] " << name_ << " <" << email_ << ">  " << phone_;
}

void Patient::display() const {
    Person::display();                       // reuse the base one-liner
    std::cout << "  | age " << age_ << ", " << gender_;
    if (!notes_.empty()) std::cout << " -- " << notes_;
    std::cout << "\n";
}

void Doctor::display() const {
    Person::display();
    std::cout << "  | " << specialization_ << ", " << department_ << " dept\n";
}

void Appointment::display() const {
    std::cout << "[" << id << "] " << date << " " << time
              << "  patient#" << patientId << " -> doctor#" << doctorId
              << "  (" << status << ")";
    if (!reason.empty()) std::cout << " -- " << reason;
    std::cout << "\n";
}

// ============================================================================
// Hospital: connection + setup
// ============================================================================

Hospital::Hospital(const std::string& dbPath) {
    if (sqlite3_open(dbPath.c_str(), &db_) != SQLITE_OK) {
        std::string msg = db_ ? sqlite3_errmsg(db_) : "unknown error";
        sqlite3_close(db_);                  // clean up even a partial open
        throw std::runtime_error("Could not open database '" + dbPath + "': " + msg);
    }
    char* err = nullptr;                     // foreign keys are off by default
    sqlite3_exec(db_, "PRAGMA foreign_keys = ON;", nullptr, nullptr, &err);
    sqlite3_free(err);
}

Hospital::~Hospital() {
    sqlite3_close(db_);                       // RAII cleanup; safe on nullptr
}

void Hospital::initialize(const std::string& schemaPath, const std::string& seedPath) {
    execScript(db_, schemaPath);              // CREATE TABLE IF NOT EXISTS ...
    if (count("patients") == 0) {             // fresh DB -> load sample data
        execScript(db_, seedPath);
        std::cout << "Seeded the database with sample data.\n";
    }
}

int Hospital::count(const std::string& table) {
    std::string sql = "SELECT COUNT(*) FROM " + table + ";";  // table is literal
    sqlite3_stmt* s = nullptr;
    sqlite3_prepare_v2(db_, sql.c_str(), -1, &s, nullptr);
    int n = 0;
    if (sqlite3_step(s) == SQLITE_ROW) n = sqlite3_column_int(s, 0);
    sqlite3_finalize(s);
    return n;
}

bool Hospital::rowExists(const std::string& table, int id) {
    std::string sql = "SELECT 1 FROM " + table + " WHERE id = ? LIMIT 1;";
    sqlite3_stmt* s = nullptr;
    sqlite3_prepare_v2(db_, sql.c_str(), -1, &s, nullptr);
    sqlite3_bind_int(s, 1, id);
    bool found = sqlite3_step(s) == SQLITE_ROW;
    sqlite3_finalize(s);
    return found;
}

bool Hospital::doctorBusy(int doctorId, const std::string& date, const std::string& time) {
    const char* sql =
        "SELECT 1 FROM appointments WHERE doctor_id=? AND date=? AND time=? LIMIT 1;";
    sqlite3_stmt* s = nullptr;
    sqlite3_prepare_v2(db_, sql, -1, &s, nullptr);
    sqlite3_bind_int(s, 1, doctorId);
    bindText(s, 2, date);
    bindText(s, 3, time);
    bool busy = sqlite3_step(s) == SQLITE_ROW;
    sqlite3_finalize(s);
    return busy;
}

// ============================================================================
// Create (validated). All SQL is parameterized -- no string-built queries.
// ============================================================================

int Hospital::addPatient(const std::string& name, const std::string& email,
                         const std::string& phone, int age,
                         const std::string& gender, const std::string& notes) {
    requireNonEmpty("Name", name);
    requireEmail(email);
    requirePhone(phone);
    requireAge(age);
    requireNonEmpty("Gender", gender);

    const char* sql =
        "INSERT INTO patients (name,email,phone,age,gender,notes) VALUES (?,?,?,?,?,?);";
    sqlite3_stmt* s = nullptr;
    if (sqlite3_prepare_v2(db_, sql, -1, &s, nullptr) != SQLITE_OK)
        throw std::runtime_error(sqlite3_errmsg(db_));
    bindText(s, 1, name);  bindText(s, 2, email); bindText(s, 3, phone);
    sqlite3_bind_int(s, 4, age); bindText(s, 5, gender); bindText(s, 6, notes);
    if (sqlite3_step(s) != SQLITE_DONE) {
        std::string msg = sqlite3_errmsg(db_); sqlite3_finalize(s);
        throw std::runtime_error("Failed to add patient: " + msg);
    }
    sqlite3_finalize(s);
    return static_cast<int>(sqlite3_last_insert_rowid(db_));
}

int Hospital::addDoctor(const std::string& name, const std::string& email,
                        const std::string& phone, const std::string& specialization,
                        const std::string& department) {
    requireNonEmpty("Name", name);
    requireEmail(email);
    requirePhone(phone);
    requireNonEmpty("Specialization", specialization);
    requireNonEmpty("Department", department);

    const char* sql =
        "INSERT INTO doctors (name,email,phone,specialization,department) VALUES (?,?,?,?,?);";
    sqlite3_stmt* s = nullptr;
    if (sqlite3_prepare_v2(db_, sql, -1, &s, nullptr) != SQLITE_OK)
        throw std::runtime_error(sqlite3_errmsg(db_));
    bindText(s, 1, name); bindText(s, 2, email); bindText(s, 3, phone);
    bindText(s, 4, specialization); bindText(s, 5, department);
    if (sqlite3_step(s) != SQLITE_DONE) {
        std::string msg = sqlite3_errmsg(db_); sqlite3_finalize(s);
        throw std::runtime_error("Failed to add doctor: " + msg);
    }
    sqlite3_finalize(s);
    return static_cast<int>(sqlite3_last_insert_rowid(db_));
}

int Hospital::addAppointment(int patientId, int doctorId, const std::string& date,
                             const std::string& time, const std::string& status,
                             const std::string& reason) {
    requireDate(date);
    requireTime(time);
    requireNonEmpty("Status", status);

    // referential + business-rule checks with friendly messages
    if (!rowExists("patients", patientId))
        throw std::runtime_error("No patient with id " + std::to_string(patientId));
    if (!rowExists("doctors", doctorId))
        throw std::runtime_error("No doctor with id " + std::to_string(doctorId));
    if (doctorBusy(doctorId, date, time))   // one doctor, one slot
        throw std::runtime_error("Doctor " + std::to_string(doctorId) +
                                 " is already booked at " + date + " " + time);

    const char* sql =
        "INSERT INTO appointments (patient_id,doctor_id,date,time,status,reason) "
        "VALUES (?,?,?,?,?,?);";
    sqlite3_stmt* s = nullptr;
    if (sqlite3_prepare_v2(db_, sql, -1, &s, nullptr) != SQLITE_OK)
        throw std::runtime_error(sqlite3_errmsg(db_));
    sqlite3_bind_int(s, 1, patientId); sqlite3_bind_int(s, 2, doctorId);
    bindText(s, 3, date); bindText(s, 4, time);
    bindText(s, 5, status); bindText(s, 6, reason);
    if (sqlite3_step(s) != SQLITE_DONE) {
        std::string msg = sqlite3_errmsg(db_); sqlite3_finalize(s);
        throw std::runtime_error("Failed to add appointment: " + msg);
    }
    sqlite3_finalize(s);
    return static_cast<int>(sqlite3_last_insert_rowid(db_));
}

// ============================================================================
// Read (with optional search)
// ============================================================================

std::vector<Patient> Hospital::listPatients(const std::string& search) {
    std::string sql = "SELECT id,name,email,phone,age,gender,notes FROM patients";
    if (!search.empty()) sql += " WHERE name LIKE ? OR email LIKE ?";
    sql += " ORDER BY id;";

    sqlite3_stmt* s = nullptr;
    sqlite3_prepare_v2(db_, sql.c_str(), -1, &s, nullptr);
    if (!search.empty()) {
        std::string like = "%" + search + "%";
        bindText(s, 1, like); bindText(s, 2, like);
    }
    std::vector<Patient> out;
    while (sqlite3_step(s) == SQLITE_ROW) {
        out.emplace_back(sqlite3_column_int(s,0), colText(s,1), colText(s,2),
                         colText(s,3), sqlite3_column_int(s,4),
                         colText(s,5), colText(s,6));
    }
    sqlite3_finalize(s);
    return out;
}

std::vector<Doctor> Hospital::listDoctors(const std::string& search) {
    std::string sql = "SELECT id,name,email,phone,specialization,department FROM doctors";
    if (!search.empty())
        sql += " WHERE name LIKE ? OR specialization LIKE ? OR department LIKE ?";
    sql += " ORDER BY id;";

    sqlite3_stmt* s = nullptr;
    sqlite3_prepare_v2(db_, sql.c_str(), -1, &s, nullptr);
    if (!search.empty()) {
        std::string like = "%" + search + "%";
        bindText(s, 1, like); bindText(s, 2, like); bindText(s, 3, like);
    }
    std::vector<Doctor> out;
    while (sqlite3_step(s) == SQLITE_ROW) {
        out.emplace_back(sqlite3_column_int(s,0), colText(s,1), colText(s,2),
                         colText(s,3), colText(s,4), colText(s,5));
    }
    sqlite3_finalize(s);
    return out;
}

std::vector<Appointment> Hospital::listAppointments(const std::string& search) {
    std::string sql =
        "SELECT id,patient_id,doctor_id,date,time,status,reason FROM appointments";
    if (!search.empty()) sql += " WHERE status LIKE ? OR date LIKE ? OR reason LIKE ?";
    sql += " ORDER BY date, time;";

    sqlite3_stmt* s = nullptr;
    sqlite3_prepare_v2(db_, sql.c_str(), -1, &s, nullptr);
    if (!search.empty()) {
        std::string like = "%" + search + "%";
        bindText(s, 1, like); bindText(s, 2, like); bindText(s, 3, like);
    }
    std::vector<Appointment> out;
    while (sqlite3_step(s) == SQLITE_ROW) {
        out.push_back({sqlite3_column_int(s,0), sqlite3_column_int(s,1),
                       sqlite3_column_int(s,2), colText(s,3), colText(s,4),
                       colText(s,5), colText(s,6)});
    }
    sqlite3_finalize(s);
    return out;
}

// ============================================================================
// Analytics: patient/doctor stats
// ============================================================================

void Hospital::printAnalytics() {
    std::vector<Doctor>      doctors = listDoctors();
    std::vector<Appointment> appts   = listAppointments();

    std::map<int, std::string>      doctorName, doctorDept;
    for (const Doctor& d : doctors) {
        doctorName[d.id()] = d.name();
        doctorDept[d.id()] = d.department();
    }

    std::map<int, int>              apptsPerDoctor;
    std::map<int, std::vector<int>> patientsPerDoctor;
    std::map<std::string, int>      byStatus, byDepartment;
    for (const Appointment& a : appts) {
        apptsPerDoctor[a.doctorId]++;
        patientsPerDoctor[a.doctorId].push_back(a.patientId);
        byStatus[a.status]++;
        byDepartment[doctorDept.count(a.doctorId) ? doctorDept[a.doctorId] : "Unknown"]++;
    }

    std::cout << "\n===== Analytics =====\n"
              << "Total patients:     " << count("patients") << "\n"
              << "Total doctors:      " << count("doctors") << "\n"
              << "Total appointments: " << appts.size() << "\n";

    std::cout << "\nAppointments per doctor:\n";
    int busiestId = -1, busiestCount = -1;
    for (const Doctor& d : doctors) {
        int c = apptsPerDoctor.count(d.id()) ? apptsPerDoctor[d.id()] : 0;
        std::vector<int>& ps = patientsPerDoctor[d.id()];
        std::sort(ps.begin(), ps.end());
        int unique = static_cast<int>(
            std::distance(ps.begin(), std::unique(ps.begin(), ps.end())));
        std::cout << "  " << d.name() << ": " << c << " appt(s), "
                  << unique << " unique patient(s)\n";
        if (c > busiestCount) { busiestCount = c; busiestId = d.id(); }
    }
    if (busiestId != -1 && busiestCount > 0)
        std::cout << "Busiest doctor:     " << doctorName[busiestId]
                  << " (" << busiestCount << " appointments)\n";

    std::cout << "\nAppointments by status:\n";
    for (const auto& kv : byStatus)
        std::cout << "  " << kv.first << ": " << kv.second << "\n";

    std::cout << "\nAppointments by department:\n";
    for (const auto& kv : byDepartment)
        std::cout << "  " << kv.first << ": " << kv.second << "\n";
    std::cout << "=====================\n\n";
}

// ============================================================================
// CSV export
// ============================================================================

int Hospital::exportPatientsCsv(const std::string& path) {
    std::ofstream out(path.c_str());
    if (!out) throw std::runtime_error("Cannot write to '" + path + "'");
    out << "id,name,email,phone,age,gender,notes\n";
    std::vector<Patient> rows = listPatients();
    for (const Patient& p : rows)
        out << p.id() << "," << csv(p.name()) << "," << csv(p.email()) << ","
            << csv(p.phone()) << "," << p.age() << "," << csv(p.gender()) << ","
            << csv(p.notes()) << "\n";
    return static_cast<int>(rows.size());
}

int Hospital::exportDoctorsCsv(const std::string& path) {
    std::ofstream out(path.c_str());
    if (!out) throw std::runtime_error("Cannot write to '" + path + "'");
    out << "id,name,email,phone,specialization,department\n";
    std::vector<Doctor> rows = listDoctors();
    for (const Doctor& d : rows)
        out << d.id() << "," << csv(d.name()) << "," << csv(d.email()) << ","
            << csv(d.phone()) << "," << csv(d.specialization()) << ","
            << csv(d.department()) << "\n";
    return static_cast<int>(rows.size());
}

int Hospital::exportAppointmentsCsv(const std::string& path) {
    std::ofstream out(path.c_str());
    if (!out) throw std::runtime_error("Cannot write to '" + path + "'");
    out << "id,patient_id,doctor_id,date,time,status,reason\n";
    std::vector<Appointment> rows = listAppointments();
    for (const Appointment& a : rows)
        out << a.id << "," << a.patientId << "," << a.doctorId << ","
            << csv(a.date) << "," << csv(a.time) << "," << csv(a.status) << ","
            << csv(a.reason) << "\n";
    return static_cast<int>(rows.size());
}

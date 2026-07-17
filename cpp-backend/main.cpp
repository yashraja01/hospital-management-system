// Hospital Management System -- C++ OOP command-line engine.
//
// The core backend: it owns the SQLite database directly and exposes a simple
// menu for front-desk operations (add / list / search / analytics / export).
// The Flask API later reads the very same database file.
//
// Run it from inside the cpp-backend/ folder so the ../data and ../db relative
// paths line up (build.bat does this for you).

#include <iostream>
#include <string>
#include <vector>

#include "hospital.h"

namespace {

const std::string DB_PATH     = "../data/hospital.db";
const std::string SCHEMA_PATH = "../db/schema.sql";
const std::string SEED_PATH   = "../db/seed.sql";
const std::string EXPORT_DIR  = "../data/";

std::string prompt(const std::string& label) {
    std::cout << label;
    std::string line;
    std::getline(std::cin, line);
    return line;
}

// read an integer, re-prompting until valid; returns 0 if input ends (EOF)
int promptInt(const std::string& label) {
    while (true) {
        std::string line = prompt(label);
        if (!std::cin) return 0;
        try {
            std::size_t pos = 0;
            int value = std::stoi(line, &pos);
            if (pos == line.size()) return value;
        } catch (...) { /* retry */ }
        std::cout << "  Please enter a whole number.\n";
    }
}

void listPatients(Hospital& h, const std::string& search = "") {
    std::vector<Patient> rows = h.listPatients(search);
    std::cout << "\n" << rows.size() << " patient(s):\n";
    for (const Patient& p : rows) p.display();
    std::cout << "\n";
}

void listDoctors(Hospital& h, const std::string& search = "") {
    std::vector<Doctor> rows = h.listDoctors(search);
    std::cout << "\n" << rows.size() << " doctor(s):\n";
    for (const Doctor& d : rows) d.display();
    std::cout << "\n";
}

void listAppointments(Hospital& h, const std::string& search = "") {
    std::vector<Appointment> rows = h.listAppointments(search);
    std::cout << "\n" << rows.size() << " appointment(s):\n";
    for (const Appointment& a : rows) a.display();
    std::cout << "\n";
}

void addPatient(Hospital& h) {
    std::string name   = prompt("  Name: ");
    std::string email  = prompt("  Email: ");
    std::string phone  = prompt("  Phone: ");
    int         age    = promptInt("  Age: ");
    std::string gender = prompt("  Gender: ");
    std::string notes  = prompt("  Notes (optional): ");
    std::cout << "  Added patient #" << h.addPatient(name, email, phone, age, gender, notes) << ".\n";
}

void addDoctor(Hospital& h) {
    std::string name  = prompt("  Name: ");
    std::string email = prompt("  Email: ");
    std::string phone = prompt("  Phone: ");
    std::string spec  = prompt("  Specialization: ");
    std::string dept  = prompt("  Department: ");
    std::cout << "  Added doctor #" << h.addDoctor(name, email, phone, spec, dept) << ".\n";
}

void addAppointment(Hospital& h) {
    int patientId = promptInt("  Patient id: ");
    int doctorId  = promptInt("  Doctor id: ");
    std::string date   = prompt("  Date (YYYY-MM-DD): ");
    std::string time   = prompt("  Time (HH:MM): ");
    std::string status = prompt("  Status [Scheduled]: ");
    if (status.empty()) status = "Scheduled";
    std::string reason = prompt("  Reason (optional): ");
    std::cout << "  Added appointment #"
              << h.addAppointment(patientId, doctorId, date, time, status, reason) << ".\n";
}

void exportAll(Hospital& h) {
    int p = h.exportPatientsCsv(EXPORT_DIR + "patients.csv");
    int d = h.exportDoctorsCsv(EXPORT_DIR + "doctors.csv");
    int a = h.exportAppointmentsCsv(EXPORT_DIR + "appointments.csv");
    std::cout << "  Exported " << p << " patients, " << d << " doctors, "
              << a << " appointments to " << EXPORT_DIR << "*.csv\n";
}

void printMenu() {
    std::cout <<
        "\n==== Hospital Management System ====\n"
        "  1) List patients          7) Add patient\n"
        "  2) List doctors           8) Add doctor\n"
        "  3) List appointments      9) Add appointment\n"
        "  4) Search patients       10) Analytics\n"
        "  5) Search doctors        11) Export all to CSV\n"
        "  6) Search appointments    0) Exit\n"
        "Choice: ";
}

} // namespace

int main() {
    try {
        Hospital hospital(DB_PATH);
        hospital.initialize(SCHEMA_PATH, SEED_PATH);
        std::cout << "Database ready at " << DB_PATH << "\n";

        while (true) {
            printMenu();
            std::string choice = prompt("");
            if (!std::cin) { std::cout << "\nInput ended.\n"; break; }
            // Each action is wrapped so a bad input just prints a message and
            // returns to the menu instead of crashing the program.
            try {
                if      (choice == "1") listPatients(hospital);
                else if (choice == "2") listDoctors(hospital);
                else if (choice == "3") listAppointments(hospital);
                else if (choice == "4") listPatients(hospital, prompt("  Search patients: "));
                else if (choice == "5") listDoctors(hospital, prompt("  Search doctors: "));
                else if (choice == "6") listAppointments(hospital, prompt("  Search appointments: "));
                else if (choice == "7") addPatient(hospital);
                else if (choice == "8") addDoctor(hospital);
                else if (choice == "9") addAppointment(hospital);
                else if (choice == "10") hospital.printAnalytics();
                else if (choice == "11") exportAll(hospital);
                else if (choice == "0") { std::cout << "Goodbye.\n"; break; }
                else std::cout << "  Unknown option.\n";
            } catch (const std::exception& e) {
                std::cout << "  Error: " << e.what() << "\n";
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "Fatal: " << e.what() << "\n";   // couldn't open DB / schema
        return 1;
    }
    return 0;
}

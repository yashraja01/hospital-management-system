#ifndef HOSPITAL_H
#define HOSPITAL_H

#include <string>
#include <vector>
#include "sqlite3.h"

// ---- Domain model (the OOP part) -------------------------------------------

// Abstract base class: the contact fields every person in the system shares.
// role() is pure virtual, so Person can't be instantiated on its own -- only a
// concrete Patient or Doctor. display() is virtual so each subclass can extend
// it (runtime polymorphism).
class Person {
protected:
    int         id_;
    std::string name_, email_, phone_;

public:
    Person(int id, std::string name, std::string email, std::string phone)
        : id_(id), name_(std::move(name)),
          email_(std::move(email)), phone_(std::move(phone)) {}
    virtual ~Person() = default;

    int                id()    const { return id_; }
    const std::string& name()  const { return name_; }
    const std::string& email() const { return email_; }
    const std::string& phone() const { return phone_; }

    virtual std::string role()    const = 0;   // "Patient" / "Doctor"
    virtual void        display() const;       // one-line summary to stdout
};

// A Patient is-a Person plus a few front-desk fields.
class Patient : public Person {
    int         age_;
    std::string gender_, notes_;

public:
    Patient(int id, std::string name, std::string email, std::string phone,
            int age, std::string gender, std::string notes)
        : Person(id, std::move(name), std::move(email), std::move(phone)),
          age_(age), gender_(std::move(gender)), notes_(std::move(notes)) {}

    int                age()    const { return age_; }
    const std::string& gender() const { return gender_; }
    const std::string& notes()  const { return notes_; }

    std::string role()    const override { return "Patient"; }
    void        display() const override;
};

// A Doctor is-a Person plus a specialization and department.
class Doctor : public Person {
    std::string specialization_, department_;

public:
    Doctor(int id, std::string name, std::string email, std::string phone,
           std::string specialization, std::string department)
        : Person(id, std::move(name), std::move(email), std::move(phone)),
          specialization_(std::move(specialization)),
          department_(std::move(department)) {}

    const std::string& specialization() const { return specialization_; }
    const std::string& department()     const { return department_; }

    std::string role()    const override { return "Doctor"; }
    void        display() const override;
};

// A plain record linking a patient to a doctor at a date/time.
struct Appointment {
    int         id, patientId, doctorId;
    std::string date, time, status, reason;
    void display() const;
};

// ---- Data access + service layer -------------------------------------------

// Owns the SQLite connection (RAII: opened in the constructor, closed in the
// destructor, so it can never leak) and holds every operation the app needs:
// validated inserts, searchable reads, analytics, and CSV export. Copying is
// disabled so the handle has exactly one owner.
class Hospital {
    sqlite3* db_ = nullptr;

public:
    explicit Hospital(const std::string& dbPath);   // opens; throws on failure
    ~Hospital();                                     // closes
    Hospital(const Hospital&)            = delete;
    Hospital& operator=(const Hospital&) = delete;

    // Create tables (if missing) and load sample data on a fresh database.
    void initialize(const std::string& schemaPath, const std::string& seedPath);

    // Create -- each validates its input first and throws on bad data.
    int addPatient(const std::string& name, const std::string& email,
                   const std::string& phone, int age,
                   const std::string& gender, const std::string& notes);
    int addDoctor(const std::string& name, const std::string& email,
                  const std::string& phone, const std::string& specialization,
                  const std::string& department);
    int addAppointment(int patientId, int doctorId, const std::string& date,
                       const std::string& time, const std::string& status,
                       const std::string& reason);

    // Read -- optional case-insensitive substring search.
    std::vector<Patient>     listPatients(const std::string& search = "");
    std::vector<Doctor>      listDoctors(const std::string& search = "");
    std::vector<Appointment> listAppointments(const std::string& search = "");

    // Patient/doctor analytics, printed to stdout.
    void printAnalytics();

    // CSV export -- writes a file, returns the number of rows written.
    int exportPatientsCsv(const std::string& path);
    int exportDoctorsCsv(const std::string& path);
    int exportAppointmentsCsv(const std::string& path);

private:
    int  count(const std::string& table);
    bool rowExists(const std::string& table, int id);
    bool doctorBusy(int doctorId, const std::string& date, const std::string& time);
};

#endif // HOSPITAL_H

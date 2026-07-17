"""Flask REST API for the Hospital Management System.

A thin web layer over the shared SQLite database. It exposes JSON endpoints for
the React frontend: list/search/filter, create (validated), analytics, and CSV
export. Every query is parameterized -- no string-built SQL -- so user input
can't be used for SQL injection.

Run:  python app.py   (serves on http://localhost:5000)
"""

import csv
import io

from flask import Flask, jsonify, request, Response
from flask_cors import CORS

import db
from validation import validate_patient, validate_doctor, validate_appointment

app = Flask(__name__)
CORS(app)          # allow the React dev server (localhost:5173) to call us
db.init_db()       # make sure tables + sample data exist on startup


# --- error handling ---------------------------------------------------------

@app.errorhandler(ValueError)
def handle_validation_error(err):
    # any ValueError raised while handling a request becomes a clean 400
    return jsonify(error=str(err)), 400


# --- health -----------------------------------------------------------------

@app.get("/api/health")
def health():
    return jsonify(status="ok")


# --- patients ---------------------------------------------------------------

@app.get("/api/patients")
def list_patients():
    search = request.args.get("search", "").strip()
    conn = db.get_connection()
    try:
        sql = "SELECT * FROM patients"
        params = []
        if search:
            sql += " WHERE name LIKE ? OR email LIKE ?"
            like = f"%{search}%"
            params += [like, like]
        sql += " ORDER BY id"
        rows = conn.execute(sql, params).fetchall()
    finally:
        conn.close()
    return jsonify(db.rows_to_dicts(rows))


@app.post("/api/patients")
def create_patient():
    p = validate_patient(request.get_json(force=True, silent=True) or {})
    conn = db.get_connection()
    try:
        cur = conn.execute(
            "INSERT INTO patients (name, email, phone, age, gender, notes) "
            "VALUES (?, ?, ?, ?, ?, ?)",
            (p["name"], p["email"], p["phone"], p["age"], p["gender"], p["notes"]),
        )
        conn.commit()
        new_id = cur.lastrowid
    finally:
        conn.close()
    return jsonify(id=new_id, **p), 201


# --- doctors ----------------------------------------------------------------

@app.get("/api/doctors")
def list_doctors():
    search = request.args.get("search", "").strip()
    department = request.args.get("department", "").strip()
    conn = db.get_connection()
    try:
        sql = "SELECT * FROM doctors"
        clauses, params = [], []
        if search:
            clauses.append("(name LIKE ? OR specialization LIKE ?)")
            like = f"%{search}%"
            params += [like, like]
        if department:
            clauses.append("department = ?")
            params.append(department)
        if clauses:
            sql += " WHERE " + " AND ".join(clauses)
        sql += " ORDER BY id"
        rows = conn.execute(sql, params).fetchall()
    finally:
        conn.close()
    return jsonify(db.rows_to_dicts(rows))


@app.post("/api/doctors")
def create_doctor():
    d = validate_doctor(request.get_json(force=True, silent=True) or {})
    conn = db.get_connection()
    try:
        cur = conn.execute(
            "INSERT INTO doctors (name, email, phone, specialization, department) "
            "VALUES (?, ?, ?, ?, ?)",
            (d["name"], d["email"], d["phone"], d["specialization"], d["department"]),
        )
        conn.commit()
        new_id = cur.lastrowid
    finally:
        conn.close()
    return jsonify(id=new_id, **d), 201


# --- appointments -----------------------------------------------------------

@app.get("/api/appointments")
def list_appointments():
    search = request.args.get("search", "").strip()
    status = request.args.get("status", "").strip()
    doctor_id = request.args.get("doctor_id", "").strip()
    conn = db.get_connection()
    try:
        # join in the names so the frontend can show them without extra calls
        sql = (
            "SELECT a.id, a.patient_id, a.doctor_id, a.date, a.time, a.status, "
            "       a.reason, p.name AS patient_name, d.name AS doctor_name, "
            "       d.department AS department "
            "FROM appointments a "
            "JOIN patients p ON p.id = a.patient_id "
            "JOIN doctors  d ON d.id = a.doctor_id"
        )
        clauses, params = [], []
        if search:
            clauses.append("(a.status LIKE ? OR a.reason LIKE ? OR a.date LIKE ?)")
            like = f"%{search}%"
            params += [like, like, like]
        if status:
            clauses.append("a.status = ?")
            params.append(status)
        if doctor_id:
            clauses.append("a.doctor_id = ?")
            params.append(doctor_id)
        if clauses:
            sql += " WHERE " + " AND ".join(clauses)
        sql += " ORDER BY a.date, a.time"
        rows = conn.execute(sql, params).fetchall()
    finally:
        conn.close()
    return jsonify(db.rows_to_dicts(rows))


@app.post("/api/appointments")
def create_appointment():
    a = validate_appointment(request.get_json(force=True, silent=True) or {})
    conn = db.get_connection()
    try:
        # referential + business-rule checks (mirrors the C++ engine)
        if not conn.execute("SELECT 1 FROM patients WHERE id = ?",
                            (a["patient_id"],)).fetchone():
            raise ValueError(f"No patient with id {a['patient_id']}")
        if not conn.execute("SELECT 1 FROM doctors WHERE id = ?",
                            (a["doctor_id"],)).fetchone():
            raise ValueError(f"No doctor with id {a['doctor_id']}")
        if conn.execute(
            "SELECT 1 FROM appointments WHERE doctor_id = ? AND date = ? AND time = ?",
            (a["doctor_id"], a["date"], a["time"]),
        ).fetchone():
            raise ValueError(
                f"Doctor {a['doctor_id']} is already booked at {a['date']} {a['time']}")

        cur = conn.execute(
            "INSERT INTO appointments (patient_id, doctor_id, date, time, status, reason) "
            "VALUES (?, ?, ?, ?, ?, ?)",
            (a["patient_id"], a["doctor_id"], a["date"], a["time"], a["status"], a["reason"]),
        )
        conn.commit()
        new_id = cur.lastrowid
    finally:
        conn.close()
    return jsonify(id=new_id, **a), 201


# --- analytics --------------------------------------------------------------

@app.get("/api/analytics")
def analytics():
    conn = db.get_connection()
    try:
        totals = {
            "patients": conn.execute("SELECT COUNT(*) AS n FROM patients").fetchone()["n"],
            "doctors": conn.execute("SELECT COUNT(*) AS n FROM doctors").fetchone()["n"],
            "appointments": conn.execute("SELECT COUNT(*) AS n FROM appointments").fetchone()["n"],
        }
        per_doctor = db.rows_to_dicts(conn.execute(
            "SELECT d.id AS doctor_id, d.name AS doctor_name, "
            "       COUNT(a.id) AS appointments, "
            "       COUNT(DISTINCT a.patient_id) AS unique_patients "
            "FROM doctors d LEFT JOIN appointments a ON a.doctor_id = d.id "
            "GROUP BY d.id ORDER BY appointments DESC, d.name"
        ).fetchall())
        by_status = db.rows_to_dicts(conn.execute(
            "SELECT status, COUNT(*) AS count FROM appointments "
            "GROUP BY status ORDER BY status"
        ).fetchall())
        by_department = db.rows_to_dicts(conn.execute(
            "SELECT d.department AS department, COUNT(a.id) AS count "
            "FROM appointments a JOIN doctors d ON d.id = a.doctor_id "
            "GROUP BY d.department ORDER BY count DESC, d.department"
        ).fetchall())
    finally:
        conn.close()

    busiest = per_doctor[0] if per_doctor and per_doctor[0]["appointments"] > 0 else None
    return jsonify(totals=totals, per_doctor=per_doctor,
                   by_status=by_status, by_department=by_department,
                   busiest_doctor=busiest)


# --- CSV export -------------------------------------------------------------

_EXPORTS = {
    "patients": ("SELECT id, name, email, phone, age, gender, notes FROM patients ORDER BY id",
                 ["id", "name", "email", "phone", "age", "gender", "notes"]),
    "doctors": ("SELECT id, name, email, phone, specialization, department FROM doctors ORDER BY id",
                ["id", "name", "email", "phone", "specialization", "department"]),
    "appointments": ("SELECT id, patient_id, doctor_id, date, time, status, reason "
                     "FROM appointments ORDER BY date, time",
                     ["id", "patient_id", "doctor_id", "date", "time", "status", "reason"]),
}


@app.get("/api/export/<name>.csv")
def export_csv(name):
    if name not in _EXPORTS:
        raise ValueError(f"Unknown export '{name}'")
    sql, header = _EXPORTS[name]

    conn = db.get_connection()
    try:
        rows = conn.execute(sql).fetchall()
    finally:
        conn.close()

    buffer = io.StringIO()
    writer = csv.writer(buffer)
    writer.writerow(header)
    for r in rows:
        writer.writerow([r[c] for c in header])

    return Response(
        buffer.getvalue(),
        mimetype="text/csv",
        headers={"Content-Disposition": f"attachment; filename={name}.csv"},
    )


if __name__ == "__main__":
    app.run(host="127.0.0.1", port=5000, debug=True)

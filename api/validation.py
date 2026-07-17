"""Input validation for the API.

These rules deliberately mirror the C++ Validator so that a record rejected by
the CLI is rejected by the web layer too. Each function raises ValueError with a
human-readable message; app.py turns that into a 400 response.
"""

import re

_EMAIL_RE = re.compile(r"^[^@\s]+@[^@\s]+\.[^@\s]+$")
_DATE_RE = re.compile(r"^\d{4}-\d{2}-\d{2}$")
_TIME_RE = re.compile(r"^\d{2}:\d{2}$")

_DAYS_IN_MONTH = [31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31]


def _require(condition, message):
    if not condition:
        raise ValueError(message)


def _is_real_date(value):
    if not _DATE_RE.match(value):
        return False
    year, month, day = int(value[0:4]), int(value[5:7]), int(value[8:10])
    if not 1 <= month <= 12:
        return False
    dim = _DAYS_IN_MONTH[month - 1]
    if month == 2 and (year % 4 == 0 and year % 100 != 0 or year % 400 == 0):
        dim = 29
    return 1 <= day <= dim


def _is_valid_time(value):
    if not _TIME_RE.match(value):
        return False
    hh, mm = int(value[0:2]), int(value[3:5])
    return 0 <= hh <= 23 and 0 <= mm <= 59


def validate_patient(data):
    """Return a cleaned patient dict or raise ValueError."""
    name = str(data.get("name", "")).strip()
    email = str(data.get("email", "")).strip()
    phone = str(data.get("phone", "")).strip()
    gender = str(data.get("gender", "")).strip()
    notes = str(data.get("notes", "")).strip()

    _require(name, "Name cannot be empty")
    _require(_EMAIL_RE.match(email), f"'{email}' is not a valid email address")
    _require(phone.isdigit() and 7 <= len(phone) <= 15,
             "Phone must be 7-15 digits")
    try:
        age = int(data.get("age"))
    except (TypeError, ValueError):
        raise ValueError("Age must be a whole number")
    _require(0 <= age <= 120, "Age must be between 0 and 120")
    _require(gender, "Gender cannot be empty")

    return {"name": name, "email": email, "phone": phone,
            "age": age, "gender": gender, "notes": notes}


def validate_doctor(data):
    name = str(data.get("name", "")).strip()
    email = str(data.get("email", "")).strip()
    phone = str(data.get("phone", "")).strip()
    specialization = str(data.get("specialization", "")).strip()
    department = str(data.get("department", "")).strip()

    _require(name, "Name cannot be empty")
    _require(_EMAIL_RE.match(email), f"'{email}' is not a valid email address")
    _require(phone.isdigit() and 7 <= len(phone) <= 15,
             "Phone must be 7-15 digits")
    _require(specialization, "Specialization cannot be empty")
    _require(department, "Department cannot be empty")

    return {"name": name, "email": email, "phone": phone,
            "specialization": specialization, "department": department}


def validate_appointment(data):
    try:
        patient_id = int(data.get("patient_id"))
        doctor_id = int(data.get("doctor_id"))
    except (TypeError, ValueError):
        raise ValueError("patient_id and doctor_id must be numbers")

    date = str(data.get("date", "")).strip()
    time = str(data.get("time", "")).strip()
    status = str(data.get("status", "")).strip() or "Scheduled"
    reason = str(data.get("reason", "")).strip()

    _require(_is_real_date(date),
             f"Date must be a real date in YYYY-MM-DD format (got '{date}')")
    _require(_is_valid_time(time),
             f"Time must be in HH:MM 24-hour format (got '{time}')")

    return {"patient_id": patient_id, "doctor_id": doctor_id, "date": date,
            "time": time, "status": status, "reason": reason}

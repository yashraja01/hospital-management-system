# Hospital Management System

A small full-stack project I built to manage patients, doctors, and appointments.
The core is a C++ program that does the actual OOP and talks to a SQLite database.
On top of that there's a Flask API and a React frontend so you can do the same
things from a browser instead of a terminal.

I built it mostly to have one project that touches the whole stack — a compiled
language with real classes, a database, a REST API, and a UI — and to keep the
fundamentals visible rather than hidden behind a framework.

## What it does

- Add, list, search, and filter patients, doctors, and appointments
- Validates input on the way in (email format, phone, real calendar dates,
  age range) and won't let you double-book a doctor for the same date and time
- Exports any of the three tables to CSV
- Shows some basic analytics: appointments per doctor, unique patients per
  doctor, the busiest doctor, and breakdowns by status and department

## How it's put together

There's one SQLite database file, `data/hospital.db`, and everything reads and
writes it:

```
  React (browser)  ->  Flask API  ->  data/hospital.db  <-  C++ command-line app
```

The C++ side is the part I care about most — it's where the OOP lives: a `Person`
base class with `Patient` and `Doctor` subclasses (inheritance + a polymorphic
`display()`), and a `Hospital` class that owns the SQLite connection with RAII
and holds the validated inserts, searches, analytics, and CSV export. The Flask
API is deliberately thin: it's just a web-friendly door into the same database
so the React app has something to call. The schema is defined once in
`db/schema.sql` and both sides run it, so they can't drift apart.

SQLite is bundled as source (the official "amalgamation", `sqlite3.c`/`sqlite3.h`)
so the C++ build has no external database library to install.

## Layout

```
db/            schema.sql + seed.sql  (shared by both backends)
data/          hospital.db and CSV exports get created here at runtime
cpp-backend/   the C++ OOP engine + bundled SQLite
api/           Flask REST API
frontend/      React app (Vite)
```

## Running it (Windows)

You need g++ (MinGW), Python 3, and Node. Three parts, three terminals.

**1. C++ engine**

```
cd cpp-backend
build.bat
hospital.exe
```

First run creates and seeds the database. It's a menu — add records, search,
run analytics, export CSV. This alone is a complete app; the web layer is optional.

**2. Flask API**

```
cd api
python -m venv .venv
.venv\Scripts\activate
pip install -r requirements.txt
python app.py
```

Serves on http://localhost:5000. Try http://localhost:5000/api/patients.

**3. React frontend**

```
cd frontend
npm install
npm run dev
```

Open http://localhost:5173. The dev server proxies `/api` to Flask, so make sure
Flask is running too.

## Things I'd add if I kept going

- Edit and delete, not just add and read
- Auth, so it's not wide open
- Real tests instead of me poking at it by hand
- A proper migration story instead of "run schema.sql if the file's missing"

The point of this one was breadth and clean fundamentals, so I stopped here.

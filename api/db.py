"""Database helpers for the Flask API.

The API talks to the *same* SQLite file the C++ engine uses. It doesn't own a
separate copy of the schema -- it runs the shared db/schema.sql (and seeds from
db/seed.sql) if the database file doesn't exist yet, so both backends always
agree on the structure.
"""

import os
import sqlite3

# resolve paths relative to this file, not the current working directory,
# so `flask run` works no matter where it's launched from
_HERE = os.path.dirname(os.path.abspath(__file__))
_ROOT = os.path.dirname(_HERE)

DB_PATH = os.path.join(_ROOT, "data", "hospital.db")
SCHEMA_PATH = os.path.join(_ROOT, "db", "schema.sql")
SEED_PATH = os.path.join(_ROOT, "db", "seed.sql")


def get_connection():
    """Open a connection with dict-like rows and foreign keys enforced."""
    conn = sqlite3.connect(DB_PATH)
    conn.row_factory = sqlite3.Row          # rows behave like dicts
    conn.execute("PRAGMA foreign_keys = ON;")
    return conn


def init_db():
    """Create the tables (and load sample data) if the DB doesn't exist yet."""
    os.makedirs(os.path.dirname(DB_PATH), exist_ok=True)
    fresh = not os.path.exists(DB_PATH)

    conn = get_connection()
    try:
        with open(SCHEMA_PATH, "r", encoding="utf-8") as f:
            conn.executescript(f.read())

        # only seed a brand-new database, and only if it's empty
        row = conn.execute("SELECT COUNT(*) AS n FROM patients").fetchone()
        if fresh or row["n"] == 0:
            with open(SEED_PATH, "r", encoding="utf-8") as f:
                conn.executescript(f.read())
        conn.commit()
    finally:
        conn.close()


def rows_to_dicts(rows):
    """Turn a list of sqlite3.Row into plain dicts for JSON serialization."""
    return [dict(r) for r in rows]

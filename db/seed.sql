-- Sample data so the app has something to show on first run.
-- Applied once (right after schema.sql) when the database is first created.

INSERT INTO doctors (name, email, phone, specialization, department) VALUES
    ('Dr. Aisha Khan',     'aisha.khan@hospital.org',   '9876543210', 'Cardiologist',   'Cardiology'),
    ('Dr. Rohan Mehta',    'rohan.mehta@hospital.org',  '9876543211', 'Neurologist',    'Neurology'),
    ('Dr. Sara Iyer',      'sara.iyer@hospital.org',    '9876543212', 'Pediatrician',   'Pediatrics'),
    ('Dr. Vikram Patel',   'vikram.patel@hospital.org', '9876543213', 'Orthopedic',     'Orthopedics'),
    ('Dr. Neha Sharma',    'neha.sharma@hospital.org',  '9876543214', 'Dermatologist',  'Dermatology');

INSERT INTO patients (name, email, phone, age, gender, notes) VALUES
    ('Arjun Rao',      'arjun.rao@example.com',    '9811100001', 34, 'Male',   'Chest pain, follow-up'),
    ('Meera Nair',     'meera.nair@example.com',   '9811100002', 28, 'Female', 'Migraine history'),
    ('Kabir Singh',    'kabir.singh@example.com',  '9811100003',  7, 'Male',   'Routine child checkup'),
    ('Priya Desai',    'priya.desai@example.com',  '9811100004', 52, 'Female', 'Knee pain'),
    ('Rahul Verma',    'rahul.verma@example.com',  '9811100005', 41, 'Male',   'Skin rash'),
    ('Ananya Gupta',   'ananya.gupta@example.com', '9811100006', 19, 'Female', 'General consultation');

INSERT INTO appointments (patient_id, doctor_id, date, time, status, reason) VALUES
    (1, 1, '2026-07-20', '09:00', 'Scheduled', 'Chest pain evaluation'),
    (2, 2, '2026-07-20', '10:30', 'Scheduled', 'Recurring migraines'),
    (3, 3, '2026-07-21', '11:00', 'Completed', 'Annual checkup'),
    (4, 4, '2026-07-21', '14:00', 'Scheduled', 'Knee X-ray review'),
    (5, 5, '2026-07-22', '09:30', 'Cancelled', 'Rash consultation'),
    (6, 1, '2026-07-22', '15:00', 'Scheduled', 'Palpitations'),
    (1, 2, '2026-07-23', '09:00', 'Scheduled', 'Neuro referral');

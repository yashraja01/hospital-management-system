import { useState } from 'react'
import PatientsView from './components/PatientsView.jsx'
import DoctorsView from './components/DoctorsView.jsx'
import AppointmentsView from './components/AppointmentsView.jsx'
import AnalyticsView from './components/AnalyticsView.jsx'

const TABS = [
  { id: 'patients', label: 'Patients', View: PatientsView },
  { id: 'doctors', label: 'Doctors', View: DoctorsView },
  { id: 'appointments', label: 'Appointments', View: AppointmentsView },
  { id: 'analytics', label: 'Analytics', View: AnalyticsView },
]

export default function App() {
  const [active, setActive] = useState('patients')
  const ActiveView = TABS.find((t) => t.id === active).View

  return (
    <div className="app">
      <header>
        <h1>Hospital Management System</h1>
        <p className="subtitle">React frontend · Flask API · shared SQLite database</p>
      </header>

      <nav className="tabs">
        {TABS.map((t) => (
          <button
            key={t.id}
            className={t.id === active ? 'tab active' : 'tab'}
            onClick={() => setActive(t.id)}
          >
            {t.label}
          </button>
        ))}
      </nav>

      <main>
        <ActiveView />
      </main>
    </div>
  )
}

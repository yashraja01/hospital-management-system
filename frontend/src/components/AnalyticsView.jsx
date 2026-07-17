import { useEffect, useState } from 'react'
import { api } from '../api.js'

export default function AnalyticsView() {
  const [data, setData] = useState(null)
  const [error, setError] = useState('')

  useEffect(() => {
    api.getAnalytics().then(setData).catch((e) => setError(e.message))
  }, [])

  if (error) return <p className="error">{error}</p>
  if (!data) return <p>Loading analytics…</p>

  const maxPerDoctor = Math.max(1, ...data.per_doctor.map((d) => d.appointments))

  return (
    <section className="analytics">
      <div className="cards">
        <Card label="Patients" value={data.totals.patients} />
        <Card label="Doctors" value={data.totals.doctors} />
        <Card label="Appointments" value={data.totals.appointments} />
        <Card label="Busiest doctor"
              value={data.busiest_doctor ? data.busiest_doctor.doctor_name : '—'}
              small />
      </div>

      <h3>Appointments per doctor</h3>
      <div className="bars">
        {data.per_doctor.map((d) => (
          <div className="bar-row" key={d.doctor_id}>
            <span className="bar-label">{d.doctor_name}</span>
            <span className="bar-track">
              <span className="bar-fill" style={{ width: `${(d.appointments / maxPerDoctor) * 100}%` }} />
            </span>
            <span className="bar-value">
              {d.appointments} appt · {d.unique_patients} patient(s)
            </span>
          </div>
        ))}
      </div>

      <div className="two-col">
        <div>
          <h3>By status</h3>
          <ul className="stat-list">
            {data.by_status.map((s) => (
              <li key={s.status}><span>{s.status}</span><strong>{s.count}</strong></li>
            ))}
          </ul>
        </div>
        <div>
          <h3>By department</h3>
          <ul className="stat-list">
            {data.by_department.map((d) => (
              <li key={d.department}><span>{d.department}</span><strong>{d.count}</strong></li>
            ))}
          </ul>
        </div>
      </div>
    </section>
  )
}

function Card({ label, value, small }) {
  return (
    <div className="card">
      <div className={small ? 'card-value small' : 'card-value'}>{value}</div>
      <div className="card-label">{label}</div>
    </div>
  )
}

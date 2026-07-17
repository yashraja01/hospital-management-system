import { useEffect, useState } from 'react'
import { api, exportUrl } from '../api.js'

const STATUSES = ['Scheduled', 'Completed', 'Cancelled']
const EMPTY = {
  patient_id: '', doctor_id: '', date: '', time: '', status: 'Scheduled', reason: '',
}

export default function AppointmentsView() {
  const [appointments, setAppointments] = useState([])
  const [search, setSearch] = useState('')
  const [status, setStatus] = useState('')
  const [form, setForm] = useState(EMPTY)
  const [error, setError] = useState('')
  const [loading, setLoading] = useState(false)

  async function load(term = search, st = status) {
    setLoading(true)
    try {
      setAppointments(await api.getAppointments(term, st))
      setError('')
    } catch (e) {
      setError(e.message)
    } finally {
      setLoading(false)
    }
  }

  useEffect(() => { load('', '') }, [])

  function update(field, value) {
    setForm((f) => ({ ...f, [field]: value }))
  }

  async function submit(e) {
    e.preventDefault()
    try {
      await api.createAppointment({
        ...form,
        patient_id: Number(form.patient_id),
        doctor_id: Number(form.doctor_id),
      })
      setForm(EMPTY)
      setError('')
      load('', status)
    } catch (e) {
      setError(e.message)
    }
  }

  return (
    <section>
      <div className="toolbar">
        <form onSubmit={(e) => { e.preventDefault(); load() }} className="search">
          <input
            placeholder="Search reason, date or status…"
            value={search}
            onChange={(e) => setSearch(e.target.value)}
          />
          <select value={status} onChange={(e) => { setStatus(e.target.value); load(search, e.target.value) }}>
            <option value="">All statuses</option>
            {STATUSES.map((s) => <option key={s} value={s}>{s}</option>)}
          </select>
          <button type="submit">Search</button>
          <button type="button" onClick={() => { setSearch(''); setStatus(''); load('', '') }}>Clear</button>
        </form>
        <a className="export" href={exportUrl('appointments')}>Export CSV</a>
      </div>

      {error && <p className="error">{error}</p>}

      <table>
        <thead>
          <tr>
            <th>ID</th><th>Date</th><th>Time</th><th>Patient</th>
            <th>Doctor</th><th>Department</th><th>Status</th><th>Reason</th>
          </tr>
        </thead>
        <tbody>
          {appointments.map((a) => (
            <tr key={a.id}>
              <td>{a.id}</td><td>{a.date}</td><td>{a.time}</td>
              <td>{a.patient_name} <span className="muted">#{a.patient_id}</span></td>
              <td>{a.doctor_name} <span className="muted">#{a.doctor_id}</span></td>
              <td>{a.department}</td>
              <td><span className={`badge ${a.status.toLowerCase()}`}>{a.status}</span></td>
              <td>{a.reason}</td>
            </tr>
          ))}
          {!loading && appointments.length === 0 && (
            <tr><td colSpan="8" className="empty">No appointments found.</td></tr>
          )}
        </tbody>
      </table>

      <form className="add-form" onSubmit={submit}>
        <h3>Book appointment</h3>
        <div className="grid">
          <input placeholder="Patient ID" value={form.patient_id} onChange={(e) => update('patient_id', e.target.value)} />
          <input placeholder="Doctor ID" value={form.doctor_id} onChange={(e) => update('doctor_id', e.target.value)} />
          <input placeholder="Date (YYYY-MM-DD)" value={form.date} onChange={(e) => update('date', e.target.value)} />
          <input placeholder="Time (HH:MM)" value={form.time} onChange={(e) => update('time', e.target.value)} />
          <select value={form.status} onChange={(e) => update('status', e.target.value)}>
            {STATUSES.map((s) => <option key={s} value={s}>{s}</option>)}
          </select>
          <input placeholder="Reason" value={form.reason} onChange={(e) => update('reason', e.target.value)} />
        </div>
        <button type="submit">Book appointment</button>
      </form>
    </section>
  )
}

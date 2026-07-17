import { useEffect, useState } from 'react'
import { api, exportUrl } from '../api.js'

const EMPTY = { name: '', email: '', phone: '', specialization: '', department: '' }

export default function DoctorsView() {
  const [doctors, setDoctors] = useState([])
  const [search, setSearch] = useState('')
  const [department, setDepartment] = useState('')
  const [form, setForm] = useState(EMPTY)
  const [error, setError] = useState('')
  const [loading, setLoading] = useState(false)

  async function load(term = search, dept = department) {
    setLoading(true)
    try {
      setDoctors(await api.getDoctors(term, dept))
      setError('')
    } catch (e) {
      setError(e.message)
    } finally {
      setLoading(false)
    }
  }

  useEffect(() => { load('', '') }, [])

  // unique department list for the filter dropdown, derived from the data
  const departments = [...new Set(doctors.map((d) => d.department))].sort()

  function update(field, value) {
    setForm((f) => ({ ...f, [field]: value }))
  }

  async function submit(e) {
    e.preventDefault()
    try {
      await api.createDoctor(form)
      setForm(EMPTY)
      setError('')
      load('', department)
    } catch (e) {
      setError(e.message)
    }
  }

  return (
    <section>
      <div className="toolbar">
        <form onSubmit={(e) => { e.preventDefault(); load() }} className="search">
          <input
            placeholder="Search name or specialization…"
            value={search}
            onChange={(e) => setSearch(e.target.value)}
          />
          <select value={department} onChange={(e) => { setDepartment(e.target.value); load(search, e.target.value) }}>
            <option value="">All departments</option>
            {departments.map((d) => <option key={d} value={d}>{d}</option>)}
          </select>
          <button type="submit">Search</button>
          <button type="button" onClick={() => { setSearch(''); setDepartment(''); load('', '') }}>Clear</button>
        </form>
        <a className="export" href={exportUrl('doctors')}>Export CSV</a>
      </div>

      {error && <p className="error">{error}</p>}

      <table>
        <thead>
          <tr>
            <th>ID</th><th>Name</th><th>Email</th><th>Phone</th>
            <th>Specialization</th><th>Department</th>
          </tr>
        </thead>
        <tbody>
          {doctors.map((d) => (
            <tr key={d.id}>
              <td>{d.id}</td><td>{d.name}</td><td>{d.email}</td><td>{d.phone}</td>
              <td>{d.specialization}</td><td>{d.department}</td>
            </tr>
          ))}
          {!loading && doctors.length === 0 && (
            <tr><td colSpan="6" className="empty">No doctors found.</td></tr>
          )}
        </tbody>
      </table>

      <form className="add-form" onSubmit={submit}>
        <h3>Add doctor</h3>
        <div className="grid">
          <input placeholder="Name" value={form.name} onChange={(e) => update('name', e.target.value)} />
          <input placeholder="Email" value={form.email} onChange={(e) => update('email', e.target.value)} />
          <input placeholder="Phone" value={form.phone} onChange={(e) => update('phone', e.target.value)} />
          <input placeholder="Specialization" value={form.specialization} onChange={(e) => update('specialization', e.target.value)} />
          <input placeholder="Department" value={form.department} onChange={(e) => update('department', e.target.value)} />
        </div>
        <button type="submit">Add doctor</button>
      </form>
    </section>
  )
}

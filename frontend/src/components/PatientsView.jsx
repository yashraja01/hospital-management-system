import { useEffect, useState } from 'react'
import { api, exportUrl } from '../api.js'

const EMPTY = { name: '', email: '', phone: '', age: '', gender: 'Male', notes: '' }

export default function PatientsView() {
  const [patients, setPatients] = useState([])
  const [search, setSearch] = useState('')
  const [form, setForm] = useState(EMPTY)
  const [error, setError] = useState('')
  const [loading, setLoading] = useState(false)

  async function load(term = search) {
    setLoading(true)
    try {
      setPatients(await api.getPatients(term))
      setError('')
    } catch (e) {
      setError(e.message)
    } finally {
      setLoading(false)
    }
  }

  useEffect(() => { load('') }, [])   // initial load

  function update(field, value) {
    setForm((f) => ({ ...f, [field]: value }))
  }

  async function submit(e) {
    e.preventDefault()
    try {
      await api.createPatient({ ...form, age: Number(form.age) })
      setForm(EMPTY)
      setError('')
      load('')
    } catch (e) {
      setError(e.message)   // shows the API's validation message inline
    }
  }

  return (
    <section>
      <div className="toolbar">
        <form onSubmit={(e) => { e.preventDefault(); load() }} className="search">
          <input
            placeholder="Search name or email…"
            value={search}
            onChange={(e) => setSearch(e.target.value)}
          />
          <button type="submit">Search</button>
          <button type="button" onClick={() => { setSearch(''); load('') }}>Clear</button>
        </form>
        <a className="export" href={exportUrl('patients')}>Export CSV</a>
      </div>

      {error && <p className="error">{error}</p>}

      <table>
        <thead>
          <tr>
            <th>ID</th><th>Name</th><th>Email</th><th>Phone</th>
            <th>Age</th><th>Gender</th><th>Notes</th>
          </tr>
        </thead>
        <tbody>
          {patients.map((p) => (
            <tr key={p.id}>
              <td>{p.id}</td><td>{p.name}</td><td>{p.email}</td><td>{p.phone}</td>
              <td>{p.age}</td><td>{p.gender}</td><td>{p.notes}</td>
            </tr>
          ))}
          {!loading && patients.length === 0 && (
            <tr><td colSpan="7" className="empty">No patients found.</td></tr>
          )}
        </tbody>
      </table>

      <form className="add-form" onSubmit={submit}>
        <h3>Add patient</h3>
        <div className="grid">
          <input placeholder="Name" value={form.name} onChange={(e) => update('name', e.target.value)} />
          <input placeholder="Email" value={form.email} onChange={(e) => update('email', e.target.value)} />
          <input placeholder="Phone" value={form.phone} onChange={(e) => update('phone', e.target.value)} />
          <input placeholder="Age" value={form.age} onChange={(e) => update('age', e.target.value)} />
          <select value={form.gender} onChange={(e) => update('gender', e.target.value)}>
            <option>Male</option><option>Female</option><option>Other</option>
          </select>
          <input placeholder="Notes" value={form.notes} onChange={(e) => update('notes', e.target.value)} />
        </div>
        <button type="submit">Add patient</button>
      </form>
    </section>
  )
}

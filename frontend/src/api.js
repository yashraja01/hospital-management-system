// Tiny wrapper around fetch so components don't repeat URL/JSON/error plumbing.
// All calls go to /api/* which Vite proxies to the Flask backend (see vite.config.js).

const BASE = '/api'

async function request(path, options) {
  const res = await fetch(BASE + path, options)
  const contentType = res.headers.get('content-type') || ''
  const body = contentType.includes('application/json')
    ? await res.json()
    : await res.text()
  if (!res.ok) {
    // the API returns { error: "..." } on a 400
    throw new Error((body && body.error) || `Request failed (${res.status})`)
  }
  return body
}

function query(params) {
  const parts = Object.entries(params)
    .filter(([, v]) => v !== '' && v != null)
    .map(([k, v]) => `${k}=${encodeURIComponent(v)}`)
  return parts.length ? `?${parts.join('&')}` : ''
}

function post(path, data) {
  return request(path, {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify(data),
  })
}

export const api = {
  getPatients: (search = '') => request('/patients' + query({ search })),
  createPatient: (data) => post('/patients', data),

  getDoctors: (search = '', department = '') =>
    request('/doctors' + query({ search, department })),
  createDoctor: (data) => post('/doctors', data),

  getAppointments: (search = '', status = '', doctor_id = '') =>
    request('/appointments' + query({ search, status, doctor_id })),
  createAppointment: (data) => post('/appointments', data),

  getAnalytics: () => request('/analytics'),
}

// direct link for CSV downloads (name = patients | doctors | appointments)
export const exportUrl = (name) => `${BASE}/export/${name}.csv`

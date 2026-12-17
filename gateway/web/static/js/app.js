import { $, t, time, fmt, icon, initPreferences } from './ui.js'
import { setHistory, sample, redraw, resetChart } from './chart.js'
import { renderViews, initViews, resetViews } from './views.js'

let session,
  socket,
  retry,
  state,
  events = [],
  connected = false,
  last = 0,
  duration = 10
let feedback = '',
  feedbackUntil = 0
const meter = document.querySelector('.meter')
meter.replaceChildren(...Array.from({ length: 40 }, () => document.createElement('span')))
const operator = () => session?.role === 'operator'
const elapsed = () => Math.floor((performance.now() - last) / 1000)
const label = (name) => (name === 'a' ? 'Node A' : name === 'b' ? 'Node B' : t(name))
const valueText = (v) => (v === 1 ? t('running') : v === 0 ? t('off') : t(v))
const age = (seconds) =>
  seconds == null ? '—' : seconds < 1 ? t('now') : Math.floor(seconds) + ' ' + t('ago')
const reading = (id, value, unit, digits = 1) => {
  const target = $(id)
  target.textContent = fmt(value, digits)
  if (Number.isFinite(value)) {
    const suffix = document.createElement('span')
    suffix.className = 'unit'
    suffix.textContent = unit
    target.append(suffix)
  }
}
const secondary = (prefix, value, unit) =>
  prefix + ' ' + fmt(value) + (Number.isFinite(value) ? ' ' + unit : '')
function status(id, txt, kind = '') {
  $(id).className = 'status ' + kind
  $(id).textContent = txt
}
function connection(id, name, condition) {
  status(id, name + ' ' + t(condition), { online: 'good', offline: 'bad', stale: 'caution' }[condition] || '')
}
function renderEvents() {
  $('events').replaceChildren(
    ...events.map((e) => {
      const item = document.createElement('li'),
        clock = document.createElement('time')
      clock.textContent = time(e.at)
      let text
      if (e.kind === 'broker') text = 'MQTT · ' + t(e.value ? 'online' : 'offline')
      else if (e.kind === 'cloud') text = 'CoreIOT · ' + t(e.value)
      else if (e.kind === 'node' || e.kind === 'change') text = label(e.item) + ' · ' + valueText(e.value)
      else if (e.kind === 'sent' && e.item !== 'mode') {
        const action = (e.value ? 'start' : 'stop') + (e.item === 'pump' ? 'Pump' : 'Fan')
        text = t('sent') + ' · ' + t(action)
      } else text = label(e.item) + ' · ' + t(e.kind) + (e.value != null ? ' · ' + valueText(e.value) : '')
      item.append(clock, text)
      return item
    }),
  )
  if (!events.length) $('events').textContent = t('nodata')
}
function render() {
  if (!session || !state) return
  const { nodes, gateway, pending, uncertain } = state
  const a = nodes.a,
    b = nodes.b
  const online = connected && state.mqtt
  const active = online && a.status === 'online'
  const A = active ? a.data : {},
    B = online && b.status === 'online' ? b.data : {}
  const showQueue = connected && gateway.queue != null
  const via = showQueue ? (gateway.source === 'sqlite' ? t('disk') : t('stats')) : ''
  connection('mqtt', 'MQTT', !connected ? 'unknown' : online ? 'online' : 'offline')
  connection('cloud', 'CoreIOT', connected ? gateway.cloud : 'unknown')
  $('connection').hidden = online
  $('connection').textContent = t(connected ? 'disconnected' : 'reconnecting')
  $('queue').textContent =
    t('queue') +
    ' ' +
    (showQueue ? gateway.queue : '—') +
    (showQueue && gateway.source === 'sqlite' ? ' · SQLite' : '')
  $('queueDetail').textContent = showQueue
    ? via + ' · ' + t('sourceTime') + ' ' + time(gateway.measured)
    : t('missing')
  $('role').innerHTML = icon('user') + '<span>' + t(session.role) + '</span>'
  $('role').title = t(session.role)
  const newest = Math.max(a.at || 0, b.at || 0)
  $('updated').textContent = newest ? t('updated') + ' ' + time(newest) : ''
  reading('temp', B.temperature, '°C')
  reading('rh', B.humidity, '%')
  reading('light', A.light, 'lx', 0)
  $('lightInfo').textContent = A.light == null ? t('missing') : 'BH1750'
  $('outTemp').textContent = secondary(t('outside'), A.zone3_temperature, '°C')
  $('outRh').textContent = secondary(t('outside'), A.zone3_humidity, '%')
  reading('water', A.water_level_pct, '%', 0)
  const water = !A.water_level_valid
    ? 'missing'
    : !A.tank_water_available
      ? 'locked'
      : A.tank_refill_needed
        ? 'refill'
        : 'available'
  status('availability', t(water), water === 'available' ? 'good' : water === 'locked' ? 'bad' : 'caution')
  $('distance').textContent = secondary(t('distance'), A.water_distance_cm, 'cm')
  meter.classList.toggle('low', water !== 'available')
  Array.from(meter.children).forEach((s, i) =>
    s.classList.toggle('filled', i < Math.round((A.water_level_pct || 0) * 0.4)),
  )
  for (const [zone, data] of [['A', A], ['B', B]]) {
    reading('soil' + zone, data.soil_moisture, '%', 0)
    let note = ''
    if (data.soil_in_air) note = t('dry')
    else if (data.soil_raw == null) note = t('missing')
    else if (!data.soil_valid) note = t('outOfRange')
    else if (zone === 'B') note = t('estimated')
    $('raw' + zone).textContent = [note, data.soil_raw == null ? '' : 'ADC ' + data.soil_raw]
      .filter(Boolean)
      .join(' · ')
  }
  $('live').innerHTML = active
    ? icon('signal') + t(A.simulated ? 'bench' : 'live')
    : t(connected ? a.status : 'unknown')
  $('live').classList.toggle('inactive', !active)
  const busy = Object.keys(pending).length > 0 || uncertain.length > 0
  for (const mode of ['auto', 'manual']) {
    $(mode).disabled = !operator() || !active || busy || A.mode === mode
    $(mode).setAttribute('aria-pressed', A.mode === mode)
  }
  for (const target of ['pump', 'fan']) {
    const action = $(target + 'Btn')
    const stop = !active || !!A[target] || !!pending[target] || uncertain.includes(target)
    action.dataset.action = stop ? 'stop' : 'start'
    action.classList.toggle('stop', stop && operator() && online)
    action.disabled =
      !operator() || !online || (!stop && (busy || (target === 'pump' && !A.tank_water_available)))
    const title = t((stop ? 'stop' : 'start') + (target === 'pump' ? 'Pump' : 'Fan'))
    action.innerHTML = (target === 'pump' ? icon(stop ? 'stop' : 'play') : '') + title
    action.hidden = !operator()
    status(target + 'State', active ? valueText(A[target]) : t('unknown'), A[target] ? 'good' : '')
  }
  const lockTime = $('pumpBtn').dataset.action === 'stop' || !operator()
  for (const btn of $('durations').children) {
    btn.disabled = lockTime
    btn.setAttribute(
      'aria-pressed',
      duration === Number(btn.dataset.sec) || (btn.id === 'other' && duration === null),
    )
  }
  $('durations').hidden = !operator()
  $('customRow').hidden = duration !== null || !operator()
  $('duration').disabled = lockTime
  const queued = Object.values(pending)
  let note = queued.length
    ? queued.some((q) => q.mismatch)
      ? 'mismatch'
      : 'pending'
    : uncertain.length
      ? 'unconfirmed'
      : ''
  if (feedbackUntil > performance.now()) note = feedback
  $('feedback').hidden = !note
  $('feedback').textContent = note ? t(note) : ''
  renderTimes()
  renderEvents()
  renderViews(state, connected, operator())
}
function renderTimes() {
  if (!state) return
  const a = state.nodes.a
  $('clock').textContent = time(state.at + elapsed()) + '  ·  UTC+7'
  let note = ''
  if (!connected || a.status !== 'online') note = t('unavailable')
  else if (a.data.pump && state.remaining != null) {
    const left = Math.ceil(state.remaining - elapsed())
    note = left > 0 ? t('estimate') + ' ' + left + ' s' : t('waitingOff')
  } else if (!a.data.tank_water_available) note = t('water_lock')
  $('pumpNote').textContent = note
  for (const [key, node] of Object.entries(state.nodes)) {
    const div = $(key === 'a' ? 'nodeA' : 'nodeB')
    if (!div.childElementCount) div.innerHTML = '<b></b><span class="status"></span><small></small>'
    const [name, badge, meta] = div.children
    name.textContent = label(key)
    const st = connected ? node.status : 'unknown'
    badge.className = 'status ' + { online: 'good', stale: 'caution', offline: 'bad' }[st]
    badge.textContent = t(st)
    meta.textContent = (node.age == null ? '—' : age(node.age + elapsed())) + ' · ' + node.period + ' s'
    meta.title = t('duration') + ' ' + node.period + ' s'
    if (node.requested && node.period !== node.requested)
      meta.title += ' · ' + t('requested') + ' ' + node.requested + ' s'
  }
}
async function api(path, body, confirm = false, method = body ? 'POST' : 'GET') {
  const headers = {}
  if (method !== 'GET') {
    headers['Content-Type'] = 'application/json'
    if (session) headers['X-CSRF-Token'] = session.csrf
    if (confirm) headers['X-Confirm-Action'] = 'yes'
  }
  const r = await fetch('/api/' + path, {
    method,
    headers,
    body: body ? JSON.stringify(body) : undefined,
  })
  if (r.status === 401 && path !== 'login') signOut()
  const data = await r.json()
  if (!r.ok) throw Error(typeof data.detail === 'string' ? data.detail : 'invalid')
  return data
}
function signOut() {
  session = null
  clearTimeout(retry)
  if (socket) {
    socket.onclose = null
    socket.close()
    socket = null
  }
  connected = false
  state = null
  events = []
  resetChart()
  resetViews()
  $('confirm').close()
  $('login').hidden = false
  $('dashboard').hidden = $('account').hidden = true
  $('credentials').reset()
}
function connect() {
  if (!session) return
  const ws = (socket = new WebSocket('ws://' + location.host + '/ws'))
  ws.onopen = async () => {
    try {
      const data = await api('samples?hours=1').catch(() => api('history'))
      if (socket === ws) setHistory(data)
    } catch {
      ws.close()
    }
  }
  ws.onmessage = (e) => {
    if (socket !== ws) return
    const msg = JSON.parse(e.data)
    last = performance.now()
    connected = true
    state = msg.state
    events = msg.events
    $('dashboard').hidden = false
    render()
    sample(state)
  }
  ws.onclose = async () => {
    if (socket !== ws) return
    connected = false
    render()
    try {
      await api('session')
    } catch {}
    if (session && socket === ws) retry = setTimeout(connect, 2000)
  }
}
function openDashboard(user) {
  session = user
  $('login').hidden = true
  $('account').hidden = false
  $('loginError').textContent = ''
  connect()
}
function ask(reason) {
  const dialog = $('confirm')
  $('confirmText').textContent = t(reason)
  dialog.returnValue = ''
  dialog.showModal()
  return new Promise((resolve) =>
    dialog.addEventListener('close', () => resolve(dialog.returnValue === 'yes'), { once: true }),
  )
}
async function command(method, params) {
  if (!connected || !operator()) return
  const data = state.nodes.a.data
  let reason = ''
  if (params.on && data.mode === 'auto') reason = 'confirm_auto'
  if (params.mode && (data.pump || data.fan)) reason = 'confirm_mode'
  if (reason && !(await ask(reason))) return
  if (!connected || !operator()) return
  feedbackUntil = 0
  try {
    await api('commands', { method, params }, !!reason)
  } catch (error) {
    feedback = error.message
    feedbackUntil = performance.now() + 5000
    render()
  }
}
$('credentials').onsubmit = async (e) => {
  e.preventDefault()
  const form = e.target
  form.querySelector('button').disabled = true
  try {
    openDashboard(await api('login', Object.fromEntries(new FormData(form))))
  } catch (error) {
    $('loginError').textContent = t(error.message)
  } finally {
    form.password.value = ''
    form.querySelector('button').disabled = false
  }
}
$('logout').onclick = async () => {
  try {
    await api('logout', {})
  } finally {
    signOut()
  }
}
$('queueBox').onclick = () => {
  $('queueDetail').hidden = !$('queueDetail').hidden
  $('queueBox').setAttribute('aria-expanded', !$('queueDetail').hidden)
}
for (const button of $('durations').children)
  button.onclick = () => {
    duration = button.id === 'other' ? null : Number(button.dataset.sec)
    render()
    if (duration === null) $('duration').focus()
  }
$('pumpBtn').onclick = () => {
  const on = $('pumpBtn').dataset.action === 'start'
  if (on && duration === null && !$('duration').reportValidity()) return
  command('setPump', on ? { on, duration_s: duration ?? $('duration').valueAsNumber } : { on })
}
$('fanBtn').onclick = () => command('setFan', { on: $('fanBtn').dataset.action === 'start' })
for (const mode of ['auto', 'manual']) $(mode).onclick = () => command('setMode', { mode })
initViews(api)
initPreferences(() => {
  render()
  redraw()
})
setInterval(() => {
  if (state && connected && elapsed() > 6) {
    connected = false
    socket.close()
    render()
  }
  renderTimes()
}, 1000)
api('session').then(openDashboard).catch(signOut)

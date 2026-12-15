import { $, t, time, fmt } from './ui.js'
import { initSchedules, showSchedules, closeSchedules } from './schedules.js'
import { showWindow } from './chart.js'

let api,
  state,
  connected,
  canEdit,
  page = 'home',
  hours = 24
let request = 0,
  revision,
  refreshed = 0,
  lastLog,
  problem = false
const text = (tag, value, cls = '') => {
  const el = document.createElement(tag)
  el.className = cls
  el.textContent = value
  return el
}
const value = (v, unit, digits = 1) => (Number.isFinite(v) ? fmt(v, digits) + ' ' + unit : '—')
const status = (v, label = v) =>
  text('span', t(label), 'status ' + ({ online: 'good', offline: 'bad', stale: 'caution' }[v] || ''))
const date = (at) =>
  at == null
    ? '—'
    : new Date(at * 1000).toLocaleDateString('en-GB', {
        day: '2-digit',
        month: '2-digit',
        timeZone: 'Asia/Ho_Chi_Minh',
      }) +
      ' · ' +
      time(at)
function duration(s) {
  if (!Number.isFinite(s) || s < 0) return '—'
  s = Math.round(s)
  return [
    s >= 86400 ? Math.floor(s / 86400) + 'd' : '',
    s >= 3600 ? (Math.floor(s / 3600) % 24) + 'h' : '',
    s >= 60 ? (Math.floor(s / 60) % 60) + 'm' : '',
    s < 3600 ? (s % 60) + 's' : '',
  ]
    .filter(Boolean)
    .join(' ')
}
function lines(id, rows) {
  $(id).replaceChildren(
    ...rows.map(([key, val, pct]) => {
      const row = text('div', '', 'lineItem')
      row.append(text('span', key), val instanceof HTMLElement ? val : text('b', val ?? '—'))
      if (Number.isFinite(pct)) {
        const bar = document.createElement('meter')
        bar.max = 100
        bar.value = pct
        bar.setAttribute('aria-label', key)
        row.append(bar)
      }
      return row
    }),
  )
}
const output = (v) => (v == null ? t('unknown') : t(v ? 'running' : 'off'))
function devices(a, b) {
  for (const [key, data] of [
    ['a', a],
    ['b', b],
  ]) {
    const node = state.nodes[key]
    const rows = [
      ['MQTT', status(connected ? node.status : 'unknown')],
      [t('updated'), date(node.at)],
      [t('periodLabel'), node.period + ' s'],
    ]
    if (key === 'a')
      rows.push(
        [t('ip'), node.ip],
        ['Seq', data.seq],
        [t('mode'), t(data.mode || 'unknown')],
        [t('outputs'), data.simulated == null ? '—' : t(data.simulated ? 'bench' : 'live')],
        [t('pump'), output(data.pump)],
        [t('fan'), output(data.fan)],
        ['MKE-S01', value(data.water_distance_cm, 'cm') + ' · ' + value(data.water_level_pct, '%', 0)],
        ['BH1750', value(data.light, 'lx', 0)],
        [t('errors'), data.modbus_errors],
      )
    const first = key === 'a'
    rows.push(
      [
        first ? 'SHT40' : 'DHT20',
        value(first ? data.zone3_temperature : data.temperature, '°C') +
          ' · ' +
          value(first ? data.zone3_humidity : data.humidity, '%'),
      ],
      [
        t(first ? 'soil1' : 'soil2'),
        value(data.soil_raw, 'ADC', 0) +
          ' · ' +
          (first ? (data.soil_in_air ? t('dry') : value(data.soil_moisture, '%', 0)) : t('uncalibrated')),
      ],
    )
    lines(first ? 'detailA' : 'detailB', rows)
  }
}
function gateway() {
  const info = connected ? state.gateway : {}
  const pi = info.host || {}
  $('healthTime').textContent = info.at ? time(info.at) : t('missing')
  lines('resources', [
    [t('uptime'), duration(pi.uptime)],
    [t('cpuTemp'), value(pi.temperature, '°C')],
    ['CPU', value(pi.cpu, '%'), pi.cpu],
    ['RAM', value(pi.ram, '%'), pi.ram],
    [t('diskPct'), value(pi.disk, '%'), pi.disk],
    [t('free'), value(pi.free, 'GiB')],
  ])
  lines(
    'services',
    ['mosquitto', 'tb-gateway', 'gh-lwt-adapter', 'gh-web', 'gh-gateway-monitor'].map((name) => {
      const v = pi.services?.[name]
      if (['running', 'active'].includes(v)) return [name, status('online', 'running')]
      if (['failed', 'inactive', 'exited', 'dead'].includes(v)) return [name, status('offline', 'stopped')]
      return [name, status('unknown')]
    }),
  )
  lines('sync', [
    ['CoreIOT', status(info.cloud || 'unknown')],
    [
      t('nodes'),
      connected && state.mqtt
        ? Object.values(state.nodes).filter((n) => n.status === 'online').length + ' / 2'
        : '—',
    ],
    [t('queue'), info.queue],
    [t('source'), info.source ? t(info.source === 'sqlite' ? 'disk' : 'stats') : '—'],
    [t('sourceTime'), date(info.measured)],
  ])
}
function map(a, b) {
  $('mapOutside').textContent = value(a.zone3_temperature, '°C') + ' · ' + value(a.zone3_humidity, '%')
  $('mapInside').textContent = value(b.temperature, '°C') + ' · ' + value(b.humidity, '%')
  $('mapSoil').textContent = a.soil_in_air ? t('dry') : value(a.soil_moisture, '%', 0)
  $('mapADC').textContent = value(b.soil_raw, 'ADC', 0)
  $('mapFan').style.color = a.fan ? 'var(--green)' : 'var(--sub)'
  $('pipe').style.opacity = a.pump ? '1' : '.3'
  lines('mapReadings', [
    [t('mode'), t(a.mode || 'unknown')],
    [t('light'), value(a.light, 'lx', 0)],
    [t('tank'), value(a.water_level_pct, '%', 0), a.water_level_pct],
    [t('distance'), value(a.water_distance_cm, 'cm')],
    [t('pump'), output(a.pump)],
    [t('fan'), output(a.fan)],
    [t('outputs'), a.simulated == null ? '—' : t(a.simulated ? 'bench' : 'live')],
    [t('soil2'), t('uncalibrated')],
  ])
}
function watering({ items, summary }) {
  $('runStats').replaceChildren(
    ...[
      [t('runs'), summary.runs],
      [t('total'), duration(summary.seconds)],
      [t('lastRun'), date(summary.latest)],
    ].map(([key, val]) => {
      const col = text('div', '')
      col.append(text('small', key), text('strong', val))
      return col
    }),
  )
  $('runs').replaceChildren(
    ...items.map((row) => {
      const line = text('div', '', 'logLine')
      const { known, simulated, mode } = row.detail
      const result =
        row.result === 'active' ? 'running' : row.result === 'closed' ? 'complete' : 'interrupted'
      line.append(
        text('time', date(row.start)),
        text('span', t(mode) + ' · ' + t(simulated ? 'bench' : 'live')),
        text('b', known && row.end != null ? duration(row.end - row.start) : '—'),
        text(
          'span',
          t(result),
          result === 'running' ? 'good' : result === 'interrupted' ? 'caution' : 'muted',
        ),
      )
      if (!known) line.append(text('small', t('firstSeen')))
      return line
    }),
  )
  if (!items.length) $('runs').append(text('p', t('nodata'), 'emptyLine'))
}
function alerts({ items }) {
  for (const current of [true, false]) {
    const dest = $(current ? 'currentAlerts' : 'pastAlerts')
    const rows = items.filter((r) => (r.result === 'active') === current)
    dest.replaceChildren(
      ...rows.map((row) => {
        if (row.code === 'scheduleAlert') {
          const line = text('div', '', 'alarmLine')
          line.append(
            text('span', t('schedules'), 'status caution'),
            text('b', row.detail.name + ' · ' + t(row.detail.device) + ' · ' + t(row.detail.reason)),
            text('time', date(row.start)),
          )
          return line
        }
        const urgent = ['a_water', 'a_low', 'mqttDown', 'offlinea', 'checkFan'].includes(row.code)
        const line = text('div', '', 'alarmLine')
        const label = current
          ? urgent
            ? 'critical'
            : 'warning'
          : row.result === 'closed'
            ? 'recovered'
            : 'interrupted'
        const number =
          typeof row.detail === 'number' ? ' · ' + value(row.detail, row.code === 'b_heat' ? '°C' : '%') : ''
        line.append(
          text('span', t(label), 'status ' + (current ? (urgent ? 'bad' : 'caution') : 'muted')),
          text('b', t(row.code) + number),
          text('time', date(row.start) + (row.end ? ' → ' + date(row.end) : '')),
        )
        return line
      }),
    )
    if (!rows.length) dest.append(text('p', t(current ? 'clear' : 'nodata'), 'emptyLine'))
  }
}
async function reload() {
  const id = ++request
  revision = state?.revision
  refreshed = Date.now()
  const history = page === 'records'
  try {
    const [log, data] = await Promise.all([
      api(history ? 'log/watering?hours=' + hours : 'log/alert?hours=720'),
      history ? api('samples?hours=' + hours) : null,
    ])
    if (request !== id) return
    problem = false
    $('storageWarning').hidden = true
    lastLog = log
    if (history) showWindow(hours, data)
    drawLog()
  } catch {
    if (request === id) {
      problem = true
      $('storageWarning').hidden = false
      clearLog()
    }
  }
}
function drawLog() {
  if (!lastLog) return
  if (page === 'records') watering(lastLog)
  if (page === 'alerts') alerts(lastLog)
}
function clearLog() {
  lastLog = null
  for (const id of ['runs', 'runStats', 'currentAlerts', 'pastAlerts']) $(id).replaceChildren()
  if (page === 'records') showWindow(hours, { a: [], b: [] })
}
function select(view) {
  request++
  page = view
  problem = false
  const history = page === 'records'
  for (const button of $('pages').children) {
    if (button.dataset.view === page) button.setAttribute('aria-current', 'page')
    else button.removeAttribute('aria-current')
  }
  for (const key of ['home', 'map', 'details', 'gateway', 'alerts', 'schedules'])
    $(key).hidden = key !== page && !(history && key === 'home')
  $('home').classList.toggle('archive', history)
  $('rangebar').hidden = $('watering').hidden = !history
  document.querySelector('[data-t="hour"]').hidden = history
  clearLog()
  if (state && page === 'home') showWindow(1)
  if (history || page === 'alerts') {
    $(history ? 'runs' : 'currentAlerts').textContent = t('wait')
    reload()
  }
  if (state) renderViews(state, connected)
}
export function initViews(fetchApi) {
  api = fetchApi
  initSchedules(api)
  for (const button of $('pages').children) button.onclick = () => select(button.dataset.view)
  for (const button of $('ranges').children)
    button.onclick = () => {
      hours = Number(button.dataset.hours)
      for (const other of $('ranges').children) other.setAttribute('aria-pressed', button === other)
      $('export').href = '/api/export.csv?hours=' + hours
      select('records')
    }
  for (const id of ['openDetails', 'zoneA', 'zoneB'])
    $(id).onclick = () => {
      select('details')
      $(id === 'zoneB' ? 'detailB' : 'pages').scrollIntoView({ block: 'nearest' })
    }
}
export function resetViews() {
  closeSchedules()
  state = null
  select('home')
}
export function renderViews(snapshot, ready, operator = canEdit) {
  canEdit = operator
  const redrawLabels = state === snapshot
  state = snapshot
  connected = ready
  $('storageWarning').hidden = state.storage && !problem
  $('badge').hidden = !connected || !state.alerts.length
  $('badge').textContent = state.alerts.length
  const live = (n) => (ready && state.mqtt && n.status === 'online' ? n.data : {})
  const a = live(state.nodes.a),
    b = live(state.nodes.b)
  if (page === 'schedules') showSchedules(state, ready, canEdit)
  if (page === 'gateway') gateway()
  if (page === 'map') map(a, b)
  if (page === 'details') devices(a, b)
  if (page === 'alerts' || page === 'records') {
    if (!ready) {
      request++
      clearLog()
      revision = null
    } else if (revision !== state.revision || Date.now() - refreshed > 30000) reload()
    else if (redrawLabels) drawLog()
  }
}

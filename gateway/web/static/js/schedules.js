import { $, t, icon } from './ui.js'

let api, editing, snapshot, fingerprint
const dayNames = () =>
  document.documentElement.lang === 'vi'
    ? ['T2', 'T3', 'T4', 'T5', 'T6', 'T7', 'CN']
    : ['Mo', 'Tu', 'We', 'Th', 'Fr', 'Sa', 'Su']
const allDays = [0, 1, 2, 3, 4, 5, 6]
const vietnamDay = (stamp) => new Date((stamp + 7 * 3600) * 1000).toISOString().slice(0, 10)
function stampText(stamp) {
  const iso = new Date((stamp + 7 * 3600) * 1000).toISOString()
  return iso.slice(8, 10) + '/' + iso.slice(5, 7) + ' · ' + iso.slice(11, 16)
}
function el(tag, content, cls = '') {
  const node = document.createElement(tag)
  node.className = cls
  node.textContent = content
  return node
}
function issue(id, key) {
  $(id).hidden = !key
  $(id).textContent = key ? t(key) : ''
}
function describe(plan) {
  if (plan.once) return t('once') + ' · ' + plan.once.split('-').reverse().join('/')
  if (plan.days.length === 7) return t('daily')
  return plan.days.map((day) => dayNames()[day]).join(' ')
}
function rowView(row, operator, ready) {
  const p = row.plan
  const length = p.device === 'fan' ? p.duration_s / 60 + ' ' + t('minUnit') : p.duration_s + ' s'
  const line = el('article', '', 'planLine')
  const clock = el('div', '', 'planClock')
  clock.append(el('strong', p.at), el('small', describe(p)))
  const details = el('div', '', 'planDetails')
  const title = el('div', p.name)
  title.prepend(Object.assign(el('span', ''), { innerHTML: icon(p.device) }))
  details.append(title, el('small', [t(p.device), length, t(p.simulated ? 'bench' : 'live')].join(' · ')))
  const history = el('div', '', 'planHistory')
  const expired = p.once && row.last && !row.next
  const label = row.phase
    ? t(row.phase)
    : row.next
      ? t('nextPlan') + ' · ' + stampText(row.next)
      : t(expired ? 'expiredPlan' : 'pausedPlan')
  history.append(el('span', label, 'status ' + (row.phase || row.next ? 'good' : '')))
  if (row.last && !row.phase) {
    history.append(
      el(
        'small',
        t('lastPlan') + ' · ' + stampText(row.last) + ' · ' + t(row.result),
        row.result === 'scheduleDone' ? '' : 'caution',
      ),
    )
  }
  if (row.phase) history.append(el('small', t('scheduleBusy')))
  line.append(clock, details, history)
  if (operator) {
    const actions = el('div', '', 'planButtons')
    const edit = el('button', '')
    edit.innerHTML = icon('editPlan')
    edit.title = t('editPlan') + ' · ' + p.name
    edit.setAttribute('aria-label', edit.title)
    edit.disabled = !ready || !!row.phase
    edit.onclick = () => open(row)
    actions.append(edit)
    if (!expired) {
      const toggle = el('button', t(p.enabled ? 'pausePlan' : 'enablePlan'))
      toggle.disabled = edit.disabled
      toggle.onclick = () => change(row, { ...p, enabled: !p.enabled })
      actions.append(toggle)
    }
    line.append(actions)
  }
  return line
}
export function showSchedules(state, ready, operator) {
  snapshot = state
  const node = state.nodes.a
  const mode = !ready
    ? 'unknown'
    : !state.mqtt
      ? 'offline'
      : node.status === 'online'
        ? node.data.mode
        : node.status
  const key = JSON.stringify([state.schedules, ready, operator, mode, document.documentElement.lang])
  if (key === fingerprint) return
  fingerprint = key
  $('planStatus').textContent = 'Node A · ' + t(mode)
  $('planStatus').className = 'status ' + (mode === 'auto' ? 'good' : 'caution')
  $('addPlan').hidden = !operator
  $('addPlan').disabled = !ready || !state.schedules
  const list = $('planList')
  if (!state.schedules) list.replaceChildren(el('p', t('storage'), 'emptyLine'))
  else if (!state.schedules.length) list.replaceChildren(el('p', t('noPlans'), 'emptyLine'))
  else list.replaceChildren(...state.schedules.map((row) => rowView(row, operator, ready)))
}
function updateRepeat() {
  const repeat = $('planRepeat').value
  $('onceRow').hidden = repeat !== 'once'
  $('planDate').required = repeat === 'once'
  $('weekdays').hidden = repeat !== 'weekly'
}
function unit() {
  const fan = $('planDevice').value === 'fan'
  $('planUnit').textContent = t(fan ? 'fanUnit' : 'pumpUnit')
  $('planLength').max = fan ? 1440 : 300
  $('fanWarning').hidden = !fan
}
function open(row) {
  editing = row
  const p = row?.plan
  $('scheduleHeading').textContent = t(p ? 'editPlan' : 'addPlan')
  $('deletePlan').hidden = !row
  $('planName').value = p?.name || ''
  $('planDevice').value = p?.device || 'pump'
  $('planTarget').value = p?.simulated === false ? 'live' : 'bench'
  $('planTime').value = p?.at || '06:00'
  $('planLength').value = p ? p.duration_s / (p.device === 'fan' ? 60 : 1) : 10
  $('planRepeat').value = p?.once ? 'once' : p && p.days.length < 7 ? 'weekly' : 'daily'
  $('planDate').value = p?.once || vietnamDay(snapshot.at)
  $('planEnabled').checked = p?.enabled ?? false
  $('weekdays').replaceChildren(
    ...dayNames().map((label, i) => {
      const button = el('button', label)
      button.type = 'button'
      button.setAttribute('aria-pressed', !!p?.days.includes(i))
      button.onclick = () =>
        button.setAttribute('aria-pressed', button.getAttribute('aria-pressed') !== 'true')
      return button
    }),
  )
  unit()
  updateRepeat()
  issue('formIssue')
  issue('planIssue')
  $('scheduleDialog').showModal()
}
async function change(row, plan) {
  const dialog = $('scheduleDialog')
  const error = dialog.open ? 'formIssue' : 'planIssue'
  if (!plan && !window.confirm(t('confirmDelete'))) return
  if (plan?.enabled && !plan.simulated) {
    const warning = plan.device === 'fan' ? '\n' + t('fanWarning') : ''
    if (
      !window.confirm(
        t('confirmLive') + '\n' + plan.name + ' · ' + t(plan.device) + ' · ' + plan.at + warning,
      )
    )
      return
  }
  issue(error)
  $('savePlan').disabled = true
  try {
    const route = row ? 'schedules/' + row.id + '?version=' + row.version : 'schedules'
    const rows = await api(route, plan, false, !plan ? 'DELETE' : row ? 'PUT' : 'POST')
    if (!snapshot) return
    showSchedules({ ...snapshot, schedules: rows }, true, true)
    dialog.close()
  } catch (e) {
    issue(error, e.message)
  } finally {
    $('savePlan').disabled = false
  }
}
export function closeSchedules() {
  $('scheduleDialog').close()
  $('planList').replaceChildren()
  issue('planIssue')
  editing = snapshot = fingerprint = null
}
export function initSchedules(fetchApi) {
  api = fetchApi
  $('addPlan').onclick = () => open(null)
  $('planRepeat').onchange = updateRepeat
  $('planDevice').onchange = () => {
    unit()
    $('planLength').value = $('planDevice').value === 'fan' ? 30 : 10
  }
  $('deletePlan').onclick = () => change(editing)
  $('cancelPlan').onclick = () => $('scheduleDialog').close()
  $('scheduleForm').onsubmit = (event) => {
    event.preventDefault()
    const device = $('planDevice').value
    const repeat = $('planRepeat').value
    const days =
      repeat === 'daily'
        ? allDays
        : repeat === 'once'
          ? []
          : allDays.filter((d) => $('weekdays').children[d].getAttribute('aria-pressed') === 'true')
    if (repeat === 'weekly' && !days.length) return issue('formIssue', 'pickDay')
    change(editing, {
      name: $('planName').value.trim(),
      device,
      days,
      once: repeat === 'once' ? $('planDate').value : null,
      at: $('planTime').value,
      duration_s: Number($('planLength').value) * (device === 'fan' ? 60 : 1),
      simulated: $('planTarget').value === 'bench',
      enabled: $('planEnabled').checked,
    })
  }
}

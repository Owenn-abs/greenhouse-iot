import { $, t, fmt, time } from './ui.js'

const series = {
  temp: [
    ['b', 'temperature', 'inside', '°C'],
    ['a', 'zone3_temperature', 'outside', '°C'],
  ],
  rh: [
    ['b', 'humidity', 'inside', '%'],
    ['a', 'zone3_humidity', 'outside', '%'],
  ],
  adc: [['b', 'soil_raw', 'soil2', 'ADC']],
  soil: [
    ['a', 'soil_moisture', 'soil1', '%'],
    ['b', 'soil_moisture', 'soil2', '%'],
  ],
  light: [['a', 'light', 'light', 'lx']],
  water: [['a', 'water_level_pct', 'tank', '%']],
}
let hours = 1
let live = { a: [], b: [] }
export function showWindow(period, data) {
  hours = period
  samples = data || live
  redraw()
}
function axisTime(at) {
  const date = new Date(at * 1000).toLocaleDateString('en-GB', {
    day: '2-digit',
    month: '2-digit',
    timeZone: 'Asia/Ho_Chi_Minh',
  })
  return hours >= 168 ? date : time(at).slice(0, 5)
}
let plot,
  refresh,
  state,
  samples = live
function destroy() {
  plot?.destroy()
  plot = null
  $('chart').replaceChildren()
}
export function resetChart() {
  clearTimeout(refresh)
  destroy()
  state = null
  hours = 1
  samples = live = { a: [], b: [] }
}
export function setHistory(data) {
  const overview = samples === live
  live = data
  if (overview) {
    samples = live
    draw()
  }
}
export function sample(data) {
  state = data
  let changed = false
  for (const key of ['a', 'b']) {
    const node = data.nodes[key],
      buffer = live[key]
    if (node.at && node.at > (buffer.at(-1)?.[0] || 0)) {
      buffer.push([node.at, node.data])
      changed = true
    }
    while (buffer.length && (buffer.length > 3600 || buffer[0][0] <= data.at - 3600)) {
      buffer.shift()
      changed = true
    }
  }
  if (samples !== live) return
  if (changed || !plot || data.at - plot.scales.x.max > 20) draw()
}
function draw() {
  if (!state || !$('chart').clientWidth || $('dashboard').hidden) return
  const keys = series[$('metric').value],
    end = state.at
  const style = getComputedStyle(document.documentElement)
  const color = (name) => style.getPropertyValue('--' + name).trim()
  const lines = keys.map(([id, key, label, unit], i) => {
    let last = null
    const points = []
    for (const [at, row] of samples[id]) {
      if (at <= end - hours * 3600) continue
      if (last && at - last > Math.max(30, 3 * hours, 3 * state.nodes[id].period))
        points.push([(last + at) / 2, null])
      points.push([at, row[key] ?? null])
      last = at
    }
    return { label: t(label), unit, points, stroke: color(i ? 'outside' : 'graph') }
  })
  $('legend').replaceChildren(
    ...lines.map((s) => {
      const item = document.createElement('span')
      item.style.setProperty('--dot', s.stroke)
      item.textContent = s.label + ' · ' + s.unit
      return item
    }),
  )
  const host = $('chart')
  const present = lines.some((l) => l.points.some((p) => p[1] != null))
  $('empty').hidden = present
  if (!present) {
    destroy()
    return
  }
  // Preserve explicit missing readings. Gaps caused only by the other node are undefined.
  const data = uPlot.join(
    lines.map((l) => [l.points.map((p) => p[0]), l.points.map((p) => p[1])]),
    lines.map(() => [0, 2]),
  )
  if (plot) {
    plot.setData(data, false)
    plot.setScale('x', { min: end - hours * 3600, max: end })
    return
  }
  const tip = document.createElement('div')
  tip.className = 'u-tooltip'
  tip.hidden = true
  const axis = { stroke: color('sub'), font: '11px Inter, sans-serif', ticks: { show: false }, gap: 8 }
  const width = host.clientWidth
  plot = new uPlot(
    {
      width,
      height: width < 500 ? 186 : 208,
      padding: [10, 13, 0, 0],
      scales: {
        x: { time: false, range: () => [(state?.at ?? end) - hours * 3600, state?.at ?? end] },
        y: {
          range: (u, min, max) => {
            const pad = Math.max((max - min) * 0.18, keys[0][3] === 'lx' ? 1 : 0.5)
            return [min - pad, max + pad]
          },
        },
      },
      axes: [
        {
          ...axis,
          size: 30,
          grid: { show: false },
          splits: (u, idx, min, max) => {
            const interval =
              hours >= 168
                ? (hours === 168 ? (width < 500 ? 2 : 1) : width < 500 ? 10 : 5) * 86400
                : hours * (width < 500 ? 1200 : 600)
            const values = []
            for (
              let val = Math.ceil((min + 45 + 25200) / interval) * interval - 25200;
              val < max - 45;
              val += interval
            )
              values.push(val)
            return values
          },
          values: (u, vals) => vals.map(axisTime),
        },
        {
          ...axis,
          size: 49,
          space: 35,
          grid: { stroke: color('line'), width: 1 },
          values: (u, vals) => vals.map((v) => fmt(v, Number.isInteger(v) ? 0 : 1)),
        },
      ],
      series: [
        {},
        ...lines.map((l) => ({
          label: l.label,
          stroke: l.stroke,
          width: 2,
          points: { show: l.points.length < 4, size: 5 },
        })),
      ],
      legend: { show: false },
      cursor: { drag: { x: false, y: false }, y: false },
      hooks: {
        setCursor: [
          (u) => {
            const { idx, left } = u.cursor
            tip.hidden = idx == null || left < 0
            if (tip.hidden) return
            const at = u.data[0][idx]
            tip.textContent = [
              (hours > 1
                ? new Date(at * 1000).toLocaleDateString('en-GB', { timeZone: 'Asia/Ho_Chi_Minh' }) + ' '
                : '') + time(at),
              ...keys.map(([id, key, label, unit]) => {
                const nearest = samples[id].reduce(
                  (a, b) => (!a || Math.abs(b[0] - at) < Math.abs(a[0] - at) ? b : a),
                  null,
                )
                const v =
                  nearest && Math.abs(nearest[0] - at) <= Math.max(hours, state.nodes[id].period)
                    ? nearest[1][key]
                    : null
                return t(label) + '   ' + fmt(v) + ' ' + unit
              }),
            ].join('\n')
            tip.style.left = Math.max(0, Math.min(width - tip.offsetWidth, left + 54)) + 'px'
            tip.style.top = '5px'
          },
        ],
      },
    },
    data,
    host,
  )
  host.append(tip)
}
export function redraw() {
  destroy()
  draw()
}
$('metric').onchange = redraw
let lastWidth = 0
new ResizeObserver(([entry]) => {
  if (lastWidth === entry.contentRect.width) return
  lastWidth = entry.contentRect.width
  clearTimeout(refresh)
  refresh = setTimeout(redraw, 90)
}).observe($('chart'))

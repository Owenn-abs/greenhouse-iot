export const $ = (id) => document.getElementById(id)
const text = {
  schedules: ['Lịch chạy', 'Schedules'],
  addPlan: ['Thêm lịch', 'New schedule'],
  editPlan: ['Sửa lịch', 'Edit schedule'],
  planName: ['Tên lịch', 'Schedule name'],
  device: ['Thiết bị', 'Device'],
  startAt: ['Bắt đầu (UTC+7)', 'Start (UTC+7)'],
  pumpUnit: ['Giây (1–300)', 'Seconds (1–300)'],
  fanUnit: ['Phút (1–1440)', 'Minutes (1–1440)'],
  repeat: ['Lặp lại', 'Repeat'],
  daily: ['Hằng ngày', 'Every day'],
  weekly: ['Chọn thứ trong tuần', 'Selected weekdays'],
  once: ['Một lần', 'Once'],
  runDate: ['Ngày chạy', 'Run date'],
  enablePlan: ['Bật lịch', 'Enable schedule'],
  pausePlan: ['Tạm dừng', 'Pause'],
  pausedPlan: ['Tạm dừng', 'Paused'],
  expiredPlan: ['Đã qua', 'Expired'],
  nextPlan: ['Lần tới', 'Next'],
  lastPlan: ['Lần trước', 'Last'],
  noPlans: ['Chưa có lịch chạy', 'No schedules yet'],
  savePlan: ['Lưu lịch', 'Save'],
  deletePlan: ['Xóa', 'Delete'],
  confirmDelete: ['Xóa lịch này?', 'Delete this schedule?'],
  confirmLive: [
    'Lịch này sẽ điều khiển tải thật ở chế độ Tự động. Bật lịch?',
    'This schedule will operate live outputs in Auto. Enable it?',
  ],
  scheduleHint: [
    'Chỉ chạy ở chế độ Tự động. Giờ Việt Nam (UTC+7). Không chạy bù.',
    'Auto only. Vietnam time (UTC+7). Missed starts are skipped.',
  ],
  fanWarning: [
    'Pi gửi lệnh tắt quạt. Nếu Pi hoặc MQTT mất kết nối, quạt có thể tiếp tục chạy. Hãy kiểm tra trực tiếp.',
    'The Pi sends the fan stop command. If the Pi or MQTT disconnects, the fan may stay on. Check it directly.',
  ],
  manualSkip: ['Bỏ qua do đang ở chế độ thủ công', 'Skipped in Manual'],
  wrongTarget: ['Chế độ tải không khớp', 'Output type does not match'],
  missedRun: ['Bỏ qua vì quá giờ', 'Missed start'],
  checkFan: [
    'Chưa xác nhận quạt đã tắt. Kiểm tra trực tiếp.',
    'Fan stop not confirmed. Check the fan directly.',
  ],
  lostRun: ['Mất tín hiệu, kiểm tra tải', 'Signal lost, check output'],
  overrideRun: ['Chế độ đã đổi, kiểm tra tải', 'Mode changed, check output'],
  overlap: ['Trùng lịch đang chạy', 'Overlapping run'],
  earlyStop: ['Thiết bị dừng sớm', 'Stopped early'],
  scheduleDone: ['Đã ghi nhận bật và tắt', 'Start and stop observed'],
  starting: ['Đang chờ bật', 'Waiting for start'],
  stopping: ['Đang chờ tắt', 'Waiting for stop'],
  scheduleChanged: ['Lịch đã thay đổi. Mở lại để cập nhật.', 'Schedule changed. Reopen it to edit.'],
  scheduleBusy: ['Chờ kết thúc hoặc dừng ở Tổng quan.', 'Wait for completion or stop from Overview.'],
  pastDate: ['Chọn thời điểm trong tương lai.', 'Select a future start time.'],
  pickDay: ['Chọn ít nhất một ngày.', 'Select at least one weekday.'],
  minUnit: ['phút', 'min'],
  stopped: ['Đã dừng', 'Stopped'],
  records: ['Lịch sử', 'History'],
  map: ['Sơ đồ', 'Map'],
  mapTitle: ['Sơ đồ nhà kính', 'Greenhouse map'],
  diagram: ['Sơ đồ minh họa', 'Schematic'],
  zone1: ['Vùng 1', 'Zone 1'],
  zone2: ['Vùng 2', 'Zone 2'],
  details: ['Chi tiết →', 'Details →'],
  gateway: ['Gateway', 'Gateway'],
  alerts: ['Cảnh báo', 'Alerts'],
  export: ['Xuất CSV', 'Export CSV'],
  watering: ['Lịch sử tưới', 'Watering history'],
  runsHint: [
    'Thống kê chỉ tính các lần tưới ở chế độ tải thật có đủ tín hiệu bật và tắt. Thời lượng ước tính theo lúc Pi nhận dữ liệu. Hiển thị tối đa 100 lần gần nhất.',
    'Totals include only live runs with both transitions observed. Durations are estimated from receipt times. Up to 100 recent runs are shown.',
  ],
  runs: ['Lần tưới', 'Recorded runs'],
  total: ['Tổng thời gian', 'Total duration'],
  lastRun: ['Lần tưới gần nhất', 'Last recorded start'],
  complete: ['Đã tắt', 'Stopped'],
  interrupted: ['Không đủ dữ liệu', 'Incomplete'],
  firstSeen: ['Đã chạy khi nhận mẫu đầu', 'Already running at first reading'],
  storage: ['Không thể lưu hoặc đọc lịch sử trên Pi.', 'Cannot save or read history on the Pi.'],
  periodLabel: ['Chu kỳ gửi', 'Report interval'],
  outputs: ['Ngõ ra', 'Outputs'],
  ip: ['IP gần nhất', 'Last known IP'],
  errors: ['Lỗi Modbus', 'Modbus errors'],
  resources: ['Tài nguyên', 'Resources'],
  cpuTemp: ['Nhiệt độ CPU', 'CPU temperature'],
  diskPct: ['Dung lượng đã dùng', 'Disk usage'],
  free: ['Còn trống', 'Free space'],
  uptime: ['Thời gian hoạt động', 'Uptime'],
  services: ['Dịch vụ', 'Services'],
  sync: ['Đồng bộ CoreIOT', 'CoreIOT sync'],
  nodes: ['Node đang kết nối', 'Nodes online'],
  source: ['Nguồn số liệu', 'Queue source'],
  active: ['Đang xảy ra', 'Active'],
  past: ['Lịch sử cảnh báo', 'Alert history'],
  recent100: ['30 ngày · Tối đa 100', '30 days · Up to 100'],
  clear: ['Không có cảnh báo đang hoạt động', 'No active alerts'],
  recovered: ['Đã khôi phục', 'Cleared'],
  alertHint: [
    'Web cảnh báo khi nhiệt độ trong nhà trên 32 °C hoặc độ ẩm đất vùng 1 dưới 35%. Số đo hiển thị là giá trị lúc phát cảnh báo. Các ngưỡng này cố định và không điều khiển thiết bị.',
    'Fixed local limits flag indoor temperatures above 32 °C and Zone 1 soil moisture below 35%. Readings show the value when the alert began. Alerts never trigger controls.',
  ],
  critical: ['Nghiêm trọng', 'Critical'],
  warning: ['Cảnh báo', 'Warning'],
  a_water: ['Mất số đo mực nước', 'Invalid water reading'],
  a_low: ['Không đủ nước để bơm', 'Insufficient water for pumping'],
  a_refill: ['Cần cấp thêm nước', 'Refill the tank'],
  a_probe: ['Kiểm tra đầu dò đất vùng 1', 'Check the Zone 1 soil probe'],
  a_dry: ['Đất vùng 1 khô', 'Dry soil in Zone 1'],
  a_light: ['Thiếu số đo ánh sáng', 'Light reading missing'],
  a_sht: ['Thiếu dữ liệu SHT40', 'SHT40 reading missing'],
  a_errors: ['Số lỗi Modbus tăng', 'Modbus error count increased'],
  b_heat: ['Nhiệt độ trong nhà cao', 'Indoor temperature high'],
  b_sensor: ['Thiếu dữ liệu DHT20', 'DHT20 reading missing'],
  offlinea: ['Node A mất kết nối hoặc quá hạn', 'Node A offline or stale'],
  offlineb: ['Node B mất kết nối hoặc quá hạn', 'Node B offline or stale'],
  mqttDown: ['Mất kết nối MQTT', 'MQTT disconnected'],
  cloudDown: ['Mất kết nối CoreIOT', 'CoreIOT disconnected'],
  wait: ['Đang tải…', 'Loading…'],
  range: ['Khoảng thời gian', 'Time range'],
  login: ['Đăng nhập', 'Sign in'],
  access: ['Truy cập nhà kính qua mạng nội bộ.', 'Access your greenhouse over the local network.'],
  username: ['Tên đăng nhập', 'Username'],
  password: ['Mật khẩu', 'Password'],
  logout: ['Đăng xuất', 'Sign out'],
  credentials: ['Sai tên đăng nhập hoặc mật khẩu.', 'Incorrect username or password.'],
  limited: ['Thử lại sau 5 phút.', 'Try again in 5 minutes.'],
  forbidden: ['Bạn chỉ có quyền xem.', 'View only.'],
  viewer: ['Chỉ xem', 'Viewer'],
  operator: ['Vận hành', 'Operator'],
  theme: ['Giao diện', 'Theme'],
  dark: ['Tối', 'Dark'],
  lightTheme: ['Sáng', 'Light'],
  system: ['Hệ thống', 'System'],
  overview: ['Tổng quan', 'Overview'],
  control: ['Điều khiển', 'Controls'],
  history: ['Lịch sử cảm biến', 'Sensor history'],
  events: ['Sự kiện gần đây', 'Recent events'],
  devices: ['Thiết bị', 'Devices'],
  hour: ['60 phút qua', 'Last 60 minutes'],
  temp: ['Nhiệt độ', 'Temperature'],
  humidity: ['Độ ẩm', 'Humidity'],
  light: ['Ánh sáng', 'Light'],
  tank: ['Mực nước', 'Water level'],
  inside: ['Trong nhà', 'Inside'],
  outside: ['Ngoài trời', 'Outside'],
  soil1: ['Ẩm đất · Vùng 1', 'Soil · Zone 1'],
  soil2: ['Ẩm đất · Vùng 2', 'Soil · Zone 2'],
  dry: ['Ngoài không khí', 'In air'],
  estimated: ['Ước tính', 'Estimated'],
  outOfRange: ['Ngoài dải', 'Out of range'],
  soilBoth: ['Độ ẩm đất', 'Soil moisture'],
  adc2: ['ADC · Vùng 2', 'ADC · Zone 2'],
  missing: ['Thiếu dữ liệu', 'No signal'],
  available: ['Đủ nước', 'Water available'],
  refill: ['Cần cấp nước', 'Refill needed'],
  distance: ['Khoảng cách', 'Distance'],
  water_lock: [
    'Bơm bị khóa do thiếu nước hoặc mẫu đo không hợp lệ.',
    'Pump locked. Water is low or the reading is invalid.',
  ],
  locked: ['Không đủ nước', 'Low water'],
  mode: ['Chế độ', 'Mode'],
  manual: ['Thủ công', 'Manual'],
  auto: ['Tự động', 'Auto'],
  pump: ['Máy bơm', 'Water pump'],
  fan: ['Quạt', 'Fan'],
  custom: ['Tùy chỉnh', 'Custom'],
  seconds: ['Thời gian (1–300 giây)', 'Duration (1–300 s)'],
  startPump: ['Bật bơm', 'Start pump'],
  stopPump: ['Dừng bơm', 'Stop pump'],
  startFan: ['Bật quạt', 'Start fan'],
  stopFan: ['Tắt quạt', 'Stop fan'],
  running: ['Đang chạy', 'Running'],
  off: ['Đang tắt', 'Off'],
  bench: ['Mô phỏng tải', 'Bench mode'],
  live: ['Tải thật', 'Live outputs'],
  confirm: ['Xác nhận điều khiển', 'Confirm control'],
  cancel: ['Hủy', 'Cancel'],
  continue: ['Xác nhận', 'Confirm'],
  confirm_auto: [
    'Bật thiết bị sẽ chuyển Node A sang Thủ công. Tiếp tục?',
    'Starting the device switches Node A to Manual. Continue?',
  ],
  confirm_mode: [
    'Đổi chế độ sẽ tắt cả bơm và quạt. Tiếp tục?',
    'Changing mode stops both pump and fan. Continue?',
  ],
  queue: ['Hàng đợi', 'Queue'],
  disk: ['SQLite trên đĩa', 'SQLite on disk'],
  stats: ['Thống kê Gateway', 'Gateway statistics'],
  online: ['Kết nối', 'Online'],
  offline: ['Mất kết nối', 'Offline'],
  unknown: ['Chưa rõ', 'Unknown'],
  stale: ['Quá hạn', 'Stale'],
  updated: ['Cập nhật', 'Updated'],
  ago: ['giây trước', 's ago'],
  empty: ['Đang chờ dữ liệu cảm biến', 'Waiting for sensor readings'],
  disconnected: ['Mất kết nối MQTT', 'MQTT disconnected'],
  reconnecting: ['Đang kết nối lại với Pi…', 'Reconnecting to the Pi…'],
  unavailable: ['Đang chờ mẫu mới từ Node A.', 'Waiting for a fresh Node A reading.'],
  invalid: ['Kiểm tra lại giá trị nhập.', 'Check the input value.'],
  sent: ['Đã gửi lệnh', 'Command sent'],
  pending: ['Đang chờ thiết bị…', 'Waiting for device…'],
  busy: ['Đang chờ trạng thái mới.', 'Waiting for new state.'],
  mismatch: ['Thiết bị chưa chuyển trạng thái', 'Device state has not changed yet'],
  unchanged: ['Trạng thái đã khớp.', 'State already matches.'],
  confirmed: ['Đã xác nhận trạng thái', 'State confirmed'],
  unconfirmed: ['Chưa xác nhận', 'Unconfirmed'],
  cancelled: ['Ngừng chờ phản hồi', 'Tracking cancelled'],
  change: ['Thay đổi', 'Changed'],
  restart: ['Đã đặt lại bộ đếm', 'Sequence reset'],
  error: ['Không thể hoàn tất yêu cầu.', 'Request failed.'],
  metric: ['Chọn thông số', 'Select metric'],
  estimate: ['Còn khoảng', 'About'],
  waitingOff: ['Đang chờ xác nhận tắt', 'Waiting for stop confirmation'],
  origin: ['Địa chỉ truy cập không hợp lệ.', 'Address not allowed.'],
  csrf: ['Tải lại trang để xác thực.', 'Reload to verify the session.'],
  now: ['Vừa xong', 'Just now'],
  nodata: ['Chưa có sự kiện', 'No events yet'],
  pumpUncertain: ['Chưa rõ trạng thái. Có thể gửi lệnh dừng.', 'State unknown. Stop is available.'],
  sourceTime: ['Mốc đo', 'Measured'],
  duration: ['Chu kỳ', 'Period'],
  requested: ['Đã yêu cầu', 'Requested'],
}
const paths = {
  calendar: 'M3 5h18v16H3zM3 10h18M8 3v4M16 3v4M8 15h2M14 15h2',
  plus: 'M12 4v16M4 12h16',
  editPlan: 'M4 16L16 4l4 4L8 20H4zM14 6l4 4',
  grid: 'M3 3h7v7H3zM14 3h7v7h-7zM3 14h7v7H3zM14 14h7v7h-7z',
  chart: 'M3 4v16h18M6 15l4-6 4 3 6-8',
  map: 'M3 6l6-3 6 3 6-3v15l-6 3-6-3-6 3zM9 3v15M15 6v15',
  chip: 'M5 5h14v14H5zM9 9h6v6H9zM9 2v3m6-3v3M9 19v3m6-3v3M2 9h3m-3 6h3m14-6h3m-3 6h3',
  server: 'M3 4h18v6H3zM3 14h18v6H3zM6 7h2m-2 10h2',
  bell: 'M5 10a7 7 0 0 1 14 0v5l2 3H3l2-3ZM10 21h4',
  save: 'M12 3v12m-5-5 5 5 5-5M4 16v5h16v-5',
  thermo: 'M9 14V5a3 3 0 0 1 6 0v9a5 5 0 1 1-6 0ZM12 9v9m-1 0a1 1 0 1 0 2 0 1 1 0 0 0-2 0',
  drop: 'M12 2C10 6 5 10 5 15a7 7 0 0 0 14 0c0-5-5-9-7-13ZM9 15q0 2 2 3',
  sun: 'M17 12a5 5 0 1 1-10 0 5 5 0 0 1 10 0M12 2v2m0 16v2M2 12h2m16 0h2M5 5l1.5 1.5m11 11L19 19M5 19l1.5-1.5m11-11L19 5',
  moon: 'M20 14A9 9 0 0 1 10 3a9 9 0 1 0 10 11Z',
  water: 'M2 7q2.5-3 5 0t5 0 5 0 5 0M2 12q2.5-3 5 0t5 0 5 0 5 0M2 17q2.5-3 5 0t5 0 5 0 5 0',
  leaf: 'M5 18C1 4 15 8 20 3c1 8 0 19-13 16M3 22l11-10',
  pump: 'M2 12h6v-2h8v2h3v5h3v-6q0-3-4-3H6m5-1V4M7 4h8M2 6v8m5-2c0 4 10 4 10 0m3 7v2',
  fan: 'M14 12a2 2 0 1 1-4 0 2 2 0 1 1 4 0M11 10C4-1 22 0 16 7l-3 3M14 12c13-1 4 14 1 6l-2-4M11 14C5 25-3 10 5 11l5 1',
  monitor: 'M3 4h18v13H3zM8 21h8m-4-4v4',
  layers: 'm2 7 10-5 10 5-10 5zM2 12l10 5 10-5M2 17l10 5 10-5',
  logout: 'M10 4H4v16h6m-1-8h12m-5-5 5 5-5 5',
  user: 'M16 8a4 4 0 1 1-8 0 4 4 0 1 1 8 0M4 21v-1a6 6 0 0 1 6-6h4a6 6 0 0 1 6 6v1',
  signal: 'M2 12h5l3-9 4 18 3-9h5',
  play: 'm7 4 12 8-12 8Z',
  stop: 'M5 5h14v14H5z',
}
export function icon(name) {
  return '<i aria-hidden="true"><svg viewBox="0 0 24 24"><path d="' + paths[name] + '"/></svg></i>'
}
let lang = localStorage.lang === 'en' ? 'en' : 'vi'
let theme = localStorage.theme || 'system'
const prefersDark = matchMedia('(prefers-color-scheme:dark)')
export const t = (key) => text[key]?.[lang === 'en' ? 1 : 0] ?? text.error[lang === 'en' ? 1 : 0]
export function fmt(value, digits = 1) {
  return Number.isFinite(value)
    ? value.toLocaleString(lang === 'vi' ? 'vi-VN' : 'en-US', {
        minimumFractionDigits: digits,
        maximumFractionDigits: digits,
      })
    : '—'
}
export const time = (stamp) =>
  new Date(stamp * 1000).toLocaleTimeString('en-GB', { timeZone: 'Asia/Ho_Chi_Minh' })
export function applyPreferences() {
  document.documentElement.lang = lang
  document.documentElement.dataset.theme =
    theme === 'system' ? (prefersDark.matches ? 'dark' : 'light') : theme
  document.querySelectorAll('[data-t]').forEach((el) => (el.textContent = t(el.dataset.t)))
  document
    .querySelectorAll('[data-title]')
    .forEach((el) => el.setAttribute('aria-label', (el.title = t(el.dataset.title))))
  $('theme').innerHTML = icon({ dark: 'moon', light: 'sun' }[theme] || 'monitor')
  $('theme').setAttribute(
    'aria-label',
    ($('theme').title = t('theme') + ' · ' + t(theme === 'light' ? 'lightTheme' : theme)),
  )
  for (const key of ['vi', 'en']) $(key).setAttribute('aria-pressed', key === lang)
}
export function initPreferences(onchange) {
  document.querySelectorAll('[data-icon]').forEach((el) => (el.outerHTML = icon(el.dataset.icon)))
  const update = () => {
    applyPreferences()
    onchange()
  }
  for (const key of ['vi', 'en'])
    $(key).onclick = () => {
      localStorage.lang = lang = key
      update()
    }
  $('theme').onclick = () => {
    localStorage.theme = theme = { system: 'dark', dark: 'light', light: 'system' }[theme] || 'system'
    update()
  }
  prefersDark.onchange = update
  applyPreferences()
}

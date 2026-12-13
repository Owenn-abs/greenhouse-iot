export const $ = (id) => document.getElementById(id)
const text = {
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
  uncalibrated: ['Chưa hiệu chuẩn', 'Uncalibrated'],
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

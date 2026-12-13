# U10 · Giao diện nhà kính trong mạng nội bộ

Mở `http://<IP-LAN-của-Pi>:8080/` từ điện thoại hoặc laptop cùng hotspot. Đăng nhập bằng **viewer** để xem hoặc **operator** để điều khiển. Nút cạnh VI / EN chuyển giữa giao diện hệ thống, tối và sáng. Trình duyệt lưu hai lựa chọn này.

Trang web giao tiếp trực tiếp với Mosquitto trên Pi qua FastAPI. Khi mất Internet, mạng LAN và Mosquitto vẫn phải hoạt động. Các tệp Inter, uPlot 1.6.32, giấy phép, SVG, CSS và JavaScript đều nằm trong `static/`. Không cần CDN hay token CoreIOT.

**Chỉ dùng trên hotspot riêng.** HTTP không mã hóa mật khẩu và cookie khi truyền. Dùng hai mật khẩu riêng cho bản demo. Không chuyển tiếp cổng 8080 ra Internet.

## Đã kiểm tra ở đâu

| Phạm vi | Kết quả |
| --- | --- |
| Máy phát triển | Đã kiểm thử API, phiên đăng nhập, phân quyền, WebSocket, hai phiên cùng gửi lệnh, bộ đếm và dữ liệu quá hạn. SQLite dùng các database WAL tạm. |
| Mosquitto cục bộ trên máy phát triển | Đã thử nhận dữ liệu hai node giả lập, publish và nhận lệnh, ngắt và khởi động lại broker trên một cổng loopback riêng. |
| Trình duyệt | Đã kiểm tra màn hình máy tính, điện thoại, hai ngôn ngữ, hai bảng màu, bơm bị khóa và bơm đang chạy. Ảnh từ bộ thử dùng dữ liệu mô phỏng. |
| Raspberry Pi | Chưa cài hai service, chưa kiểm tra schema, quyền đọc volume, dữ liệu thật hoặc vận hành qua hotspot khi mất Internet. Pi đang tắt lúc thử. |
| Tải thật | Chưa thử điều khiển từ U10. Việc nghiệm thu tải thật do người vận hành thực hiện. |

## Cài lên Pi

Pi cần Python 3.13, `python3-venv`, `curl`, Mosquitto, Docker và quyền sudo. Cần Internet để tải gói Python lúc cài. Kiểm tra SSH đã nhận đúng khóa máy chủ và cổng 8080 còn trống. Máy Windows cần Python, OpenSSH và cấu hình SSH cho Pi.

Từ thư mục `gateway/` trên máy phát triển, chạy trong terminal tương tác khi Pi đã bật.

```powershell
python -B -m web.deploy owennn-gateway
```

Có thể thay alias bằng `owen@<IPv4-của-Pi>`. Script `web/deploy.py` trên máy phát triển gửi gói có danh sách file cố định, kiểm tra SHA-256 rồi giải nén vào thư mục riêng `~/gh-u10-…` trên Pi. Script dùng IPv4 phía máy chủ của phiên SSH. Nó không thay đổi checkout, nhánh Git, Mosquitto, container hoặc firmware.

- [prepare.sh](prepare.sh) tạo môi trường Python riêng trong thư mục mới.
- [install.sh](install.sh) đọc tài khoản và cổng Mosquitto từ `~/projects/greenhouse-iot/gateway/.env`. [configure.py](configure.py) đặt broker là `127.0.0.1`, giới hạn địa chỉ web theo IP của Pi và `owennn-gateway.local`. Cấu hình được lưu ở `/etc/gh-web/web.env` với quyền `0600` của root.
- Nhập mật khẩu SSH và sudo ngay tại terminal nếu được hỏi. Lần đầu, đặt hai mật khẩu khác nhau dài 12–256 ký tự khi CLI lần lượt hỏi `viewer` và `operator`. Chỉ hash Argon2id được lưu trong `/etc/gh-web/users.json`, quyền `0600` của `gh-web`.
- Script kiểm tra bảng `messages`, cài và bật `gh-gateway-monitor` cùng `gh-web`, kiểm tra trang đăng nhập rồi dùng [check.py](check.py) lắng nghe tối đa 35 giây. Client kiểm tra có ID riêng, chỉ đếm mẫu mới. Nếu chu kỳ dài hoặc node đang tắt, kết quả có thể là `unknown` hay `offline`.

Nếu đã có gói tar trên Pi, có thể chạy thủ công trong một thư mục mới. Đặt biến `LAN_IP` bằng IP hiện tại của Pi.

```bash
release=$(mktemp -d "$HOME/gh-u10-XXXXXXXX")
tar -xzf "$HOME/gh-web.tar.gz" -C "$release"
cd "$release"
bash web/prepare.sh
bash web/install.sh "$LAN_IP"
```

Khi IP đổi, chạy lại `bash web/install.sh "$LAN_IP"` trong thư mục đã chuẩn bị. Hai tài khoản hiện có được giữ lại. Có thể cập nhật riêng `WEB_HOST` và `WEB_ORIGINS` trong `/etc/gh-web/web.env` bằng `sudoedit` rồi khởi động lại `gh-web`. Địa chỉ trong `WEB_ORIGINS` phải khớp cả giao thức, tên máy hoặc IP và cổng.

## Kiểm tra và vận hành

```bash
systemctl is-active gh-web gh-gateway-monitor
systemctl is-enabled gh-web gh-gateway-monitor
sudo journalctl -u gh-web -u gh-gateway-monitor -n 30 --no-pager
cat /run/gh-gateway-monitor/status.json
sudo /usr/bin/python3 -I -B /opt/gh-web/web/gateway_monitor.py --check
curl -s -o /dev/null -w '%{http_code}\n' "http://$LAN_IP:8080/api/state"
```

Khi chưa đăng nhập, API phải trả về `401`. Đăng nhập bằng tài khoản xem, đối chiếu số liệu và thời điểm cập nhật hai node với MQTT. Thử ngắt riêng Internet, giữ LAN hoạt động rồi tải lại trang. Kiểm tra biểu đồ tiếp tục nhận dữ liệu và trạng thái CoreIOT phản ánh log Gateway. Không cần bật tải để kiểm tra các bước này.

Đổi cả hai mật khẩu và hủy các phiên cũ bằng hai lệnh sau.

```bash
sudo /opt/gh-web/venv/bin/python -I -B /opt/gh-web/web/manage_users.py
sudo systemctl restart gh-web
```

Khởi động lại hai service U10 bằng `sudo systemctl restart gh-gateway-monitor gh-web`. Để ngừng và tắt tự khởi động, dùng `sudo systemctl disable --now gh-web gh-gateway-monitor`. Việc dừng web không gửi lệnh tắt tải đến Node A. Lịch sử, sự kiện và phiên đăng nhập trong RAM mất khi khởi động lại web.

## Đường đi của dữ liệu

| Thành phần | Chức năng |
| --- | --- |
| [main.py](main.py), [auth.py](auth.py) | Một worker FastAPI. Cookie HttpOnly, SameSite Strict, phiên 8 giờ. Mỗi cặp IP và tài khoản được phép sai 5 lần trong 5 phút. Kiểm tra Host và Origin, thêm CSRF token khi đã đăng nhập và gửi POST. |
| [mqtt_client.py](mqtt_client.py), [state.py](state.py) | Paho 2.x dùng ID `gh-local-web`, tự kết nối và đăng ký lại. Theo dõi LWT và tuổi mẫu bằng đồng hồ monotonic. Giữ tối đa 60 phút và 3.600 mẫu mỗi node, 100 sự kiện. |
| [commands.py](commands.py) | Kiểm tra quyền điều khiển ở API, sau đó kiểm tra kiểu, giới hạn, trạng thái, yêu cầu xác nhận và lệnh đang chờ dùng chung giữa các phiên. |
| [gateway_monitor.py](gateway_monitor.py) | Service riêng đọc log Docker và SQLite. Ghi nguyên tử `/run/gh-gateway-monitor/status.json` mỗi 5 giây, quyền `0644`. Tài khoản web chỉ đọc file trạng thái, không có quyền Docker. |
| [static/js/app.js](static/js/app.js), [ui.js](static/js/ui.js), [chart.js](static/js/chart.js) | Trạng thái, điều khiển, bản dịch và biểu đồ. Thời gian hiển thị theo UTC+7. |

### Topic và dữ liệu

- Node A gửi `gh/node-a/telemetry`, `gh/node-a/status` và `gh/node-a/info`. Web dùng SHT40 cho ngoài trời, BH1750 cho ánh sáng, MKE-S01 cho bể nước và ADC đất vùng 1. `simulated` mô tả ngõ ra Bench/Live. Vùng 1 chỉ hiển thị phần trăm hợp lệ. Mẫu ngoài không khí hoặc ADC từ 3500 được đánh dấu riêng.
- Node B gửi `tele/gh-node-b/SENSOR` và `tele/gh-node-b/LWT`. DHT20 đo trong nhà. `ANALOG.A1` chỉ hiển thị ADC vùng 2 vì chưa hiệu chuẩn.
- Mặc định mỗi node có chu kỳ 10 giây. `gh/node-a/attributes` chứa chu kỳ **yêu cầu** từ 1 đến 3600 giây. Web đợi ba khoảng đo ổn định để ước lượng chu kỳ, bỏ qua các thay đổi tải và phản hồi lệnh đang chờ. Khi ESP32 thay đổi chu kỳ dài hơn, dữ liệu có thể tạm báo quá hạn trước khi đủ mẫu. Node B ưu tiên `TelePeriod` trong `stat/gh-node-b/RESULT` từ 10 đến 3600 giây.
- Dữ liệu quá hạn sau `max(30, 3 × chu kỳ)` giây. Sau khi kết nối lại cần mẫu mới. Web bỏ qua telemetry retained. Khi thiếu mẫu, giao diện hiển thị `—`, vẫn giữ dữ liệu cũ trên biểu đồ theo thời gian thu nhận.

### Điều khiển

Chỉ operator được gửi `setPump`, `setFan` hoặc `setMode` tới `gh/node-a/cmd`, QoS 0, retain false. Không retry. Khi MQTT còn kết nối, lệnh tắt luôn được ưu tiên, kể cả lúc lệnh bật đang chờ. Gửi OFF khi node mất kết nối không đảm bảo node nhận được lệnh.

- Khóa bật khi mất kết nối hoặc Node A thiếu mẫu mới. Bơm cần mức nước hợp lệ từ 20% và `tank_water_available=true`. Ngưỡng nhắc cấp nước 35 cm độc lập với ngưỡng khóa bơm.
- Chọn 5, 10, 30, 60 giây hoặc nhập 1–300 giây. Đếm ngược chỉ là ước lượng từ thời điểm web gửi lệnh sau khi trạng thái bật được xác nhận. Với lệnh từ nguồn khác, chỉ hiển thị trạng thái. Khi về 0 vẫn chờ telemetry báo tắt.
- Bật từ Auto cần xác nhận. Tắt thủ công có thể đưa Node A về Manual. Khi đổi mode trong lúc tải đang chạy, giao diện cảnh báo cả hai tải sẽ tắt.
- HTTP `202` cho biết lệnh đã được gửi tới MQTT client. Trong 5 giây tiếp theo, web tìm `seq` mới có trạng thái phù hợp. Gói chưa khớp không chứng minh firmware từ chối. Nếu mất kết nối hay bộ đếm reset, web hủy theo dõi. Telemetry không xác nhận dòng điện hoặc chuyển động của tải.

### Trạng thái Gateway

Chạm **Hàng đợi** để xem nguồn và mốc đo. Monitor đọc `storageMsgCount` trong thống kê tối đa 90 giây. Khi cloud mất kết nối hoặc thiếu thống kê mới, monitor thử đọc các file `*.db` trong volume `tb-gw-data` bằng `mode=ro`. Mỗi file được kiểm tra bảng `messages` trước khi đếm. Cần truy cập được WAL/SHM. Chỉ số SQLite chỉ tính bản ghi trên đĩa, không tính phần trong RAM. Khi monitor dừng gửi báo cáo từ 16 giây trở lên, web hiển thị trạng thái chưa rõ. Mất cloud không chặn điều khiển LAN.

### API

`POST /api/login` cấp cookie và CSRF token. `GET /api/session`, `/api/state`, `/api/history` và `/api/events` yêu cầu đăng nhập. `POST /api/logout` và `POST /api/commands` yêu cầu header `X-CSRF-Token`. UI thêm `X-Confirm-Action: yes` sau khi người vận hành xác nhận trong hộp thoại. `/ws` kiểm tra cookie và Origin khi mở, đóng khi phiên hết hạn. API và WebSocket dùng chung một tiến trình.

## Chạy lại kiểm thử cục bộ

Chạy từ `gateway/` trong môi trường Python riêng. Có thể truyền đường dẫn đến trình duyệt Chromium đã cài đặt làm đối số thứ hai của `preview`, hoặc cài Chromium của Playwright như bên dưới.

```bash
python -m pip install -r web/requirements-test.txt
python -m pytest -q web/tests
python -m playwright install chromium
python -m web.tests.preview ../../u10-preview
```

`web/tests/test_mosquitto.py` dùng Mosquitto tạm với cấu hình riêng và cổng ngẫu nhiên chỉ trên loopback. Test tự bỏ qua nếu máy chưa cài Mosquitto. `web/tests/preview.py` dùng broker trong RAM, tài khoản tạm và chặn tài nguyên ngoài máy. Không dùng tài khoản, IP hoặc thiết bị của nhà kính.

# PrintDeck V9.0 — Product Edition

Nền firmware: PrintDeck V8.9.4 Stable. Dành cho Waveshare ESP32-S3-Zero và ST7789 2 inch 320×240, Arduino IDE, TFT_eSPI đã cấu hình sẵn.

## Cài đặt
1. Giữ bản V8.9.4 đang chạy và xuất backup Configuration / Display từ Settings. Backup không chứa thông tin đăng nhập; lưu riêng thông tin cần thiết.
2. Đặt sketch V9.0 trong thư mục `PrintDeck_V9_0_GPIO13` cùng tên file .ino. Mở Arduino IDE.
3. Dùng lại board ESP32-S3, flash size, PSRAM, USB CDC, partition scheme và thư viện của bản V8.9.4. Không sửa TFT_eSPI User_Setup. Thư viện chính: WiFiManager, PubSubClient, ArduinoJson 7, TFT_eSPI, Adafruit SHT4x.
4. Biên dịch kiểm tra kích thước ứng dụng. Nếu dùng OTA, giữ partition có hai app slot và kiểm tra file .bin vừa slot đích. Không nạp file merged hoặc partition table qua OTA.
5. Upload USB (không bật Erase All Flash nếu muốn giữ cấu hình) hoặc Export Compiled Binary rồi cập nhật app .bin qua Settings > Firmware update theo hướng dẫn arming/code trên TFT. Chỉ cập nhật khi máy in đang rảnh.
6. Mở lại Dashboard và làm mới trang. Không cần xóa NVS hoặc cấu hình lại khi cập nhật bình thường.

## Cài đặt lần đầu (nếu chưa có cấu hình)
- Kết nối Wi-Fi PrintDeck-Setup. Mật khẩu AP mặc định: `PrintDk!`. Địa chỉ cấu hình xuất hiện trên TFT.
- Chọn mạng Wi-Fi 2.4 GHz, nhập mật khẩu mạng, IP nội bộ máy in, LAN Access Code, serial.
- Chọn LAN nếu máy cho phép điều khiển MQTT nội bộ, Hybrid nếu chỉ giám sát. Hybrid không phải cầu nối điều khiển Cloud.
- Nên đặt mật khẩu web riêng (8–63 ký tự ASCII in được, không khoảng trắng). Nếu không đặt, web admin dùng access code theo cơ chế kế thừa.
- Mở Settings > Web QR trên TFT để lấy địa chỉ Dashboard. Username: admin. Thêm lối tắt trên điện thoại qua trình duyệt.
- Khôi phục mật khẩu web/cấu hình: giữ EC11 và nút Stop ngoài khi bật nguồn, sau đó thả. Không nhấn giữ BOOT để tránh factory reset.

## Giữ nguyên dây kết nối
| Tín hiệu | GPIO |
|---|---:|
| EC11 A | 13 |
| EC11 B | 10 |
| EC11 nút nhấn | 4 |
| Pause / Resume | 2 |
| Stop | 1 |
| SHT41 SDA | 8 |
| SHT41 SCL | 9 |
| WS2812B data (mặc định firmware) | 3 |
| Factory reset BOOT | 0 |

Các chân TFT theo cấu hình TFT_eSPI đã có, không được tự ý đổi dây. Không thay đổi nguồn hay mạch đang hoạt động.

## Kiểm thử sản phẩm
- Mở Settings > Product Center để xem phiên bản, framebuffer, Wi-Fi/MQTT, sensor, LED driver, OTA, Safe Mode, bộ đếm lỗi Dashboard, RAM.
- Kiểm tra nút/EC11, cảm biến và LED bằng Offline Demo > Hardware Self-Test; không dùng nút Stop khi live để kiểm tra phần cứng.
- [ ] Logo khởi động, theme, screensaver và tự thức dậy khi có job mới.
- [ ] Nozzle màu tím / Bed màu xanh, gia nhiệt sau FINISH, giới hạn 50–300°C / 30–100°C.
- [ ] AMS Lite 4 cuộn hoặc External Spool theo dữ liệu máy; màu và trạng thái đúng.
- [ ] Dashboard và lối tắt di động, mật khẩu quản trị, backup.
- [ ] LAN Only và Hybrid, các thao tác nhiệt độ và trục được giám sát trực tiếp; không có Verify dư thừa. Home/jog vẫn có thời gian chờ tự động, không có xác nhận vị trí cơ khí.
- [ ] Wi-Fi mất/kết nối lại và MQTT phục hồi; không có lệnh tự gửi lại.
- [ ] Telegram, cảnh báo HMS, hoàn thành/dừng/lỗi, lịch sử in.
- [ ] Chạy thử độ bền 1 giờ, sau đó 24 và 72 giờ.

## Reliability Test
Settings > Reliability test. Chọn 1 / 24 / 72 giờ. Theo dõi thời gian telemetry, RAM đầu/cuối/tối thiểu, khối RAM liên tục lớn nhất, lỗi MQTT JSON, lỗi dựng JSON Dashboard, độ trễ vòng lặp, sensor và LED. Chạy thiết bị bình thường, không tạo tải máy in bắt buộc. Xuất summary và CSV trước khi reboot hoặc OTA; kết quả chỉ nằm trong RAM, việc reboot sẽ xóa phép thử. Kết quả là số đo quan sát, không phải chứng nhận phần cứng hay an toàn.

## Giới hạn bản phát hành
- Đã kiểm thử bằng C++ mô phỏng logic soak, các mốc thời lượng, rollover millis, dừng, giới hạn mẫu; kiểm tra cú pháp JavaScript Dashboard/Personalization và đối chiếu các khối control/network/pin với V8.9.4.
- Chưa biên dịch toàn bộ sketch bằng Arduino IDE, chưa chạy trực tiếp trên ESP32-S3, chưa thực hiện bài kiểm tra vật lý 72 giờ. Kích thước flash/RAM thực tế cần kiểm tra sau khi build.
- Giữ nguyên LAN HTTP và TLS không xác thực chứng chỉ máy in như V8.9.4. Chỉ dùng trong mạng tin cậy; không mở port trực tiếp ra Internet.
- Thiết kế PCB/vỏ, pin, cảm biến hiện diện và truy cập ngoài LAN không nằm trong bản firmware này.

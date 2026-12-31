# Cài đặt, build và rollback — Arduino IDE

## 1. Chuẩn bị

- Phần cứng đã chạy V9.0.1: Waveshare ESP32-S3-Zero, TFT ST7789 2 inch, EC11, Pause/Resume, Stop, SHT41, LED WS2812B (nếu có).
- Arduino IDE và ESP32 board package **đúng phiên bản đang chạy V9.0.1**.
- Thư viện đang dùng: TFT_eSPI, WiFiManager, PubSubClient, ArduinoJson 7, Adafruit SHT4x, Adafruit BusIO/Unified Sensor (phụ thuộc), thư viện có sẵn trong Arduino ESP32.
- Giữ Flash size, PSRAM, USB CDC on boot, USB Mode, flash frequency/mode, partition scheme như bản đang chạy. Không suy ra số MB chỉ từ tên board vì có nhiều biến thể.
- ESP32 Arduino core 3.x là cấu hình cần kiểm thử cho RMT LED đang dùng. Core/version chính xác không có biên bản xác nhận ở gói này: lấy từ máy build V9.0.1, không tự chuyển core.
- TFT_eSPI User_Setup phải giữ như máy build thật. Tham chiếu `config/tft/User_Setup.reference.h` chỉ là bản trích macro active từ file người dùng đã cung cấp trước đây; so sánh trước khi dùng. Không tự chép đè User_Setup khi đang ổn định.

## 2. Verify

1. Giải nén repository, mở trực tiếp `firmware/PrintDeck_V10_0_Alpha1/PrintDeck_V10_0_Alpha1.ino`.
2. Kiểm tra đủ 20 tab. Arduino IDE tự ghép chúng và biên dịch .cpp trong src/.
3. Chọn đúng board và mọi tuỳ chọn Tools từ V9.0.1. Nhấn Verify. Nếu lỗi về header, kiểm tra đã giải nén đúng cấu trúc, không copy riêng một tab.
4. Lưu log build, app size, free flash dự kiến. Chỉ khi Verify thành công và app vừa partition mới chuyển sang upload.
5. Có thể dùng Arduino CLI đã cài đặt (không tự cài core/thư viện):
   ```bash
   arduino-cli board list
   arduino-cli core list
   arduino-cli lib list
   export PRINTDECK_FQBN='THAY_BANG_FQBN_DAY_DU_CUA_BAN'
   bash tools/build_arduino.sh
   ```
   Giữ file cấu hình TFT_eSPI trên máy build như IDE. FQBN phải bao gồm các option từ build ổn định. Thư mục build/ được Git bỏ qua.

## 3. Backup và flash

- Xuất backup Configuration và Display từ Dashboard V9.0.1. Backup không gồm toàn bộ credentials/profiles; ghi riêng các thông tin cần thiết trong kho bảo mật.
- Lưu app .bin của bản ổn định hoặc nguồn + toolchain để build lại. Giữ kết quả Reliability Test nếu cần vì log RAM sẽ mất sau reboot.
- Nạp USB khi máy in rảnh; không bật Erase All Flash. Không upload partition table/bootloader khác với cấu hình đang dùng. Nếu chọn OTA, kiểm tra cả hai app slot, dung lượng .bin và hướng dẫn arming/code trên TFT; chỉ app .bin, không dùng merged .bin.
- Lần đầu: khi không có cấu hình, dùng PrintDeck-Setup, xem mật khẩu trên TFT, nhập thông tin Wi-Fi 2.4 GHz và printer LAN. Thiết lập mật khẩu web riêng trong Settings; không chia sẻ access code trong Git.
- Sau upload, mở Serial monitor 115200; kiểm tra PSRAM, độ phân giải 320×240, sprite, mạng, MQTT; Product Center sẽ hiện V10.0 Alpha 1 hoặc 10.0.0-alpha.1 trong JSON. Nếu giao diện cache cũ, refresh trình duyệt.
- Chạy checklist trong TEST_PLAN_VI.md. Không thử lệnh nhiệt độ/Home/Jog/Stop live khi chưa qua offline demo và kiểm tra policy.

## 4. Rollback

Nếu lỗi màn hình, mất kết nối, control hoặc reboot: ngừng thử lệnh, dùng màn hình/điều khiển chính thức của máy in. Nạp lại app V9.0.1 đã backup hoặc sketch nguyên bản ở `reference/PrintDeck_V9_0_1_GPIO13/` bằng đúng toolchain/partition. Không xóa NVS trừ khi đã backup và có lý do. Kiểm tra lại credentials, cấu hình printer, LAN/Hybrid, LED và hiển thị. Nếu lỗi persists, trả lại cấu hình known-good của TFT_eSPI và board.

## 5. Hồ sơ build cần lưu vào repo (không credentials)

| Thông số | Điền từ build thực tế |
|---|---|
| Board/FQBN và variant | |
| IDE / ESP32 core | |
| Flash / PSRAM / flash mode | |
| Partition scheme / app slot bytes | |
| USB mode / USB CDC | |
| TFT_eSPI, ArduinoJson, WiFiManager, PubSubClient, SHT4x phiên bản | |
| App binary size / RAM khi idle | |
| Kết quả offline / live / soak | |

Gói này không chứa .bin vì môi trường tạo release không có Arduino CLI/ESP32 toolchain đã cài và không thể xác nhận đúng option vật lý.

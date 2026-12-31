# PrintDeck V10.0 Alpha 1 — Modular Foundation

**Release:** `v10.0.0-alpha.1` · **2026-12-31** · **Target:** PrintDeck Mini / Waveshare ESP32-S3-Zero + ST7789 2" (320×240 landscape)

Bản phát hành nguồn đầu tiên theo cấu trúc repository, dựa trên firmware V9.0.1 GPIO13. Mục tiêu của Alpha 1 là tái tổ chức code để có thể đổi phần cứng trong tương lai, **không thêm tính năng, không đổi dây, không đổi NVS hay chính sách điều khiển máy in**.

![Kiến trúc Alpha 1](docs/diagrams/architecture.png)

## Trạng thái

- [x] 20 tab Arduino được phân nhóm theo trách nhiệm, giữ đúng thứ tự source của V9.0.1.
- [x] Board profile tập trung; CoreConfig và TelemetryRules được tách thành module C++ thực sự.
- [x] Atlas font (kèm giấy phép OFL), biểu tượng web và ba trang HTML được tách khỏi logic.
- [x] Native test C++ / kiểm tra JavaScript / kiểm tra tái dựng nguồn gốc đã chạy thành công.
- [ ] Biên dịch full firmware bằng toolchain ESP32 và xác minh kích thước app / slot OTA.
- [ ] Kiểm tra offline demo và thiết bị thật, soak 1/24/72 giờ.

**Alpha source release, chưa phải firmware stable hoặc file .bin sẵn để nạp.** Không cập nhật thiết bị đang điều khiển máy in trước khi hoàn thành checklist.

## PrintDeck Demo Gallery

![PrintDeck Mini - CAD V1.1.2](docs/demo/printdeck_cad_hero.png)

*CAD visualization of the PrintDeck Mini enclosure. Firmware: V10.0 Alpha 1 — Modular Foundation. Rendered from the V1.1.2 complete STEP assembly, not a photograph.*

## TFT Display Interface

PrintDeck V10.0 Alpha 1
2-inch TFT Display | 320 × 240 | ESP32

![PrintDeck TFT Demo](docs/demo/tft/overview.png)

*Simulated screens using sample telemetry.*

### Web Dashboard — offline preview

[Open / download the self-contained HTML demo](docs/demo/dashboard_offline_demo.html).

Download the HTML and open it in a modern local browser. It uses the actual V10.0 Alpha 1 Dashboard HTML, CSS and JavaScript with explicitly simulated monitor-only telemetry. No configured printer, credentials or remote requests are supplied. Printer commands and external requests are blocked; individual settings subpages are not available offline. The mock fixture is also provided as demo_telemetry.json. JS syntax was checked, but the live browser rendering could not be checked in the current execution environment.

### Hardware design

| Front view | Rear cover removed |
|---|---|
| ![Front](docs/demo/printdeck_cad_front.png) | ![Internal CAD](docs/demo/printdeck_cad_rear.png) |

| Encoder bracket P14 | Encoder mounting |
|---|---|
| ![P14 detail](docs/demo/printdeck_p14_detail.png) | ![P14 mount](docs/demo/printdeck_p14_mount.png) |

### Firmware architecture and GPIO reference

![Alpha 1 architecture](docs/demo/printdeck_architecture.png)

![GPIO map](docs/demo/printdeck_gpio.png)

## Bắt đầu

1. Đọc [hướng dẫn cài đặt/build](docs/BUILD_VI.md) và [sơ đồ phần cứng](docs/HARDWARE_VI.md).
2. Giữ firmware V9.0.1 đang dùng và xuất backup cấu hình từ Dashboard. Giữ riêng thông tin nhạy cảm.
3. Mở `firmware/PrintDeck_V10_0_Alpha1/PrintDeck_V10_0_Alpha1.ino` bằng Arduino IDE (giữ nguyên tên thư mục sketch).
4. Dùng đúng ESP32 Arduino core, cấu hình board, partition, USB CDC, Flash/PSRAM và các thư viện đang chạy được với V9.0.1. Giữ User_Setup TFT_eSPI thực tế.
5. Verify trước; nếu thành công mới tiến hành [kiểm thử nghiệm thu](docs/TEST_PLAN_VI.md).

## Repository

```text
firmware/PrintDeck_V10_0_Alpha1/   Sketch Arduino và 19 tab chức năng
  src/core/                      CoreConfig, TelemetryRules (.h/.cpp)
  src/hardware/                  BoardMini.h
  src/assets/                    Atlas font + icon PNG nhúng
  src/web/generated/             HTML PROGMEM (sinh từ web/)
web/                             3 trang HTML nguồn, có CSS/JS
config/tft/                      User_Setup tham chiếu (không tự áp dụng)
hardware/cad/                    Lưu bản CAD V1.1.2 nguyên gốc
reference/                       Nguồn rollback V9.0.1 nguyên byte
docs/                            Kiến trúc, build, Git, hardware, checklist
tools/                           Build helper, embed HTML, audit và native test
tests/                           Test C++ độc lập
.github/workflows/               CI kiểm tra source và native trên GitHub
```

## Phát triển

- [Kiến trúc và bản đồ module](docs/ARCHITECTURE_VI.md)
- [Hướng dẫn Git và versioning](docs/GIT_VI.md)
- [Release notes](CHANGELOG.md)
- [Kết quả kiểm tra release](docs/RELEASE_VALIDATION.md)
- [Third-party notices](THIRD_PARTY_NOTICES.md)

Chạy kiểm tra trong Bash/WSL/Linux/macOS có Python 3, Node.js và g++:

```sh
python3 tools/verify_foundation.py
bash tools/test_native.sh
```

Khi chỉnh một trang web, sửa file tương ứng ở `web/`, sau đó:

```sh
python3 tools/embed_web.py --write
python3 tools/embed_web.py
```

`verify_foundation.py` là audit đóng băng của **Alpha 1**: thay đổi logic có chủ đích sau tag này sẽ khiến kiểm tra tương đương fail; nhánh tiếp theo phải cập nhật chiến lược test thay vì tự động làm mới chuẩn gốc để che thay đổi.

## Bảo mật

Dashboard LAN vẫn là HTTP và MQTT TLS đến máy in chưa xác thực chứng chỉ, giống V9.0.1. Không mở port thẳng ra Internet. Không commit mật khẩu Wi-Fi, LAN Access Code, serial thực tế nếu cần riêng tư, Telegram token hoặc file backup cá nhân. Chưa cấp license cho toàn dự án; xem notices trước khi công khai.

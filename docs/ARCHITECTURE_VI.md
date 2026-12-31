# Kiến trúc Modular Foundation

## Mục tiêu và giới hạn

Alpha 1 dùng refactor theo từng bước thay vì chuyển ngay toàn bộ sketch thành nhiều translation unit. Arduino sẽ nối file .ino chính trước, các tab .ino khác theo tên chữ-số; các biến dùng chung và thứ tự khởi tạo toàn cục được giữ như V9.0.1. Đừng đổi tiền tố số hoặc thứ tự tab tùy tiện. Các tab là khối trách nhiệm, **chưa phải service độc lập**. Chỉ TelemetryRules hiện là translation unit riêng; BoardMini và CoreConfig là interface cấu hình dạng header.

![Kiến trúc đang triển khai](diagrams/architecture.svg)

## Bản đồ code thực tế

| File/tab | Vai trò |
|---|---|
| PrintDeck_V10_0_Alpha1.ino | Thư viện, kiểu dữ liệu, state và forward declarations dùng chung |
| 01_Preview | PreviewCodec, PreviewWorker, dữ liệu preview |
| 02_DisplayHelpers | State label, thời gian/nhiệt độ, renderer font, boot/logo |
| 03_InputSensorClock | ISR EC11, nút, cảm biến môi trường, đồng hồ |
| 04_ThemeBacklightLED | Theme, lưu chỉnh UI, backlight, lịch sử môi trường, LED scene |
| 05_Analytics | Job/thermal analytics, lịch sử và dữ liệu quan sát |
| 06_EventJournal | Journal, link reliability và notice option |
| 07_NotificationsAlerts | Telegram, alert, hàng đợi tác vụ |
| 08_ScreenRendering | Vùng redraw, TFT dashboard/trang/menu và setup screen |
| 09_Configuration | Xác thực cấu hình, NVS, nạp/lưu cấu hình |
| 10_WiFiProvisioning | WiFiManager onboarding, setup secrets |
| 11_MQTTNetwork | Telemetry/AMS, lệnh vật lý, reconnect |
| 12_WebAuth | Auth, HTTP helpers, pending action |
| 13_OTA_UISettings | OTA arming/upload, UI web settings |
| 14_WebDashboard | Dashboard JSON, shared control path, web routes, icon |
| 15_AutomationFleetProfiles | Automation, fleet, recovery, personal style, backup và route |
| 16_PrintIntelligence | Web intelligence và các API read-only |
| 17_ManagementRoutes | Routes quản trị, product center, diagnostics, demo, QR, discovery |
| 18_FactoryReset | BOOT hold và factory reset |
| 19_AppLifecycle | setup() và loop() duy nhất |

Các chức năng phụ thuộc xuyên tab như trong baseline, không ép chia loại để tránh đổi thứ tự/behavior.

### Module thật đã tách

- `src/hardware/BoardMini.h`: nguồn cấu hình GPIO ngoại vi, kích thước landscape, encoder; TFT SPI vẫn do TFT_eSPI quản lý. Macro EXTERNAL_WS2812_PIN vẫn có thể override như V9.0.1.
- `src/core/CoreConfig.h`: STALE_MS = 90000 ms, dùng chung với native tests.
- `src/core/TelemetryRules.{h,cpp}`: freshTemp901 và fanPercent, không phụ thuộc Arduino/ESP32.
- `src/assets/VisualFontAtlas.h`, `WebIcons.h`: bytes và license giữ nguyên. Chỉ include tại vị trí cũ.
- `web/{dashboard,personalization,intelligence}.html`: source HTML/CSS/JS nguyên nội dung ngoài nhãn version.
- `src/web/generated/*.h`: tạo bằng tools/embed_web.py, giữ PROGMEM và phạm vi biến cũ; không dùng filesystem trên ESP32.

## Luồng dữ liệu và control

```mermaid
flowchart LR
  P[Bambu Lab printer] -->|MQTT report| M[MQTT parser]
  M --> S[PrinterData / AMS state]
  S --> T[TFT renderer]
  S --> W[Web dashboard]
  S --> N[History / Telegram / LED]
  B[EC11 / Buttons] --> C[Existing control policy]
  W -->|Authenticated allowlist| C
  C -->|LAN / freshness / context checks| Q[Existing command publisher]
  Q -->|MQTT request| P
```

Không có đường ghi lệnh mới. Các check command context, session, job, cooldown, freshness, LAN/Hybrid, auth và CSRF giữ nguyên. Hybrid là monitoring theo chính sách sẵn có, không thêm cloud control. Các worker, queue, thời điểm service trong loop() và giới hạn cấp phát RAM vẫn theo V9.0.1.

## Hướng Alpha 2–Stable

1. Chụp kết quả build và regression V10 Alpha 1 trên phần cứng hiện tại.
2. Alpha 2: tách display/input/sensor/LED thành driver interface thực sự (IDisplay, IInput, IEnvironmentSensor, ILed). Tách UI theo kích thước màn hình, không bắt UI 320×240 chạy nguyên xi trên LCD 7".
3. Alpha 3: tách state, parser và control policy thành .cpp với API rõ ràng; dùng fixture MQTT và test offline.
4. Beta: tách web, network, storage, recovery và notification. Thêm target build thứ hai khi có board/pin map đã xác minh.
5. Stable: build, regression và soak đạt trên Mini trước khi tuyên bố HAL hoàn chỉnh.

Chưa có target 7 inch, LVGL, PlatformIO chính thức, remote gateway hoặc các feature flag cắt module compile-time. Chúng là mục tiêu tương lai, không phải tính năng v10 Alpha 1.

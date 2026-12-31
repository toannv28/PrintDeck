# Checklist release và kiểm thử thực tế

## Kết quả tạo gói (đã chạy)

- [x] SHA-256 baseline đúng 710.664 byte; tái dựng nguồn tương đương chính xác sau khi hoàn tác move và nhãn phiên bản.
- [x] 20 tab đầy đủ, thứ tự xác định, mỗi khối cân bằng braces cơ bản; chỉ một setup() / loop().
- [x] 3 trang HTML khớp byte với PROGMEM header sinh từ source.
- [x] Node --check 3 script chính của Dashboard, Personalization, Print Intelligence.
- [x] Native C++11 tests: freshness, sentinel, millis rollover, fan range, GPIO conflict đối với profile tham chiếu.
- [x] C++11 host compile các header font/icon/HTML đã tách (PROGMEM stub).
- [x] Kiểm tra archive CAD và các file source trích xuất đúng nguyên bản.

Audit không phải chứng minh tương đương nhị phân hoặc hành vi runtime. Chưa verify toàn bộ sketch bằng Arduino CLI hoặc hardware.

## Gate A — build

- [ ] Ghi nhận board package, các lib version và Tools options V9.0.1.
- [ ] Verify V10, ghi app size và RAM ước tính.
- [ ] Xác minh app vừa partition; OTA slot nếu dùng.
- [ ] Kiểm tra log warm/cold reboot; không lỗi boot, không loop.
- [ ] USB rollback đã chuẩn bị.

## Gate B — offline demo (không lệnh máy in)

- [ ] Logo / version; TFT 320×240, fonts, theme, brightness.
- [ ] EC11 A/B/button, Pause/Stop hardware self-test (offline).
- [ ] SHT41 và LED (đúng thiết lập hiện có).
- [ ] Screensaver, QR/UI.
- [ ] Kiểm tra warm reboot, BOOT không vô tình bị giữ.

## Gate C — live regression, máy in rảnh

- [ ] Wi-Fi và MQTT tự reconnect, trạng thái unknown/stale đúng; không lệnh gửi lại.
- [ ] Nozzle/Bed và target/freshness đúng, cả giá trị 0, offline.
- [ ] AMS/external spool, Fleet, preview (nếu có PSRAM).
- [ ] Web login, CSRF và session, JSON, hiển thị Dashboard.
- [ ] Backup/restore phù hợp, NVS giữ giá trị V9.0.1 sau update.
- [ ] Hybrid không ghi lệnh ngoài policy; lệnh vật lý và web LAN kiểm tra context/freshness đúng trước khi thao tác có giám sát.
- [ ] OTA arming/code đúng, không thử OTA trong job.
- [ ] Telegram, cảnh báo, analytics/log, hoàn tất job.

## Gate D — soak

- [ ] 1h, 24h, 72h Reliability Test; lưu summary / CSV riêng (không commit credential).
- [ ] Free heap đầu/cuối/min, largest free block, max loop gap, lỗi MQTT/JSON, LED/sensor và reconnect quan sát được.
- [ ] So sánh với V9.0.1 trên cùng config; nếu có suy giảm đáng kể hoặc chức năng khác biệt, dừng và rollback.
- [ ] Xác nhận cả cold boot và phục hồi Wi-Fi/MQTT.
- [ ] Chỉ đổi nhãn Stable khi đạt toàn bộ gate và có biên bản.

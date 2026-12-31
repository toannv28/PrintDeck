# Changelog

## 10.0.0-alpha.1 — 2026-12-31

**Modular Foundation — source prerelease**

- Tái cấu trúc toàn bộ nguồn V9.0.1 GPIO13 thành 20 Arduino tabs giữ nguyên thứ tự.
- BoardMini profile và CoreConfig tập trung thông số; TelemetryRules tách thành module .cpp có test native.
- Tách Inter font atlas, PNG/logo + manifest, Dashboard/Personalization/Intelligence HTML; công cụ generator giữ nguyên PROGMEM.
- Release labels được đổi sang V10.0 Alpha 1 / 10.0.0-alpha.1.
- Thêm baseline nguyên byte, audit, CI native, hướng dẫn build/rollback, sơ đồ, Git và checklist.
- Giữ NVS namespace, keys/layout, pins, menu, policy, command payload, timing, worker/queue và thứ tự setup/loop như V9.0.1 (đối chiếu nguồn, không phải chứng chỉ runtime).
- Không thêm feature, không đổi phần cứng/chức năng hoặc CAD.

### Known limits

Chưa có bản build ESP32 được xác nhận, chưa hardware test, chưa HAL hoàn chỉnh, chưa target 7 inch, chưa pin version các thư viện theo máy thật. Dashboard LAN HTTP và MQTT TLS không xác thực cert vẫn như V9.0.1. Không expose Internet.

## 9.0.1 — baseline (2026-12-30)

Nguồn mốc giữ nguyên tại reference/PrintDeck_V9_0_1_GPIO13/. SHA256:
`49a848138633f5370fe006ccd356e8241bf0948abb71a97612f4e66094b6d2ad`.

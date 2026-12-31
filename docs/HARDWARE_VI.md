# Cấu hình phần cứng PrintDeck Mini

**Firmware**: V10.0 Alpha 1. **Vỏ**: V1.1.2 (không thay đổi thiết kế).
**Board profile**: `firmware/PrintDeck_V10_0_Alpha1/src/hardware/BoardMini.h`.

![Sơ đồ tín hiệu GPIO](diagrams/wiring.png)

Sơ đồ là **sơ đồ tín hiệu**, không phải sơ đồ nguồn/PCB hay chỉ dẫn thay dây. Bố trí cổng, mức điện áp, nguồn LED và module chuyển mức giữ đúng thiết kế đang hoạt động; không suy ra các thông số này từ GPIO. Kiểm tra dây thật và cấu hình TFT_eSPI trước khi điều chỉnh.

## Ngoại vi — từ firmware V9.0.1

| Thiết bị/tín hiệu | GPIO | Ghi chú |
|---|---:|---|
| EC11 A | 13 | 4 edges/step; direction = +1 |
| EC11 B | 10 | Encoder ISR |
| EC11 SW | 4 | Pull-up |
| Pause/Resume | 2 | Nút riêng |
| Stop | 1 | Nút riêng; không giả định là E-stop cơ khí |
| SHT41 SDA | 8 | I²C |
| SHT41 SCL | 9 | I²C 100 kHz |
| WS2812B data | 3 | Mặc định; chân strapping, giữ high impedance lúc reset |
| BOOT / Factory reset | 0 | Giữ 5 giây để reset theo firmware |
| RGB onboard | 21 | Reserved, không được điều khiển |

## TFT — nguồn tham chiếu trước đây

Các giá trị sau được trích từ User_Setup.h người dùng cung cấp ngày 28/12/2026. **Chưa kiểm chứng dây thật tại thời điểm release**; V9.0.1 không nhúng pin TFT mà lấy từ TFT_eSPI đã cài.

| Tín hiệu ST7789 | GPIO/reference |
|---|---:|
| MOSI / DIN / SDA (SPI) | 11 |
| SCLK / SCL (SPI) | 12 |
| DC | 6 |
| RST | 7 |
| BL | 5 (HIGH) |
| CS | -1 (không dùng GPIO) |
| MISO | -1 (không dùng GPIO) |
| Native panel | 240 × 320 |
| Landscape firmware | 320 × 240, rotation = 1 |
| SPI write/read | 80 / 20 MHz (tham chiếu cũ, không tự đổi) |
| RGB order | TFT_BGR |

TFT SDA/SCL ở bảng này là SPI, không dùng chung với SDA/SCL I²C của SHT41. Khi thay display, đối chiếu driver, độ phân giải, bus, chân, backlight và giao diện; không chỉnh riêng kích thước profile rồi kỳ vọng chạy trên LCD 7".

## Cấu hình mạng

```mermaid
flowchart LR
    A[Phone / PC] -->|HTTP dashboard - LAN only| R[Router / Wi-Fi 2.4 GHz]
    R <-->|Wi-Fi| D[PrintDeck]
    R <-->|MQTT TLS 8883| P[Bambu Lab printer]
    D -->|Optional HTTPS telemetry alert| T[Telegram]
```

Chỉ dùng dashboard trong mạng tin cậy. Không mở port trực tiếp ra Internet. Chế độ LAN/Hybrid và cơ chế xác thực giữ như bản gốc.

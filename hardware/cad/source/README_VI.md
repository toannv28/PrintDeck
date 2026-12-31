# PrintDeck CAD V1.1.2 – Mechanical Assembly
## 30/12/2026 — Bambu A1 Monitor Retro Industrial

Kế thừa V1.1.1: khe hở lắp ghép chung từ 0.25 xuống 0.20 mm mỗi bên (0.40 mm tổng); chiều cao switch 5 mm đã được người dùng xác nhận. Giữ riêng khe chuyển động núm 0.55 mm, lỗ D 0.18 mm, hành trình và khe plunger 0.15 mm để tránh cạ/kẹt.

V1.1.2 – sửa hai lỗ bắt P14 và boss P01 sang trục Z, cho phép thao tác tua vít thẳng từ phía sau. Không đổi kích thước vỏ, dung sai 0.20 mm và switch 5 mm.

Bản V1.1.2 kế thừa ngoại hình 136 × 72 × 48 mm của V1.0, bổ sung gá linh kiện và cơ cấu núm/nút. Đây là CAD solid nguyên mẫu: chưa in thử, chưa xác nhận mọi chi tiết điện tử. Không dùng để sản xuất hàng loạt ngay.

## Mở model
- Giải nén ZIP. Mở STEP/PrintDeck_complete_assembly.step trong Fusion 360 để xem cả linh kiện tham chiếu; PrintDeck_mechanical_assembly.step chỉ có chi tiết cơ khí. File STEP có solid và màu nhưng không có lịch sử sketch gốc.
- STL: từng chi tiết ở vị trí lắp ráp (mm); chỉ in các Pxx, không in REF. Bambu Studio có thể đặt về bàn in.
- Fusion script: Design > Utilities > Scripts and Add-Ins (Shift+S); thêm thư mục Fusion/PrintDeck_CAD_V1_1_2 chứa .py/.manifest/geometry.py. Run. Script tạo document mới nếu không phải tài liệu V1.1.2 đã tạo.
- Sau khi Run: Modify > Change Parameters để sửa user parameters, chạy lại script để dựng lại assembly. Lưu một version trước. Đây là tham số hóa khi rebuild, không phải cập nhật live tự động. Chỉnh tay bên trong component sinh tự động có thể mất khi rebuild.
- Script kiểm tra cú pháp, chưa chạy trên Autodesk Fusion. CadQuery/OpenCascade dùng cùng geometry.py để tạo các STEP/STL. Màu trong script lưu thành attribute; STEP đã có màu.
- Để tái xuất offline: Python có cadquery, chạy python export_cadquery.py, tùy chọn truyền file JSON chứa parameter overrides.

## Kích thước thực tế và giả định
| Hạng mục | Giá trị | Nguồn |
|---|---|---|
| TFT PCB | 58.3 × 37.6 mm | người dùng |
| Kính TFT, nhô trên PCB | 48.8 × 35.4, nhô 2 mm | người dùng |
| Tổng độ dày TFT | 6 mm | người dùng |
| TFT bốn lỗ | Ø3 mm, tâm 53.5 × 31.2 mm | người dùng |
| TFT lỗ đối xứng quanh tâm | giả định | phải kiểm tra |
| TFT bare PCB | 1.6 mm | giả định |
| EC11 PCB | 26.5 × 19.3 mm | người dùng |
| EC11 toàn bộ kể cả header | 31 mm theo chiều dài | người dùng |
| EC11 total height | 30 mm | người dùng |
| EC11 body | 12 × 12 mm | người dùng |
| EC11 shaft | D, Ø6 mm, length 13.5 mm | kích thước người dùng và ảnh |
| EC11 ren | Ø6.8 mm | ảnh |
| EC11 mounting | 2 lỗ Ø3; tâm 17 mm | người dùng |
| EC11 offset hàng lỗ từ tâm trục PCB | 6.2 mm hướng sau | giả định, cần đo |
| EC11 shaft flat-to-opposite edge | 4.5 mm | giả định; D socket |
| EC11 push travel | 0.5 mm | giả định |
| SHT41 | 10.5 × 15 mm | số đo thực tế, không lấy số từ ảnh minh họa |
| ESP32-S3-Zero-M | 18 × 23.5 mm | kích thước Waveshare |
| ESP header drop | 6 mm | giả định |
| ESP USB-C center | 3.25 mm trên mặt dưới PCB, giữa theo ngang | giả định |
| Tact switch | 6 × 6 mm | người dùng |
| Tact switch height | tổng 5 mm (đã xác nhận), body 3.5 mm | người dùng xác nhận tổng; thân công tắc vẫn giả định |
| LED | WS2812B 144/m, 12 mm, 18 LED ≈125 mm | người dùng + tính toán |
| Thân | 136 × 72 × 48 mm, thành 2.4 mm | thiết kế đã chốt |
| Núm | Ø26, nhô 5 mm | thiết kế |
| Dung sai | 0.20 mm mỗi bên danh nghĩa | người dùng xác nhận |

## Cơ khí phiên bản V1.1.2
- P11 carrier: bốn gối TFT Ø5.1, lỗ pilot 2.1 mm, dùng vít M2.5 tự taro/low-profile thích hợp (không coi là lỗ ren hoặc insert). Vít vào từ trước PCB trước khi gắn bezel. Chọn đầu vít có đường kính không quá 4.5 mm hoặc kiểm tra khoảng trống với kính. Vít M3 có thể quá lớn ở cạnh kính; đừng siết lên kính. 4 lỗ bezel + carrier thông tới boss trên thân, dùng vít M3 tự taro tùy loại và chiều dài.
- P14 giá EC11 mới: lỗ gá 17 mm, hàng lỗ xấp xỉ đo theo hình, khoảng cách từ hàng lỗ đến tâm trục có parameter. Giá tháo rời. V1.1.2 sửa lỗi đường đưa vít: hai lỗ thông ngang Ø3.2 mm, tâm cách 18 mm, bắt từ phía nắp lưng vào hai boss Ø7.4 mm trên mái vỏ (pilot Ø2.5 mm, dài danh nghĩa 5.6 mm). Vít M3×8 tự taro phù hợp đầu thấp, đầu Ø5.5 mm cao 2 mm (không quá 2.5 mm). Không dùng vít đầu cao chạm nắp. Lắp PCB EC11 lên bracket ở ngoài vỏ trước. Tháo nắp lưng và núm, đưa cụm encoder + bracket thấp hơn vị trí cuối 10 mm từ phía sau vào (trục không vướng mái). Nâng cụm lên 10 mm để trục lọt hốc; bắt 2 vít M3 theo hướng từ sau ra trước rồi lắp núm và nắp lưng. Đã kiểm tra đường lắp lấy mẫu 5 mm khi trượt ngang và 2 mm khi nâng; kiểm tra đường tua vít Ø6 mm khi bỏ nắp lưng, không phát hiện giao thoa trong mô hình danh nghĩa. Không thay thế thử lắp thực tế, dây chưa được dựng. Hai REF_P14_mount_screw là mô hình lõi vít không có ren, không in. Vít PCB EC11 sử dụng hai lỗ cách 17 mm như trước. PCB đặt ngang, 31 mm kể header. Không kẹp lên jack hay thân encoder. Giả định trục ở tâm PCB, thực tế có thể lệch.
- P06 núm D: lõi D Ø6, clearance radial 0.18 mm, chiều sâu socket theo shaft; bề mặt ngoài có khía. Hốc giữ khoảng hở radial 0.55 mm và khoảng hở dọc 1.05 mm ở vị trí thả, cho hành trình nhấn giả định 0.5 mm. Không thêm cơ cấu răng ma sát vào vỏ.
- Detent: nếu encoder hiện tại có nấc cơ khí bên trong, nó tạo cảm giác tích tích. Không có nấc thì núm D không tự tạo nấc; nên thay encoder tương thích detent (ví dụ 20/24/30 nấc, chọn theo model thực, giữ push và kích thước). Số nấc cơ khí không nhất thiết bằng số xung; kiểm tra firmware cho mỗi nấc đúng một bước menu, không đổi code firmware trong bản CAD này. Nếu cần âm click lớn hơn, có thể thiết kế detent phụ tháo rời sau khi đo số nấc; không nên dùng vòng răng không đồng bộ vì tạo hai kiểu nấc.
- P11 còn có hai khay tactile switch 6×6, khe ra chân hàn, phía trước stem cap. Cap di chuyển 0.6 mm danh nghĩa, khe với nút thả 0.15 mm, chiều cao tổng switch_total_h = 5 mm đã xác nhận; kiểm tra switch_body_h và hành trình thực tế; chân hàn và dây chưa được dựng. Pocket không thay cho PCB; công tắc cần được giữ bằng PCB nhỏ/keo phù hợp hoặc chỉnh thêm clip theo switch thật.
- P12 khay ESP có ray, khe cho header, support giữa PCB; USB-C hướng thẳng ra lưng. Không có giả định đầu cáp cụ thể, dự kiến cửa sổ 12.4×6.2 mm. Kiểm tra chiều dài plug và vỏ connector.
- P03 gá trượt SHT41 theo hai cạnh, không dùng tọa độ lỗ chưa đo. Bố trí gần khe thoáng, chừa đường dây. Chưa mô phỏng nhiệt hoặc cách ly nhiệt hoàn toàn.
- LED giữ 18 bóng, nằm ngang, lightguide hướng ra khe trước. Chưa thử hiệu suất phát sáng.
- Chân U giống v1.0, kết cấu in thử; chưa phải quy cách uốn kim loại. Panel trái, accent, well còn cần phương án cố định cuối (băng dính/keo hoặc chỉnh thêm ngàm). Chưa khắc logo.
- Mọi REF_ là envelope đơn giản, không phải model của nhà sản xuất, chân/cáp/hardware chưa mô hình đầy đủ.

## Thử trước khi in cả vỏ
1. In P06_Knob + P06a_Encoder_well; lắp vào encoder thật và xoay đủ vòng. Kiểm tra tiếng nấc, không cạ, ấn xuống hồi vị. Đo khoảng D flat và sửa encoder_d_flat/encoder_socket_clearance nếu chặt/lỏng. Đếm nấc thật trong một vòng.
2. In bezel và P11 carrier; thử TFT, switch 6×6, kiểm tra hành trình stop/pause: không tự phát lệnh khi thả. Không nối lệnh STOP đến máy in khi đang thử cơ khí.
3. In P14, thử hai lỗ encoder trước, xác nhận offset row và trục, header. Không ép lệch PCB để vừa lỗ.
4. In khay P12, thử trực tiếp cáp USB. Kiểm tra quản lý dây và cách nhiệt SHT41. Khi in vỏ/các boss, kiểm tra hướng đặt trên bed, support và độ bền.
5. Xem validation.json; giao thoa >0.02 mm³ sẽ được ghi. Kiểm tra hình học không thay thế thử chuyển động và dung sai thực.

Tài liệu EC11 detent/pulse: https://www.avnet.com/opasdata/d120001/medias/docus/196/Alps-Alpine-EC11-Series-EN-Datasheet.pdf
Waveshare: https://www.waveshare.com/wiki/ESP32-S3-Zero

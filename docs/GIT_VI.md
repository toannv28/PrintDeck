# Lưu và phát hành trên Git

Giải nén thư mục PrintDeck_V10_0_Alpha1. Tạo repository **private** trước khi công khai vì đây là source của dự án riêng, phụ thuộc bên thứ ba và chưa chọn giấy phép dự án.

Nếu dùng GitHub/GitLab, tạo repository trống tên PrintDeck (không thêm README/License tự động). Chạy:

```bash
cd PrintDeck_V10_0_Alpha1
git init
git branch -M main
git add .
git diff --cached --stat
git status
git commit -m "release: PrintDeck V10.0 Alpha 1 Modular Foundation"
git tag -a v10.0.0-alpha.1 -m "PrintDeck Modular Foundation source release"
git remote add origin <URL_REPOSITORY_CUA_BAN>
git push -u origin main
git push origin v10.0.0-alpha.1
```

Thay URL bằng repository thật. Nếu Git yêu cầu danh tính commit, cấu hình user.name/email theo tài khoản của bạn. Các lệnh trên không chạy tự động trong gói release.

## Nhánh phát triển

```bash
git switch -c develop
git switch -c feature/hal-display
```

Dùng tag alpha.1 làm mốc bất biến. Mỗi module mới là nhánh feature riêng, test trước khi merge. Không force-push tag đã phát hành. Nếu sửa bug Alpha 1 tạo tag mới, ví dụ v10.0.0-alpha.2; bản stable sau khi build/nghiệm thu đạt là v10.0.0.

## Tạo GitHub Release

Chọn tag v10.0.0-alpha.1, tiêu đề **PrintDeck V10.0 Alpha 1 – Modular Foundation**, đánh dấu pre-release. Ghi chú: source release hoàn chỉnh về cấu trúc, chưa hardware validated. Chỉ đính kèm .bin do build thật đã kiểm chứng và ghi rõ FQBN/board, partition, checksum.

## File được lưu / không lưu

- Lưu source, generated headers, HTML, cấu hình tham chiếu không chứa credentials, CAD V1.1.2 và docs.
- Không lưu thư mục build, secrets, token, configuration backup cá nhân hoặc dữ liệu print history vào Git.
- Nếu CAD/phần mềm bên thứ ba cần hạn chế chia sẻ, chuyển sang kho private. Với CAD lớn có thể cân nhắc Git LFS sau; chưa bắt buộc cho archive khoảng 15 MB.
- CI trong .github/workflows kiểm tra nguồn và các module native khi dùng GitHub Actions; không build ESP32 hoặc upload.

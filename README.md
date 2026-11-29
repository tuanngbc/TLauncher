<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="assets/branding/tdesk-v1.0.3/logo-dark.png">
    <img src="assets/branding/tdesk-v1.0.3/logo-light.png" alt="TDesk" width="460">
  </picture>
</p>

<p align="center"><strong>Your Windows. Your Workspace.</strong></p>

[![Release](https://img.shields.io/github/v/release/tuanngbc/TLauncher)](https://github.com/tuanngbc/TLauncher/releases) [![Windows](https://img.shields.io/badge/Windows%2011-x64-0078D4)](https://github.com/tuanngbc/TLauncher/releases) [![GPL-3.0](https://img.shields.io/badge/license-GPL--3.0-blue)](LICENSE)

[Tiếng Việt](README.md) · [English](README.en.md) · [简体中文](README.zh-CN.md)

# Không gian làm việc native cho Windows 11

TLauncher nay trở thành TDesk. Cùng dự án mã nguồn mở, với Dock đa màn hình, Stage và chuyển động cửa sổ có thể tùy chỉnh.

TDesk dùng C++/Win32 trên nền FluidWin, Direct3D 11, Direct2D, DirectWrite và DirectComposition. Công cụ chụp/quay native chỉ chạy khi cần. Không yêu cầu WebView2.

**[Tải TDesk cho Windows 11 x64](https://github.com/tuanngbc/TLauncher/releases/download/v1.0.3/TDesk-1.0.3-win-x64.zip)** · [v1.0.3](docs/releases/v1.0.3.vi.md) · [Demo hình ảnh](docs/demo/index.html)

## Ảnh native từ GitHub Actions

![TDesk Desktop](docs/native-screenshots/native-startup.png)

![Spotlight toàn màn hình](docs/native-screenshots/migrated-product-spotlight.png)

![Cài đặt native](docs/native-screenshots/native-settings.png)

## Thay đổi trong 1.0.3

- Nền native FluidWin: hiệu ứng cửa sổ Genie, Scale, Drop, chuyển động Jelly và chính sách animation tùy chỉnh.
- Dock đa màn hình, chuẩn hóa icon, Live Preview, bo góc riêng, chế độ thu gọn và ẩn khi fullscreen. Menu chỉ giữ Dock hiện trên màn hình liên quan.
- Stage: nhóm cửa sổ, chuyển và đóng nhanh cửa sổ, giữ vùng làm việc, nền và độ mờ card tùy chỉnh, thumbnail WGC và lưu snapshot khi thu nhỏ.
- Spotlight thu gọn/toàn màn hình, tìm ứng dụng và cài đặt, phím tắt chỉnh được, điều hướng bàn phím, tùy chỉnh icon.
- Start Menu, Trung tâm điều khiển, Settings đổi kích thước, đồng hồ, hình nền động, chụp/chỉnh sửa và quay màn hình đều có cấu hình native.
- Nhận diện TDesk, mục Giới thiệu tập trung thông tin tác giả và định danh gói native.

## Cài đặt, nâng cấp và quay lui

Trên Windows 11 x64, kiểm tra SHA-256 của ZIP, giải nén toàn bộ gói và mở TDesk.exe. Giữ các thư mục assets, wallpaper và branding cạnh EXE. Phiên production dùng LocalAppData\TDesk\Profile và HKCU\Software\TDesk\Profile của người dùng; phiên TEST dùng profile riêng có marker.

Khi nâng cấp, thoát TLauncher bình thường, sao lưu installation, %USERPROFILE%\.deskland-rs và profile TEST đã nghiệm thu (file và registry). Chạy tdesk-migrate-production.ps1 trong gói trước lần mở production đầu tiên; có thể truyền -AcceptedTestProfile với đường dẫn hồ sơ đã nghiệm thu. Cấu hình native ưu tiên khi trùng giá trị legacy đã ánh xạ. Giữ bản cũ và dữ liệu nguồn đến khi nghiệm thu. Để quay lui, thoát ứng dụng, dùng -Rollback và khôi phục installation/tác vụ khởi động trước đó nếu cần.

Chỉ bật tự khởi động sau nghiệm thu trong Settings hoặc TDesk.exe --startup-enable; tắt bằng Settings hoặc --startup-disable. Tác vụ chạy khi đăng nhập tài khoản hiện tại, phiên tương tác, quyền tối thiểu. Tắt tác vụ phiên bản cũ trước khi bật bản mới.

## Phím tắt và hiệu năng

Tùy chỉnh Spotlight, Stage và công cụ chụp/quay trong Settings. Mặc định Spotlight là Alt+Space, Stage là Ctrl+Alt+Win+S, Ctrl+Win+T bật/tắt luôn ở trên. Thoát bình thường từ Dock hoặc Settings.

Lượt render wallpaper đầu tiên được dời sau cấu hình UI. CI thu thập mốc startup, tài nguyên toàn cây tiến trình, phục hồi và ảnh native. Kết quả phụ thuộc tải, phần cứng, compositor và driver; chưa công bố cải thiện chưa đo.

**Giới hạn:** Native Dock blur chưa được xác minh độc lập với transparency. Giữ lớp tint trong suốt dự phòng. Nền trong suốt đã được chấp nhận cho bản này.

## Tác giả và giấy phép

TDesk do tuanngbc và contributors duy trì, kế thừa TLauncher/Deskland và FluidWin. Xem mục Giới thiệu, [LICENSE](LICENSE), [NOTICE](NOTICE), [thông báo bên thứ ba](THIRD_PARTY_NOTICES.md) và [nhãn hiệu](TRADEMARKS.md).

[BLEZZ0102/Deskland](https://github.com/BLEZZ0102/Deskland) · [nhhoang188/Deskland-VN](https://github.com/nhhoang188/Deskland-VN) · [clooudfn/FluidWin](https://github.com/clooudfn/FluidWin) · [Tuan / tuanngbc](https://github.com/tuanngbc)

<p align="center"><picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/branding/tdesk-v1.0.3/logo-dark.png">
  <img src="assets/branding/tdesk-v1.0.3/logo-light.png" alt="TDesk" width="420">
</picture></p>

<p align="center"><strong>Your Windows. Your Workspace.</strong></p>

# TDesk — Biến Windows thành không gian làm việc của riêng bạn

TDesk mang Dock lấy cảm hứng từ macOS, Stage Manager, Spotlight và hình nền động vào cùng một desktop Windows. Ghim ứng dụng bạn dùng mỗi ngày, chuyển cửa sổ theo nhóm và bố trí từng màn hình theo cách bạn làm việc. Miễn phí và mã nguồn mở, TDesk là tên mới của TLauncher từ v1.0.3.

[![Release](https://img.shields.io/github/v/release/tuanngbc/TLauncher)](https://github.com/tuanngbc/TLauncher/releases/tag/v1.0.3) [![Windows 11 x64](https://img.shields.io/badge/Windows%2011-x64-0078D4)](https://github.com/tuanngbc/TLauncher/releases/download/v1.0.3/TDesk-1.0.3-win-x64.zip) [![Native C++](https://img.shields.io/badge/Native-C%2B%2B-00599C)](#technology) [![GPL-3.0](https://img.shields.io/badge/license-GPL--3.0-blue)](LICENSE) [![Downloads](https://img.shields.io/github/downloads/tuanngbc/TLauncher/total)](https://github.com/tuanngbc/TLauncher/releases) [![Stars](https://img.shields.io/github/stars/tuanngbc/TLauncher)](https://github.com/tuanngbc/TLauncher/stargazers)

[Tiếng Việt](README.md) · [English](README.en.md) · [简体中文](README.zh-CN.md)

**[Tải TDesk cho Windows 11 x64](https://github.com/tuanngbc/TLauncher/releases/download/v1.0.3/TDesk-1.0.3-win-x64.zip)** · [Ghi chú phát hành](docs/releases/v1.0.3.vi.md) · [Demo hình ảnh](#offline-demo) · [Báo lỗi](https://github.com/tuanngbc/TLauncher/issues)

<p align="center"><img src="docs/images/showcase/dual-monitor-real.webp" alt="Ảnh TLauncher 1.0.2" width="1120"></p>

<p align="center"><em>Bố cục hai màn hình ngang và dọc, chụp trên TLauncher 1.0.2. Ảnh minh họa cách bố trí không gian làm việc; giao diện TDesk 1.0.3 được ghi rõ ở các ảnh bên dưới.</em></p>

## Khám phá TDesk

| TDesk | |
| --- | --- |
| [Dock](#dock) | Ghim app và xem trước cửa sổ. |
| [Stage Manager](#stage) | Chuyển nhanh giữa các nhóm cửa sổ. |
| [Spotlight](#spotlight) | Tìm ứng dụng và mục cài đặt. |
| [Native Motion](#motion) | Chọn hiệu ứng và tốc độ riêng. |
| [Hình nền động tương tác](#wallpaper) | Chọn cảnh và chỉnh chuyển động. |
| [Nhiều màn hình, một không gian làm việc](#displays) | Bố trí từng màn hình theo ý bạn. |
| [Dynamic Notch và tiện ích desktop](#utilities) | Xem giờ, chụp và quay màn hình. |
| [Cá nhân hóa và Settings](#settings) | Chỉnh giao diện và phím tắt. |

## Có gì mới trong 1.0.3

Bộ nhận diện mới đi cùng nền desktop native dựa trên FluidWin. Dock phản hồi theo từng màn hình, Stage xếp cửa sổ thành chồng thẻ và Spotlight có hai cách mở. Settings native gom các tùy chọn và mục Giới thiệu; Dynamic Notch là tiện ích có thể tắt. Dock, Stage và phím tắt được chuẩn bị trước lượt render wallpaper đầu tiên. Guardian hỗ trợ khôi phục desktop khi phiên kết thúc bất thường; công cụ nâng cấp giúp chuyển các cài đặt tương thích.

[CHANGELOG](CHANGELOG.md) · [Ghi chú phát hành](https://github.com/tuanngbc/TLauncher/releases/tag/v1.0.3)

<a name="dock"></a>

## Dock — Ứng dụng luôn trong tầm tay

Ghim các ứng dụng thường dùng, rê qua icon để phóng to hoặc mở Live Preview, rồi chọn cửa sổ bạn cần. Shortcut riêng có thể dùng icon tùy chỉnh. Trong Settings → Dock, chọn mở rộng, thu gọn hoặc ẩn, điều chỉnh kích thước, cạnh màn hình, độ mờ và bo góc. Trên nhiều màn hình, thao tác ở một Dock không cần làm Dock khác bật lên.

<p align="center"><img src="docs/images/showcase/dock.webp" alt="Dock — Ứng dụng luôn trong tầm tay" width="820"></p>

<p align="center"><em>Ảnh TLauncher 1.0.2</em></p>

<a name="stage"></a>

## Stage Manager — Sắp xếp cửa sổ theo nhóm

Chọn Phối cảnh hoặc Phẳng trong Settings → Stage. Rê qua thẻ để xem trước, dùng mũi tên để chuyển cửa sổ trong nhóm và nút X để đóng cửa sổ đang chọn. Ảnh thu nhỏ gần nhất giúp nhận ra cửa sổ khi nó đang thu nhỏ. Bật giữ vùng làm việc nếu muốn cửa sổ maximize chừa chỗ cho Stage.

<p align="center"><img src="docs/images/showcase/stage.webp" alt="Stage Manager — Sắp xếp cửa sổ theo nhóm" width="980"></p>

<p align="center"><em>Ảnh TLauncher 1.0.2</em></p>

<a name="spotlight"></a>

## Spotlight — Tìm nhanh, mở ngay

Mở Spotlight bằng Alt+Space hoặc phím tắt riêng. Nhập tên ứng dụng hay mục cài đặt, dùng mũi tên và Enter để chọn, Esc để đóng. F6 chuyển giữa ô tìm gọn và thư viện toàn màn hình. Hai chế độ có tùy chọn wave riêng; độ mờ và tốc độ chỉnh trong Settings. Cache icon dùng chung tránh phải giải mã lại nhiều lần.

| Compact | Fullscreen |
| --- | --- |
| Ô tìm nhỏ để mở nhanh một ứng dụng hoặc mục cài đặt. | Thư viện toàn màn hình để duyệt ứng dụng bằng biểu tượng. |

<p align="center"><img src="docs/native-screenshots/migrated-product-spotlight.png" alt="Spotlight" width="980"></p>

<p align="center"><em>Ảnh native TDesk 1.0.3</em></p>

<a name="motion"></a>

## Native Motion — Chuyển động theo nhịp của bạn

Trong Settings → Chuyển động, chọn theo Windows, dùng hiệu ứng riêng của TDesk hoặc tắt hiệu ứng TDesk. Chế độ riêng có thể chạy khi Windows Animation effects tắt. Thử Genie khi thu nhỏ và khôi phục, Drop trong chuyển cảnh và Jelly khi kéo cửa sổ; chỉnh tốc độ theo sở thích. Một số chuyển cảnh phụ thuộc cửa sổ và chế độ đã chọn.

Ngoài Genie, Drop và Jelly, các chuyển cảnh native hỗ trợ mở, thu nhỏ, khôi phục và phóng to tùy theo cửa sổ.

[Mô phỏng chuyển động trong demo](#offline-demo)

<a name="wallpaper"></a>

## Hình nền động tương tác

Chọn một cảnh trong Settings → Hình nền. Tùy cảnh, bạn có thể chỉnh gợn nước, mây, thời tiết, ánh sáng theo giờ và các nhân vật hay vật thể trong cảnh. Chọn đồng bộ, độc lập hoặc toàn cảnh; bật tạm dừng khi desktop bị che để tránh vẽ không cần thiết.

### Đủ 16 cảnh có trong gói

| | | | |
| --- | --- | --- | --- |
| <img src="docs/images/showcase/wallpapers/meadow.webp" alt="Thảo nguyên" width="210"><br>Thảo nguyên | <img src="docs/images/showcase/wallpapers/beach.webp" alt="Bãi biển" width="210"><br>Bãi biển | <img src="docs/images/showcase/wallpapers/beach-turquoise.webp" alt="Đảo Maldives" width="210"><br>Đảo Maldives | <img src="docs/images/showcase/wallpapers/lake.webp" alt="Hồ nước" width="210"><br>Hồ nước |
| <img src="docs/images/showcase/wallpapers/sky.webp" alt="Bầu trời" width="210"><br>Bầu trời | <img src="docs/images/showcase/wallpapers/ocean.webp" alt="Đại dương" width="210"><br>Đại dương | <img src="docs/images/showcase/wallpapers/rainforest.webp" alt="Rừng mưa nhiệt đới" width="210"><br>Rừng mưa nhiệt đới | <img src="docs/images/showcase/wallpapers/mocchau.webp" alt="Hoa mận" width="210"><br>Hoa mận |
| <img src="docs/images/showcase/wallpapers/tet-sakura.webp" alt="Hoa anh đào Tết" width="210"><br>Hoa anh đào Tết | <img src="docs/images/showcase/wallpapers/cat-hill.webp" alt="Đồi mèo nắng ấm" width="210"><br>Đồi mèo nắng ấm | <img src="docs/images/showcase/wallpapers/stadium.webp" alt="Sân bóng sôi động" width="210"><br>Sân bóng sôi động | <img src="docs/images/showcase/wallpapers/aquarium.webp" alt="Bể cá vàng" width="210"><br>Bể cá vàng |
| <img src="docs/images/showcase/wallpapers/commute.webp" alt="Chuyến xe chiều" width="210"><br>Chuyến xe chiều | <img src="docs/images/showcase/wallpapers/summer-porch.webp" alt="Hiên nhà ngày hạ" width="210"><br>Hiên nhà ngày hạ | <img src="docs/images/showcase/wallpapers/cats.webp" alt="Mèo con trên đồi" width="210"><br>Mèo con trên đồi | <img src="docs/images/showcase/wallpapers/boxing-ring.webp" alt="Võ đài quyền anh" width="210"><br>Võ đài quyền anh |

<a name="displays"></a>

## Nhiều màn hình, một không gian làm việc

Kết hợp màn ngang, màn dọc và các mức DPI khác nhau. Chọn màn hình cho Dock và Stage, bố trí hai đồng hồ độc lập và dùng cùng một panorama hoặc một cảnh cho mỗi màn hình.

<p align="center"><img src="docs/images/showcase/dual-monitor-real.webp" alt="Nhiều màn hình, một không gian làm việc" width="980"></p>

<p align="center"><em>Ảnh TLauncher 1.0.2</em></p>

<a name="utilities"></a>

## Dynamic Notch và tiện ích desktop

Dynamic Notch và Trung tâm điều khiển đặt trạng thái và thao tác nhanh trong tầm tay. Start Menu giúp mở ứng dụng; Snap Layout đưa cửa sổ vào vùng đã chọn. Mở lịch để xem ngày, chỉnh từng dòng của hai đồng hồ, hoặc dùng Screenshot Editor để chỉnh ảnh và Screen Recorder để ghi lại thao tác. Phím chụp/quay có thể đổi trong Settings.

<p align="center"><img src="docs/images/showcase/clocks.webp" alt="Dynamic Notch và tiện ích desktop" width="980"></p>

<p align="center"><em>Ảnh TLauncher 1.0.2</em></p>

<a name="settings"></a>

## Cá nhân hóa và Settings

Chọn giao diện sáng hoặc tối, đổi kích thước cửa sổ Settings và dùng thanh trượt hoặc ô số cho các thông số hỗ trợ. Chỉnh phím tắt, ẩn tính năng bạn ít dùng và chọn Tiếng Việt, English hoặc 简体中文. Mục Giới thiệu tập trung phiên bản và ghi nhận dự án.

<p align="center"><img src="docs/native-screenshots/native-settings.png" alt="Settings" width="980"></p>

<p align="center"><em>Ảnh native TDesk 1.0.3</em></p>

<a name="technology"></a>

## Nền tảng và hiệu năng

TDesk dùng C++/Win32, Direct3D 11, Direct2D, DirectWrite và DirectComposition. Cache giới hạn, tài nguyên đồ họa dùng chung và việc trì hoãn tính năng tùy chọn giúp desktop không phải làm lại các việc không cần thiết. TDesk không yêu cầu WebView2; công cụ chụp/quay chạy khi được gọi. Mức sử dụng tài nguyên thay đổi theo màn hình, cảnh và workload.

## Cài đặt và bắt đầu

Windows 11 x64. Tải ZIP chính thức, đối chiếu SHA-256, giải nén cả gói vào một thư mục và chạy TDesk.exe. Mở Settings từ menu Dock; thử Dock, Stage và Spotlight trước, sau đó bật hình nền hoặc các tiện ích bạn thích. Bật Khởi động cùng Windows trong Settings nếu muốn TDesk mở khi đăng nhập.

Đang dùng TLauncher 1.0.2? Thoát ứng dụng, sao lưu thư mục cài đặt và hồ sơ cũ, rồi xem hướng dẫn migration trước lần chạy production đầu tiên. Chỉ các giá trị tương thích được chuyển. Để quay lui, tắt startup TDesk, thoát bình thường, làm theo hướng dẫn rollback và mở lại bản cũ.

**Cài mới từng bước**

1. Tải và kiểm tra SHA-256
2. Giải nén toàn bộ ZIP
3. Chạy `TDesk.exe`
4. Mở Settings từ Dock

[Phím](docs/releases/v1.0.3.vi.md) · [SHA-256](https://github.com/tuanngbc/TLauncher/releases/tag/v1.0.3)

## Phím tắt

| Tác vụ | undefined |
| --- | --- |
| `Alt+Space` | Mở Spotlight |
| `F6` | Đổi Compact/Fullscreen |
| `↑ / ↓, Enter` | Chọn và mở kết quả |
| `Esc` | Đóng Spotlight |
| `Ctrl+Alt+Win+S` | Bật/tắt Stage |
| `Ctrl+Win+T` | Bật/tắt luôn ở trên |

<a name="offline-demo"></a>

## Mở demo ngoại tuyến

Tải ZIP mã nguồn của nhánh main, giải nén rồi mở `docs/demo/index.html`. [Source ZIP](https://github.com/tuanngbc/TLauncher/archive/refs/heads/main.zip) · [HTML](docs/demo/index.html)

## Câu hỏi thường gặp

**Có miễn phí không?** Có, TDesk là phần mềm mã nguồn mở GPL-3.0.

**Có thay thế Windows hoặc liên quan launcher khác không?** Không. TDesk là ứng dụng không gian làm việc độc lập trên desktop Windows.

**Có thể dùng riêng Dock, nhiều màn hình và không cài WebView2 không?** Có. Tắt wallpaper trong Settings nếu không cần; Dock hỗ trợ nhiều màn hình và TDesk không yêu cầu WebView2.

**Làm sao thoát hoặc bật tự khởi động?** Chọn Thoát trong Dock hoặc Settings. Bật tự khởi động trong Settings nếu muốn chạy khi đăng nhập.

**Nâng cấp thế nào?** Dùng hướng dẫn nâng cấp và sao lưu trước; không giải nén đè bản đang chạy.

## Quyền riêng tư, giới hạn và hỗ trợ

Tính năng thời tiết trực tuyến có thể dùng mạng khi bật. Ảnh chụp và bản ghi màn hình do bạn chủ động tạo; hãy kiểm tra nội dung trước khi chia sẻ. Dock 1.0.3 dùng lớp màu trong suốt; blur nền native được hoãn. Khi báo lỗi, thêm phiên bản và bước tái hiện, đồng thời che dữ liệu cá nhân.

## Ghi nhận và giấy phép

Deskland là dự án gốc; Deskland-VN đóng góp hướng phát triển tiếng Việt; FluidWin là nền cho desktop native hiện tại. Tuan / tuanngbc và các cộng tác viên duy trì TDesk. Mọi góp ý và đóng góp trên GitHub đều được chào đón.

[BLEZZ0102/Deskland](https://github.com/BLEZZ0102/Deskland) · [nhhoang188/Deskland-VN](https://github.com/nhhoang188/Deskland-VN) · [clooudfn/FluidWin](https://github.com/clooudfn/FluidWin) · [Tuan / tuanngbc](https://github.com/tuanngbc) · [Contributors](https://github.com/tuanngbc/TLauncher/graphs/contributors)

[LICENSE](LICENSE) · [NOTICE](NOTICE) · [THIRD_PARTY_NOTICES](THIRD_PARTY_NOTICES.md) · [TRADEMARKS](TRADEMARKS.md)

<p align="center"><strong>Your Windows. Your Workspace.</strong></p>

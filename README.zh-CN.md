<p align="center"><picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/branding/tdesk-v1.0.3/logo-dark.png">
  <img src="assets/branding/tdesk-v1.0.3/logo-light.png" alt="TDesk" width="420">
</picture></p>

<p align="center"><strong>Your Windows. Your Workspace.</strong></p>

# TDesk — 把 Windows 变成你的工作空间

TDesk 将受 macOS 启发的 Dock、Stage Manager、Spotlight 和互动壁纸带到 Windows 桌面。把常用应用放在手边，按组切换窗口，并按自己的习惯布置每块屏幕。TDesk 免费且开源，从 v1.0.3 起沿用原 TLauncher 项目并启用新名称。

[![Release](https://img.shields.io/github/v/release/tuanngbc/TLauncher)](https://github.com/tuanngbc/TLauncher/releases/tag/v1.0.3) [![Windows 11 x64](https://img.shields.io/badge/Windows%2011-x64-0078D4)](https://github.com/tuanngbc/TLauncher/releases/download/v1.0.3/TDesk-1.0.3-win-x64.zip) [![Native C++](https://img.shields.io/badge/Native-C%2B%2B-00599C)](#technology) [![GPL-3.0](https://img.shields.io/badge/license-GPL--3.0-blue)](LICENSE) [![Downloads](https://img.shields.io/github/downloads/tuanngbc/TLauncher/total)](https://github.com/tuanngbc/TLauncher/releases) [![Stars](https://img.shields.io/github/stars/tuanngbc/TLauncher)](https://github.com/tuanngbc/TLauncher/stargazers)

[Tiếng Việt](README.md) · [English](README.en.md) · [简体中文](README.zh-CN.md)

**[下载 Windows 11 x64 版 TDesk](https://github.com/tuanngbc/TLauncher/releases/download/v1.0.3/TDesk-1.0.3-win-x64.zip)** · [发行说明](docs/releases/v1.0.3.zh-CN.md) · [视觉演示](#offline-demo) · [报告问题](https://github.com/tuanngbc/TLauncher/issues)

<p align="center"><img src="docs/images/showcase/dual-monitor-real.webp" alt="TLauncher 1.0.2 截图" width="1120"></p>

<p align="center"><em>图为 TLauncher 1.0.2 的横屏与竖屏布局，用于展示工作空间的布置方式；下方另有标明版本的 TDesk 1.0.3 截图。</em></p>

## 探索 TDesk

| TDesk | |
| --- | --- |
| [Dock](#dock) | 固定应用并预览窗口。 |
| [Stage Manager](#stage) | 在窗口组间快速切换。 |
| [Spotlight](#spotlight) | 查找应用和设置。 |
| [Native Motion](#motion) | 自选动画和播放速度。 |
| [互动动态壁纸](#wallpaper) | 挑选场景并调整动态效果。 |
| [多显示器工作空间](#displays) | 按需布置每块屏幕。 |
| [Dynamic Notch 与桌面工具](#utilities) | 查看时间、截图与录屏。 |
| [个性化与设置](#settings) | 调整外观和快捷键。 |

## 1.0.3 有哪些变化

新品牌采用基于 FluidWin 的原生桌面外壳。Dock 按显示器独立响应，Stage 将相关窗口叠成卡片，Spotlight 提供两种视图。原生设置集中管理选项和关于页面，Dynamic Notch 可按需关闭。Dock、Stage 与快捷键优先于首次壁纸渲染。异常退出时 Guardian 帮助恢复桌面，升级工具可导入兼容设置。

[CHANGELOG](CHANGELOG.md) · [发行说明](https://github.com/tuanngbc/TLauncher/releases/tag/v1.0.3)

<a name="dock"></a>

## Dock — 常用应用触手可及

固定常用应用，悬停放大图标或打开实时预览，再选中要使用的窗口。自定义快捷方式可以使用自己的图标。在设置 → Dock 中选择展开、折叠或隐藏，并调整大小、屏幕边缘、不透明度与圆角。在多屏上操作一个 Dock 时，无需唤出其他屏幕的 Dock。

<p align="center"><img src="docs/images/showcase/dock.webp" alt="Dock — 常用应用触手可及" width="820"></p>

<p align="center"><em>TLauncher 1.0.2 截图</em></p>

<a name="stage"></a>

## Stage Manager — 将窗口分组

在设置 → Stage 中选择透视或平面。悬停卡片预览，用箭头切换组内窗口，或按 X 关闭当前窗口。窗口最小化期间可保留最近的缩略图。启用预留工作区后，最大化窗口可为 Stage 留出空间。

<p align="center"><img src="docs/images/showcase/stage.webp" alt="Stage Manager — 将窗口分组" width="980"></p>

<p align="center"><em>TLauncher 1.0.2 截图</em></p>

<a name="spotlight"></a>

## Spotlight — 快速查找并打开

按 Alt+Space 或自定义快捷键打开 Spotlight。键入应用或设置名称，用方向键及 Enter 打开结果，按 Esc 退出。按 F6 在紧凑搜索框与全屏目录间切换。两种模式可分别设置波纹，透明度和动画速度也可调整。共享图标缓存减少重复解码。

| 紧凑模式 | 全屏模式 |
| --- | --- |
| 用小型搜索框快速打开应用或设置。 | 在全屏目录中按图标浏览应用。 |

<p align="center"><img src="docs/native-screenshots/migrated-product-spotlight.png" alt="Spotlight" width="980"></p>

<p align="center"><em>TDesk 1.0.3 原生截图</em></p>

<a name="motion"></a>

## Native Motion — 按自己的节奏切换

在设置 → 动画中选择跟随 Windows、使用 TDesk 独立动画，或关闭 TDesk 效果。独立模式在关闭 Windows 动画后仍可运行。试试最小化和还原时的 Genie、窗口过渡中的 Drop，以及拖动时的 Jelly。速度可调，效果取决于窗口及所选策略。

除了 Genie、Drop 和 Jelly，打开、最小化、还原和最大化受支持的窗口时也可使用原生动画。

[浏览器动画演示](#offline-demo)

<a name="wallpaper"></a>

## 互动动态壁纸

在设置 → 壁纸中挑选场景。根据主题调整水波、云层、天气、随时间变化的光照，或场景中的角色与物件。支持同步、独立及全景布局；桌面被遮挡时可暂停，减少不必要的渲染。

### 全部 16 个内置场景

| | | | |
| --- | --- | --- | --- |
| <img src="docs/images/showcase/wallpapers/meadow.webp" alt="草原" width="210"><br>草原 | <img src="docs/images/showcase/wallpapers/beach.webp" alt="海滩" width="210"><br>海滩 | <img src="docs/images/showcase/wallpapers/beach-turquoise.webp" alt="马尔代夫" width="210"><br>马尔代夫 | <img src="docs/images/showcase/wallpapers/lake.webp" alt="湖泊" width="210"><br>湖泊 |
| <img src="docs/images/showcase/wallpapers/sky.webp" alt="天空" width="210"><br>天空 | <img src="docs/images/showcase/wallpapers/ocean.webp" alt="海洋" width="210"><br>海洋 | <img src="docs/images/showcase/wallpapers/rainforest.webp" alt="热带雨林" width="210"><br>热带雨林 | <img src="docs/images/showcase/wallpapers/mocchau.webp" alt="李花" width="210"><br>李花 |
| <img src="docs/images/showcase/wallpapers/tet-sakura.webp" alt="新春樱花" width="210"><br>新春樱花 | <img src="docs/images/showcase/wallpapers/cat-hill.webp" alt="阳光猫丘" width="210"><br>阳光猫丘 | <img src="docs/images/showcase/wallpapers/stadium.webp" alt="足球场" width="210"><br>足球场 | <img src="docs/images/showcase/wallpapers/aquarium.webp" alt="金鱼缸" width="210"><br>金鱼缸 |
| <img src="docs/images/showcase/wallpapers/commute.webp" alt="午后通勤" width="210"><br>午后通勤 | <img src="docs/images/showcase/wallpapers/summer-porch.webp" alt="夏日门廊" width="210"><br>夏日门廊 | <img src="docs/images/showcase/wallpapers/cats.webp" alt="山丘小猫" width="210"><br>山丘小猫 | <img src="docs/images/showcase/wallpapers/boxing-ring.webp" alt="拳击擂台" width="210"><br>拳击擂台 |

<a name="displays"></a>

## 多显示器工作空间

混合使用横屏、竖屏与不同 DPI。选择 Dock 和 Stage 所在的显示器，分别摆放两个桌面时钟，让一张全景跨屏延展，或为各屏分配独立场景。

<p align="center"><img src="docs/images/showcase/dual-monitor-real.webp" alt="多显示器工作空间" width="980"></p>

<p align="center"><em>TLauncher 1.0.2 截图</em></p>

<a name="utilities"></a>

## Dynamic Notch 与桌面工具

通过 Dynamic Notch 和控制中心查看状态、执行常用操作。开始菜单用于启动应用，Snap Layout 用于摆放窗口。使用日历查看日期、逐行定制两个时钟、在截图编辑器中修改图片，或用录屏工具记录操作。截图与录屏快捷键可调整。

<p align="center"><img src="docs/images/showcase/clocks.webp" alt="Dynamic Notch 与桌面工具" width="980"></p>

<p align="center"><em>TLauncher 1.0.2 截图</em></p>

<a name="settings"></a>

## 个性化与设置

选择浅色或深色外观，调整设置窗口大小，并在支持的选项中拖动滑块或直接输入数字。自定义快捷键，按需开关功能，并选择越南语、英语或简体中文。关于页面集中了版本信息和项目署名。

<p align="center"><img src="docs/native-screenshots/native-settings.png" alt="Settings" width="980"></p>

<p align="center"><em>TDesk 1.0.3 原生截图</em></p>

<a name="technology"></a>

## 技术与性能

外壳采用 C++/Win32、Direct3D 11、Direct2D、DirectWrite 与 DirectComposition。共享图形资源、有上限的缓存和按需初始化减少重复工作。无需 WebView2，截图录屏辅助工具按需启动。资源用量取决于显示器、场景及实际负载。

## 安装并开始使用

使用 Windows 11 x64。下载官方 ZIP，核对 SHA-256，将整个软件包解压到同一个目录后运行 TDesk.exe。通过 Dock 菜单打开设置。先体验 Dock、Stage 和 Spotlight，再按需开启壁纸和其他工具。若希望登录 Windows 时自动运行，请在设置中启用启动选项。

从 TLauncher 1.0.2 升级？先退出旧版并备份安装目录和配置，首次正式启动前参照升级指南。迁移工具将导入兼容的设置。需要回退时，先关闭 TDesk 自启动并正常退出，再按回退指南操作并重新打开旧版。

**全新安装**

1. 下载并核对 SHA-256
2. 解压整个 ZIP
3. 运行 `TDesk.exe`
4. 从 Dock 打开设置

[按键](docs/releases/v1.0.3.zh-CN.md) · [SHA-256](https://github.com/tuanngbc/TLauncher/releases/tag/v1.0.3)

## 键盘快捷键

| 操作 | undefined |
| --- | --- |
| `Alt+Space` | 打开 Spotlight |
| `F6` | 切换紧凑或全屏视图 |
| `↑ / ↓, Enter` | 选择并打开结果 |
| `Esc` | 关闭 Spotlight |
| `Ctrl+Alt+Win+S` | 切换 Stage |
| `Ctrl+Win+T` | 切换窗口置顶 |

<a name="offline-demo"></a>

## 打开离线演示

下载 main 分支的源码 ZIP，解压后打开 `docs/demo/index.html`. [Source ZIP](https://github.com/tuanngbc/TLauncher/archive/refs/heads/main.zip) · [HTML](docs/demo/index.html)

## 常见问题

**需要付费吗？** 不需要，TDesk 是 GPL-3.0 开源软件。

**它会替换 Windows 或属于其他启动器吗？** 不会。TDesk 是独立的 Windows 桌面工作空间应用。

**可以只用 Dock、连接多屏并且不安装 WebView2 吗？** 可以。在设置中关闭壁纸即可；Dock 支持多显示器，TDesk 无需 WebView2。

**如何退出或开启自启动？** 从 Dock 或设置选择退出。如需登录时启动，请在设置中开启相应选项。

**如何升级？** 先备份，再按升级指南操作。请勿覆盖正在运行的安装目录。

## 隐私、限制与支持

启用在线天气后可能产生网络请求。截图和录屏由用户主动发起，分享前请检查内容。1.0.3 的 Dock 使用透明着色，原生背景模糊推迟到后续版本。报告问题时请附上版本和复现步骤，并隐藏个人信息。

## 署名与许可证

Deskland 是原始项目，Deskland-VN 提供越南语方向的贡献，FluidWin 为当前原生桌面提供基础。TDesk 由 Tuan / tuanngbc 与开源贡献者维护，欢迎在 GitHub 反馈或参与开发。

[BLEZZ0102/Deskland](https://github.com/BLEZZ0102/Deskland) · [nhhoang188/Deskland-VN](https://github.com/nhhoang188/Deskland-VN) · [clooudfn/FluidWin](https://github.com/clooudfn/FluidWin) · [Tuan / tuanngbc](https://github.com/tuanngbc) · [Contributors](https://github.com/tuanngbc/TLauncher/graphs/contributors)

[LICENSE](LICENSE) · [NOTICE](NOTICE) · [THIRD_PARTY_NOTICES](THIRD_PARTY_NOTICES.md) · [TRADEMARKS](TRADEMARKS.md)

<p align="center"><strong>Your Windows. Your Workspace.</strong></p>

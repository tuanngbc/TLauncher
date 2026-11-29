<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="assets/branding/tdesk-v1.0.3/logo-dark.png">
    <img src="assets/branding/tdesk-v1.0.3/logo-light.png" alt="TDesk" width="460">
  </picture>
</p>

<p align="center"><strong>Your Windows. Your Workspace.</strong></p>

[![Release](https://img.shields.io/github/v/release/tuanngbc/TLauncher)](https://github.com/tuanngbc/TLauncher/releases) [![Windows](https://img.shields.io/badge/Windows%2011-x64-0078D4)](https://github.com/tuanngbc/TLauncher/releases) [![GPL-3.0](https://img.shields.io/badge/license-GPL--3.0-blue)](LICENSE)

[Tiếng Việt](README.md) · [English](README.en.md) · [简体中文](README.zh-CN.md)

# Windows 11 原生工作空间

TLauncher 现已更名为 TDesk。同一个开源项目为 Windows 带来独立的多屏 Dock、Stage 和可配置的窗口动画。

TDesk 基于 FluidWin，使用 C++/Win32、Direct3D 11、Direct2D、DirectWrite 和 DirectComposition。原生截图与录屏辅助程序按需启动，无需 WebView2。

**[下载适用于 Windows 11 x64 的 TDesk](https://github.com/tuanngbc/TLauncher/releases/download/v1.0.3/TDesk-1.0.3-win-x64.zip)** · [v1.0.3](docs/releases/v1.0.3.zh-CN.md) · [视觉演示](docs/demo/index.html)

## GitHub Actions 原生截图

![TDesk Desktop](docs/native-screenshots/native-startup.png)

![全屏 Spotlight](docs/native-screenshots/migrated-product-spotlight.png)

![原生设置](docs/native-screenshots/native-settings.png)

## 1.0.3 的变化

- 基于 FluidWin 的原生桌面：Genie、Scale、Drop 窗口动画和 Jelly 移动效果，可配置动画策略。
- 多显示器 Dock、图标标准化、实时预览、自定义圆角、折叠与全屏隐藏。菜单仅影响相关显示器的 Dock。
- Stage：窗口分组、切换及快速关闭、预留工作区域、背景和卡片透明度、WGC 缩略图及最小化快照保留。
- Spotlight 紧凑及全屏搜索、应用和设置搜索、快捷键配置、键盘导航与自定义图标。
- 原生 Start Menu、控制中心、可调整大小的设置窗口、桌面时钟、动态壁纸、截图编辑和录屏。
- TDesk 品牌、集中式关于页面及原生安装包标识。

## 安装、升级与回退

在 Windows 11 x64 上核对 ZIP 的 SHA-256，解压完整软件包并运行 TDesk.exe。保留旁边的 assets、wallpaper 和 branding 目录。正常模式使用当前用户的 LocalAppData\TDesk\Profile 与 HKCU\Software\TDesk\Profile；显式 TEST 模式使用独立且带标记的配置。

升级前正常退出 TLauncher，备份原安装目录、%USERPROFILE%\.deskland-rs 及已验收的 TEST 配置（文件和注册表）。首次运行正式版前执行软件包中的 tdesk-migrate-production.ps1，可通过 -AcceptedTestProfile 指定已验收配置。原生设置优先于已映射的旧设置。验收前保留原安装和源数据。回退时退出应用并使用 -Rollback，必要时恢复原安装和启动项。

验收后在设置中启用开机启动，或使用 TDesk.exe --startup-enable；可在设置中关闭或执行 --startup-disable。任务在当前用户交互式登录时以最低权限运行。启用新版之前关闭旧版启动项。

## 快捷键与性能

在设置中配置 Spotlight、Stage 和截图/录屏快捷键。默认 Spotlight 为 Alt+Space，Stage 为 Ctrl+Alt+Win+S，Ctrl+Win+T 切换置顶。通过 Dock 或设置正常退出。

首次壁纸渲染推迟到界面配置完成之后。CI 收集启动时间点、进程树资源、恢复和原生截图。结果取决于工作负载、硬件、合成器和驱动；不公布未经测量的优化数值。

**限制：** 原生 Dock 模糊尚未独立验证，保留透明着色回退。本版本已接受透明回退方案。

## 署名与许可证

TDesk 由 tuanngbc 及贡献者维护，继承 TLauncher/Deskland 和 FluidWin 项目。参阅关于页面、[LICENSE](LICENSE)、[NOTICE](NOTICE)、[第三方通知](THIRD_PARTY_NOTICES.md) 和 [商标](TRADEMARKS.md)。

[BLEZZ0102/Deskland](https://github.com/BLEZZ0102/Deskland) · [nhhoang188/Deskland-VN](https://github.com/nhhoang188/Deskland-VN) · [clooudfn/FluidWin](https://github.com/clooudfn/FluidWin) · [Tuan / tuanngbc](https://github.com/tuanngbc)

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="assets/branding/tdesk-v1.0.3/logo-dark.png">
    <img src="assets/branding/tdesk-v1.0.3/logo-light.png" alt="TDesk" width="460">
  </picture>
</p>

<p align="center"><strong>Your Windows. Your Workspace.</strong></p>

[![Release](https://img.shields.io/github/v/release/tuanngbc/TLauncher)](https://github.com/tuanngbc/TLauncher/releases) [![Windows](https://img.shields.io/badge/Windows%2011-x64-0078D4)](https://github.com/tuanngbc/TLauncher/releases) [![GPL-3.0](https://img.shields.io/badge/license-GPL--3.0-blue)](LICENSE)

[Tiếng Việt](README.md) · [English](README.en.md) · [简体中文](README.zh-CN.md)

# A native workspace for Windows 11

TLauncher is now TDesk. The same open-source project brings independent multi-display Dock behavior, Stage, and configurable window motion to Windows.

TDesk uses a FluidWin-based C++/Win32 shell with Direct3D 11, Direct2D, DirectWrite and DirectComposition. The native capture helper runs on demand. WebView2 is not required.

**[Download TDesk for Windows 11 x64](https://github.com/tuanngbc/TLauncher/releases/download/v1.0.3/TDesk-1.0.3-win-x64.zip)** · [v1.0.3](docs/releases/v1.0.3.en.md) · [Visual demo](docs/demo/index.html)

## Native screenshots from GitHub Actions

![TDesk Desktop](docs/native-screenshots/native-startup.png)

![Fullscreen Spotlight](docs/native-screenshots/migrated-product-spotlight.png)

![Native Settings](docs/native-screenshots/native-settings.png)

## What changes in 1.0.3

- Native desktop shell based on FluidWin: Genie, Scale and Drop window transitions, Jelly movement, independently configurable animation policies.
- Dock: placement across displays, icon normalization, live previews, custom corners, expanded/collapsed modes and fullscreen suppression. Monitor-local menus no longer request unrelated Docks to open.
- Stage: grouped windows, navigation/quick close, reserved workspace, adjustable background and card opacity, WGC-backed snapshots and retained previews.
- Spotlight: compact or fullscreen search, configurable shortcut, app and settings search, keyboard navigation, persistent catalog and custom icons.
- Start Menu, Control Center, resizable Settings, desktop clocks, live wallpapers, capture editor and recorder remain configurable from the native UI.
- TDesk branding, About with credits, and native package identity.

## Install and upgrade

On Windows 11 x64, verify the archive SHA-256, extract the entire verified package and open TDesk.exe. Keep the assets, wallpaper and branding folders beside the executable. A normal launch uses the current user's LocalAppData\TDesk\Profile and HKCU\Software\TDesk\Profile. Explicit isolated TEST launch uses its separate marked profile.

For upgrade, first close TLauncher normally and back up its installation, %USERPROFILE%\.deskland-rs and any accepted native TEST profile (files and registry). Run the included tdesk-migrate-production.ps1 from the extracted package before the first production launch; optionally provide -AcceptedTestProfile with the accepted profile path. Native settings override mapped legacy settings. Keep the old installation and originals until acceptance. Roll back using -Rollback with the shell stopped and restore the previous installation/startup entry if needed.

Enable startup only after acceptance using Settings or TDesk.exe --startup-enable; disable via Settings or --startup-disable. The scheduled task runs for the interactive current user at logon, with least privilege. Disable the previous version's startup entry before enabling the new one.

## Shortcuts and performance

Adjust Spotlight, Stage and capture shortcuts in Settings. The default Spotlight shortcut is Alt+Space; Stage uses Ctrl+Alt+Win+S. Ctrl+Win+T toggles always-on-top. Exit normally from the Dock or Settings.

Wallpaper first rendering is deferred until after UI setup. Hosted evidence records startup milestones, process-tree resources, runtime recovery and screenshots. Results depend on workload, hardware, compositor and drivers; no unmeasured improvement is claimed.

**Limitation:** actual native Dock backdrop blur remains unverified independently of transparency. The transparent tint fallback is retained. The transparent fallback was accepted for this release.

## Credits and licenses

TDesk is maintained by tuanngbc and contributors, based on prior TLauncher/Deskland work and FluidWin. See the About page, [LICENSE](LICENSE), [NOTICE](NOTICE), [third-party notices](THIRD_PARTY_NOTICES.md) and [trademarks](TRADEMARKS.md) for attribution and redistribution terms.

[BLEZZ0102/Deskland](https://github.com/BLEZZ0102/Deskland) · [nhhoang188/Deskland-VN](https://github.com/nhhoang188/Deskland-VN) · [clooudfn/FluidWin](https://github.com/clooudfn/FluidWin) · [Tuan / tuanngbc](https://github.com/tuanngbc)

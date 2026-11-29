<p align="center"><picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/branding/tdesk-v1.0.3/logo-dark.png">
  <img src="assets/branding/tdesk-v1.0.3/logo-light.png" alt="TDesk" width="420">
</picture></p>

<p align="center"><strong>Your Windows. Your Workspace.</strong></p>

# TDesk — Make Windows your workspace

TDesk brings a macOS-inspired Dock, Stage Manager, Spotlight, and interactive wallpapers to the Windows desktop. Keep favorite apps close, switch between groups of windows, and set up each display around the way you work. TDesk is free and open source, and is the new name for TLauncher from v1.0.3.

[![Release](https://img.shields.io/github/v/release/tuanngbc/TLauncher)](https://github.com/tuanngbc/TLauncher/releases/tag/v1.0.3) [![Windows 11 x64](https://img.shields.io/badge/Windows%2011-x64-0078D4)](https://github.com/tuanngbc/TLauncher/releases/download/v1.0.3/TDesk-1.0.3-win-x64.zip) [![Native C++](https://img.shields.io/badge/Native-C%2B%2B-00599C)](#technology) [![GPL-3.0](https://img.shields.io/badge/license-GPL--3.0-blue)](LICENSE) [![Downloads](https://img.shields.io/github/downloads/tuanngbc/TLauncher/total)](https://github.com/tuanngbc/TLauncher/releases) [![Stars](https://img.shields.io/github/stars/tuanngbc/TLauncher)](https://github.com/tuanngbc/TLauncher/stargazers)

[Tiếng Việt](README.md) · [English](README.en.md) · [简体中文](README.zh-CN.md)

**[Download TDesk for Windows 11 x64](https://github.com/tuanngbc/TLauncher/releases/download/v1.0.3/TDesk-1.0.3-win-x64.zip)** · [Release notes](docs/releases/v1.0.3.en.md) · [Visual demo](#offline-demo) · [Report an issue](https://github.com/tuanngbc/TLauncher/issues)

<p align="center"><img src="docs/images/showcase/dual-monitor-real.webp" alt="TLauncher 1.0.2 screenshot" width="1120"></p>

<p align="center"><em>A landscape and portrait setup captured in TLauncher 1.0.2. This photo illustrates the workspace layout; screenshots of TDesk 1.0.3 are labeled below.</em></p>

## Explore TDesk

| TDesk | |
| --- | --- |
| [Dock](#dock) | Pin apps and preview their windows. |
| [Stage Manager](#stage) | Switch between groups of windows. |
| [Spotlight](#spotlight) | Find apps and settings. |
| [Native Motion](#motion) | Choose effects and timing. |
| [Interactive Live Wallpapers](#wallpaper) | Pick a scene and tune its motion. |
| [Multi-Monitor Workspace](#displays) | Arrange each display to suit your work. |
| [Dynamic Notch and Desktop Utilities](#utilities) | Check the time, capture, and record. |
| [Personalization and Settings](#settings) | Change appearance and keyboard shortcuts. |

## What’s new in 1.0.3

The new identity comes with a native shell based on FluidWin. Dock reacts separately on each display, Stage stacks related windows, and Spotlight has two views. Native Settings brings preferences and About together; Dynamic Notch is optional. Dock, Stage and hotkeys are set up before the first wallpaper render. Guardian helps restore the desktop after an unexpected exit, and the upgrade tool brings over compatible settings.

[CHANGELOG](CHANGELOG.md) · [Release notes](https://github.com/tuanngbc/TLauncher/releases/tag/v1.0.3)

<a name="dock"></a>

## Dock — Keep your favorite apps close

Pin everyday apps, hover for magnification or Live Preview, then pick the window you want. Give custom shortcuts their own icons. Under Settings → Dock, choose expanded, collapsed or hidden, and adjust size, screen edge, opacity and corner rounding. On multiple displays, using one Dock does not need to reveal another.

<p align="center"><img src="docs/images/showcase/dock.webp" alt="Dock — Keep your favorite apps close" width="820"></p>

<p align="center"><em>TLauncher 1.0.2 screenshot</em></p>

<a name="stage"></a>

## Stage Manager — Organize windows in groups

Choose Perspective or Flat in Settings → Stage. Hover a card for a preview, use the arrows to switch windows in a group, or close the selected window with X. Stage can retain the last thumbnail while a window is minimized. Turn on workspace reservation to leave room for Stage when maximizing windows.

<p align="center"><img src="docs/images/showcase/stage.webp" alt="Stage Manager — Organize windows in groups" width="980"></p>

<p align="center"><em>TLauncher 1.0.2 screenshot</em></p>

<a name="spotlight"></a>

## Spotlight — Find it and open it

Open Spotlight with Alt+Space or your own shortcut. Type an app or setting name, choose a result with the arrow keys and Enter, or dismiss with Esc. F6 switches between the compact search box and the fullscreen catalog. Wave options are independent; opacity and animation speed are adjustable in Settings. A shared icon cache avoids repeatedly decoding the same images.

| Compact | Fullscreen |
| --- | --- |
| A small search box to open an app or setting quickly. | A fullscreen catalog for browsing apps by icon. |

<p align="center"><img src="docs/native-screenshots/migrated-product-spotlight.png" alt="Spotlight" width="980"></p>

<p align="center"><em>TDesk 1.0.3 native screenshot</em></p>

<a name="motion"></a>

## Native Motion — Motion at your pace

In Settings → Motion, follow Windows, use TDesk’s own effects, or turn TDesk effects off. The independent policy can animate while Windows Animation effects are off. Try Genie when minimizing and restoring, Drop for window transitions, and Jelly when dragging. Adjust speed to taste; effects vary with the window and selected policy.

Alongside Genie, Drop and Jelly, native transitions can apply when opening, minimizing, restoring or maximizing a supported window.

[Motion illustration in the browser demo](#offline-demo)

<a name="wallpaper"></a>

## Interactive Live Wallpapers

Pick a scene in Settings → Wallpaper. Depending on the theme, tune ripples, clouds, weather, time-based lighting, or characters and objects. Choose synchronized, independent, or panoramic layouts. Pause when the desktop is covered to avoid unnecessary rendering.

### All 16 included scenes

| | | | |
| --- | --- | --- | --- |
| <img src="docs/images/showcase/wallpapers/meadow.webp" alt="Meadow" width="210"><br>Meadow | <img src="docs/images/showcase/wallpapers/beach.webp" alt="Beach" width="210"><br>Beach | <img src="docs/images/showcase/wallpapers/beach-turquoise.webp" alt="Maldives" width="210"><br>Maldives | <img src="docs/images/showcase/wallpapers/lake.webp" alt="Lake" width="210"><br>Lake |
| <img src="docs/images/showcase/wallpapers/sky.webp" alt="Sky" width="210"><br>Sky | <img src="docs/images/showcase/wallpapers/ocean.webp" alt="Ocean" width="210"><br>Ocean | <img src="docs/images/showcase/wallpapers/rainforest.webp" alt="Rainforest" width="210"><br>Rainforest | <img src="docs/images/showcase/wallpapers/mocchau.webp" alt="Plum Blossom" width="210"><br>Plum Blossom |
| <img src="docs/images/showcase/wallpapers/tet-sakura.webp" alt="Spring Cherry Blossoms" width="210"><br>Spring Cherry Blossoms | <img src="docs/images/showcase/wallpapers/cat-hill.webp" alt="Sunny Cat Hill" width="210"><br>Sunny Cat Hill | <img src="docs/images/showcase/wallpapers/stadium.webp" alt="Football Stadium" width="210"><br>Football Stadium | <img src="docs/images/showcase/wallpapers/aquarium.webp" alt="Goldfish Aquarium" width="210"><br>Goldfish Aquarium |
| <img src="docs/images/showcase/wallpapers/commute.webp" alt="Afternoon Commute" width="210"><br>Afternoon Commute | <img src="docs/images/showcase/wallpapers/summer-porch.webp" alt="Summer Porch" width="210"><br>Summer Porch | <img src="docs/images/showcase/wallpapers/cats.webp" alt="Kittens on the Hill" width="210"><br>Kittens on the Hill | <img src="docs/images/showcase/wallpapers/boxing-ring.webp" alt="Boxing Ring" width="210"><br>Boxing Ring |

<a name="displays"></a>

## Multi-Monitor Workspace

Mix landscape and portrait screens with different DPI settings. Choose where Dock and Stage appear, place two desktop clocks independently, and span displays with one panorama or assign separate scenes.

<p align="center"><img src="docs/images/showcase/dual-monitor-real.webp" alt="Multi-Monitor Workspace" width="980"></p>

<p align="center"><em>TLauncher 1.0.2 screenshot</em></p>

<a name="utilities"></a>

## Dynamic Notch and Desktop Utilities

Dynamic Notch and Control Center make status and quick actions accessible. Open apps from Start Menu and position windows with Snap Layout. Check dates in Calendar, customize individual lines on two clocks, edit a screenshot in Screenshot Editor, or record a workflow with Screen Recorder. Capture shortcuts are configurable.

<p align="center"><img src="docs/images/showcase/clocks.webp" alt="Dynamic Notch and Desktop Utilities" width="980"></p>

<p align="center"><em>TLauncher 1.0.2 screenshot</em></p>

<a name="settings"></a>

## Personalization and Settings

Choose light or dark appearance, resize Settings, and use sliders or numeric inputs where available. Edit shortcuts, turn individual features off, and choose Vietnamese, English, or Simplified Chinese. About gathers version information and project credits.

<p align="center"><img src="docs/native-screenshots/native-settings.png" alt="Settings" width="980"></p>

<p align="center"><em>TDesk 1.0.3 native screenshot</em></p>

<a name="technology"></a>

## Technology and performance

The shell uses C++/Win32, Direct3D 11, Direct2D, DirectWrite, and DirectComposition. Shared graphics resources, bounded caches, and deferred optional initialization help avoid repeated work. TDesk does not require WebView2; the capture helper starts on demand. Resource use varies by display, scene, and workload.

## Install and get started

Use Windows 11 x64. Download the official ZIP, check its SHA-256, extract the whole package to one folder, and open TDesk.exe. Open Settings from the Dock menu. Try Dock, Stage, and Spotlight first, then turn on the wallpaper and utilities you want. Enable Start with Windows in Settings to launch when you sign in.

Upgrading from TLauncher 1.0.2? Quit the old app, back up its installation and profile, and follow the upgrade guide before first production launch. The migration imports compatible values. To go back, disable TDesk startup, exit normally, follow the rollback instructions, and reopen the previous version.

**Fresh installation**

1. Download and verify the SHA-256
2. Extract the entire ZIP
3. Run `TDesk.exe`
4. Open Settings from Dock

[Keys](docs/releases/v1.0.3.en.md) · [SHA-256](https://github.com/tuanngbc/TLauncher/releases/tag/v1.0.3)

## Keyboard shortcuts

| Action | undefined |
| --- | --- |
| `Alt+Space` | Open Spotlight |
| `F6` | Switch Compact/Fullscreen |
| `↑ / ↓, Enter` | Select and open a result |
| `Esc` | Close Spotlight |
| `Ctrl+Alt+Win+S` | Toggle Stage |
| `Ctrl+Win+T` | Toggle always on top |

<a name="offline-demo"></a>

## Open the offline demo

Download the main source ZIP, extract it, then open `docs/demo/index.html`. [Source ZIP](https://github.com/tuanngbc/TLauncher/archive/refs/heads/main.zip) · [HTML](docs/demo/index.html)

## Frequently asked questions

**Is it free?** Yes. TDesk is open-source software under GPL-3.0.

**Does it replace Windows or belong to another launcher?** No. TDesk is an independent Windows desktop workspace app.

**Can I use just Dock, across multiple monitors, without WebView2?** Yes. Turn wallpaper off in Settings if you don’t need it. Dock supports multiple displays and TDesk does not require WebView2.

**How do I quit or enable startup?** Choose Exit in Dock or Settings. Enable Windows startup in Settings if you want it to open at sign-in.

**How do I upgrade?** Back up first and follow the upgrade guide. Never extract over a running install.

## Privacy, limitations, and support

Online weather can use the network when enabled. Screenshots and recordings are user-initiated; review them before sharing. Dock 1.0.3 uses a transparent tint, with native backdrop blur deferred. Include your version and steps when reporting a problem, and redact personal data.

## Credits and license

Deskland is the original project, Deskland-VN contributed the Vietnamese direction, and FluidWin provides the current native desktop foundation. Tuan / tuanngbc and open-source contributors maintain TDesk. Feedback and contributions are welcome on GitHub.

[BLEZZ0102/Deskland](https://github.com/BLEZZ0102/Deskland) · [nhhoang188/Deskland-VN](https://github.com/nhhoang188/Deskland-VN) · [clooudfn/FluidWin](https://github.com/clooudfn/FluidWin) · [Tuan / tuanngbc](https://github.com/tuanngbc) · [Contributors](https://github.com/tuanngbc/TLauncher/graphs/contributors)

[LICENSE](LICENSE) · [NOTICE](NOTICE) · [THIRD_PARTY_NOTICES](THIRD_PARTY_NOTICES.md) · [TRADEMARKS](TRADEMARKS.md)

<p align="center"><strong>Your Windows. Your Workspace.</strong></p>

<p align="center">
  <img src="resources/dockyard.svg" alt="Dockyard logo" width="96">
</p>

<h1 align="center">Dockyard</h1>

<p align="center">
  Your Docker containers and compose projects, in one light native Linux window.
</p>

<p align="center">
  <a href="https://github.com/Lusan-sapkota/dockyard/releases/latest"><img src="https://img.shields.io/github/v/release/Lusan-sapkota/dockyard?label=release&color=3B8BFF" alt="Latest release"></a>
  <a href="https://github.com/Lusan-sapkota/dockyard/actions/workflows/build.yml"><img src="https://img.shields.io/github/actions/workflow/status/Lusan-sapkota/dockyard/build.yml?branch=main&label=build" alt="Build status"></a>
  <a href="LICENSE"><img src="https://img.shields.io/github/license/Lusan-sapkota/dockyard?color=1FD6A0" alt="License"></a>
  <img src="https://img.shields.io/badge/platform-Linux-FFB020" alt="Platform: Linux">
  <img src="https://img.shields.io/badge/Qt-6.8%2B-41CD52?logo=qt&logoColor=white" alt="Qt 6.8 or newer">
</p>

<p align="center">
  <a href="https://dockyard.lusansapkota.com.np"><b>Website</b></a> &nbsp;&nbsp;
  <a href="https://dockyard.lusansapkota.com.np/#install"><b>Install</b></a> &nbsp;&nbsp;
  <a href="https://github.com/Lusan-sapkota/dockyard/releases/latest"><b>Download</b></a>
</p>

<p align="center">
  <img src="docs/images/containers-dark.png" alt="Dockyard showing the containers of a compose project" width="860">
</p>

## Features

- Containers, images, volumes and networks that update live from Docker's event stream
- Compose projects from any folder: up, down, restart and edit the compose file
- Logs you can follow and filter with regular expressions
- CPU and memory charts per container and per compose project
- Clean up with a preview of what is removed, a terminal into any container, Docker contexts
- Tray icon, notifications, light and dark themes, signed automatic updates

## Install

Get the .deb, .rpm or AppImage from the [latest release](https://github.com/Lusan-sapkota/dockyard/releases/latest). The [website](https://dockyard.lusansapkota.com.np/#install) has the steps for each one.

## Build

Needs Qt 6.8 or newer, CMake 3.21 or newer, OpenSSL 3, Ninja and a C++20 compiler. The package names are on the [website](https://dockyard.lusansapkota.com.np/#build).

```sh
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
./build/src/dockyard
```

## Feedback

Dockyard is made for Linux. For another platform, a bug or an idea, [open an issue](https://github.com/Lusan-sapkota/dockyard/issues) or email [contact@lusansapkota.com.np](mailto:contact@lusansapkota.com.np).

## License

[GPL-3.0](LICENSE)

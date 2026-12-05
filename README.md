# Dockyard

A lightweight native Linux desktop app, built with Qt and C++, to manage all your Docker containers and compose projects from one window.

Status: early development.

## Build and run

Requires Qt 6.8 or newer, CMake 3.21 or newer, Ninja and a C++20 compiler. Ubuntu 24.04 ships Qt 6.4, so use a newer release or install Qt from the Qt online installer.

On a distribution that ships Qt 6.8 or newer (Debian or Ubuntu names):

```sh
sudo apt install cmake ninja-build g++ qt6-base-dev qt6-declarative-dev qt6-declarative-dev-tools qt6-svg-dev qml6-module-qtquick-controls qml6-module-qtquick-layouts qml6-module-qtquick-dialogs qml6-module-qt-labs-platform
```

Commands, run from the repository root:

```sh
cmake -S . -B build -G Ninja      # configure
cmake --build build               # build
./build/src/dockyard              # run the app
ctest --test-dir build --output-on-failure   # run tests
rm -rf build                      # clean
```

## Packages and other platforms

Dockyard is built for Linux, and I package it for Linux myself, because that is what I use and what I can test.

If you use another operating system and want Dockyard there, please open an issue or email me at [contact@lusansapkota.com.np](mailto:contact@lusansapkota.com.np). I will be happy to build it for you. I only have Linux, so I will need your help to test the build before it is released.

## Releases and updates

Each release ships a .deb, an .rpm, an AppImage and a .tar.gz. Dockyard checks GitHub for a new release once a day, and Settings has a Check for updates button. An AppImage replaces itself, a .deb or .rpm is installed through the system password prompt, and other builds open the release page.

Updates are only installed when `SHA256SUMS` is signed by the key in `packaging/release-key.pem` and the file matches its checksum. To release:

```sh
git tag v0.2.0 && git push origin v0.2.0   # CI tests, packages and drafts the release
packaging/sign-release.sh v0.2.0           # signs the checksums with your key and publishes it
```

The version shown in the app comes from the newest `v*` git tag.

## Feedback

Open an issue or send me an email at [contact@lusansapkota.com.np](mailto:contact@lusansapkota.com.np).

## License

GPL-3.0, see [LICENSE](LICENSE).

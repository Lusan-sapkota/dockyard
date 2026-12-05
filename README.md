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

## Feedback

Want a package or a feature? Open an issue or send me an email, and I will help you test it.

## License

GPL-3.0, see [LICENSE](LICENSE).

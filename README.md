# minecraft-c

A C17 client and server project for Minecraft Beta 1.7.3 on x86-64 Windows
and Linux. Development focuses on single-player. You can create a world,
load a save and try the [tested gameplay paths](docs/status.md). Unrestricted
play is still in development.

## Build and test

Install CMake 3.24 or newer, Ninja, Python 3.10 or newer and a C17 compiler.
OpenAL Soft also needs a C++20 compiler. Use a Visual Studio developer shell
on Windows. On Linux, install the [development packages](docs/building.md)
first. CMake downloads pinned dependencies during setup.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
```

Follow the [build and resource guide](docs/building.md) to import your own
resources, configure offline builds or run optional reference checks.

## Project guide

- [Gameplay coverage](docs/parity.md) and [roadmap](docs/roadmap.md)
- [Subsystems](docs/architecture.md) and [tests](docs/testing.md)
- [Project wiki](https://github.com/frankischilling/minecraft-c/wiki)

Original code and documentation in this project use the [MIT license](LICENSE).
[Dependencies](docs/dependencies.md) retain their own licenses. Releases exclude
Minecraft binaries, assets, decompiled source, launcher data and worlds.

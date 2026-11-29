# Blue-ray Copier

Cross-platform C++20 foundation for a Blu-ray copying application. This first build provides a verified file-tree copy workflow and optical-drive discovery scaffolding. It does **not** yet create ISO images, read raw sectors, burn discs, or provide a graphical interface.

## Requirements

- CMake 3.20+
- C++20 compiler (MSVC 2022, Apple Clang, or GCC/Clang)
- OpenSSL 3.x development package

## Build

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build --output-on-failure
```

## Run

```sh
./build/blue-ray-copier drives
./build/blue-ray-copier copy-files "/path/to/mounted/disc" "/path/to/backup"
./build/blue-ray-copier verify "/path/to/mounted/disc" "/path/to/backup"
```

On Windows, run `build\\Release\\blue-ray-copier.exe` instead. Use a destination on a different volume with enough free space. Existing files at the destination are overwritten. Symlinks and special files are skipped.

## Current platform status

- Linux: `/sys/block/sr*` optical-drive discovery implemented; build and tests run in the current development container.
- Windows: drive-letter optical device enumeration implemented; Windows build not run here.
- macOS: `/dev/disk*` enumeration placeholder only; proper optical-media classification and device I/O remain to be implemented and tested on macOS 12.

## Roadmap

1. Native optical-device abstraction and media capability probing (MMC).
2. Sector image acquisition with explicit capacity/read-error handling.
3. ISO authoring for file-level copies and ISO validation.
4. Disc writing through platform-native APIs and read-back verification.
5. Qt 6 desktop UI and packaged Windows/macOS builds.

Only use this tool on media you are authorized to copy. It does not attempt to defeat disc encryption or copy protection.

## Hacker-style desktop GUI (v0.2.0)

When Qt 6.2+ Widgets and Concurrent are installed, CMake also builds `blue-ray-copier-gui`.
The GUI provides optical-drive enumeration, mounted-disc source selection, backup destination
selection, asynchronous file copy and SHA-256 verification. The progress indicator is indeterminate
because the current core API does not yet expose per-file progress callbacks.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
./build/blue-ray-copier-gui
```

On Windows, run `build\\Release\\blue-ray-copier-gui.exe`. On macOS, run the generated GUI executable
from the build directory. Qt 6 is an optional dependency; without it, only the CLI/core targets build.

This GUI is the first functional shell around the existing file-copy/verify core. It does not yet
perform raw-sector reads, author ISO images, or burn optical media.

## Universal macOS application package

The repository includes a GitHub Actions workflow at
`.github/workflows/macos-universal.yml`. It builds the GUI separately for Intel
(`x86_64`) and Apple Silicon (`arm64`), targets macOS 12.0, deploys the Qt
frameworks into each application bundle, and combines the Mach-O binaries into
a universal `BlueRayCopier.app`.

To run the packaging workflow, push this project to a GitHub repository and
select **Actions → Build universal macOS app → Run workflow**, or push a
version tag such as `v0.2.1`. The resulting
`BlueRayCopier-macOS-Universal` ZIP is published as a workflow artifact.

End users do not need Xcode, CMake, Qt, or OpenSSL installed. The build runners
provide those tools and the app bundle includes the Qt frameworks; OpenSSL is
linked statically for the macOS build.

**Signing note:** the workflow currently applies ad-hoc signing only. It does
not perform Developer ID signing or Apple notarization. macOS may therefore
show a Gatekeeper warning when opening the downloaded app. A Developer ID
certificate and Apple Developer account are needed for a fully signed and
notarized public release.

**Validation note:** this workflow is prepared but has not yet been executed
on GitHub-hosted macOS runners in this environment. A successful CI run is
required before claiming that the universal bundle works on Monterey. The
macOS optical-drive enumerator is still preliminary and needs native-device
testing; raw-sector imaging and disc burning are not implemented.

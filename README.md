# eBrowser — Embedded Web Browser

[![CI](https://github.com/embeddedos-org/eBrowser/actions/workflows/ci.yml/badge.svg)](https://github.com/embeddedos-org/eBrowser/actions/workflows/ci.yml)
[![CodeQL](https://github.com/embeddedos-org/eBrowser/actions/workflows/codeql.yml/badge.svg)](https://github.com/embeddedos-org/eBrowser/actions/workflows/codeql.yml)
[![Scorecard](https://github.com/embeddedos-org/eBrowser/actions/workflows/scorecard.yml/badge.svg)](https://github.com/embeddedos-org/eBrowser/actions/workflows/scorecard.yml)
[![Release](https://github.com/embeddedos-org/eBrowser/actions/workflows/release.yml/badge.svg)](https://github.com/embeddedos-org/eBrowser/actions/workflows/release.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)

A small, privacy-oriented web browser written in **C11** for embedded devices
and desktops. It has its own HTML/CSS/DOM/layout engine, draws its UI with
[LVGL](https://lvgl.io) and uses [mbedTLS](https://github.com/Mbed-TLS/mbedtls)
for TLS. It builds for SDL2 desktops, the EmbeddedOS (EoS) platform, and
WebAssembly (Emscripten).

> **Scope:** eBrowser renders a limited subset of HTML and CSS for constrained
> devices. It is not a full desktop-class browser engine and does not aim for
> full web-platform compatibility.

## Status

**Experimental.** The core engine, network stack and browser shell build and
have C unit tests, but several modules are still thin or placeholder
implementations:

| Area | State |
|---|---|
| HTML parser, CSS parser, DOM, block/inline + flex layout, SVG parser | Implemented, unit-tested (`tests/test_*.c`) |
| HTTP/1.1 client, URL parser, cookies, cache | Implemented; URL parser, cookies and cache are unit-tested, the HTTP client is not |
| TLS via mbedTLS, crypto helpers, secure storage | Implemented; TLS and crypto are unit-tested, secure storage is not |
| Privacy engine, tracker blocker, bookmarks, tabs, downloads | Implemented, unit-tested |
| Sandbox, firewall, anti-fingerprinting, DNS security | Experimental. Do not rely on them as a security boundary |
| JavaScript (`src/engine/js_engine.c`) | Stub only: timers and a simple `console.log` handler. No script interpreter. |
| GPU renderer (`src/engine/gpu_renderer.c`) | Stub: reports no GPU and does no drawing |
| DevTools, reader mode, themes | Basic data structures; minimal UI integration |

Within EoS, new feature work on eBrowser is on hold while the core platform
matures. Recent changes are bug fixes (see [CHANGELOG.md](CHANGELOG.md)).

Version numbers in the repo do not currently agree: `CMakeLists.txt` says
2.0.2, `CITATION.cff` says 3.0.0, and `CHANGELOG.md` lists 3.0.1. Check the
GitHub releases page for the published version.

## What it does

- Parses HTML into a DOM, applies CSS, computes block/inline and flexbox
  layout, and paints the result onto an LVGL canvas.
- Fetches pages over HTTP/1.1 using POSIX sockets or Winsock. HTTPS goes
  through mbedTLS when `eBrowser_USE_MBEDTLS=ON` (the default).
- Browser shell (`src/browser/`): omnibox, tabs, bookmarks, history and
  settings pages (`about:home`, `chrome://bookmarks`, `chrome://history`,
  `chrome://settings`).
- Privacy engine: tracker blocking, and referrer-policy rules built so a bug
  can only under-disclose. The guarantees are written down in
  [docs/privacy-invariants.md](docs/privacy-invariants.md).
- WebExtensions-style manifest parsing, URL match patterns, per-extension
  storage, message ports, alarms and context menus (`src/extensions/`).
- Compiler hardening flags are on by default (`-fstack-protector-strong`,
  `_FORTIFY_SOURCE=2`, PIE, and RELRO/now on non-Apple targets).

## Where it fits in EoS

eBrowser is a product-tier application in the EmbeddedOS stack (tier E,
"Domain & products"). It runs on top of the EoS platform and services. It is
not part of the core platform's critical path.

## Build modules

Modules are switched with CMake options in `CMakeLists.txt`. All are `ON` by
default except `eBrowser_BUILD_JS` and `eBrowser_BUILD_FUZZ`.

| Module | Source | Option |
|---|---|---|
| Engine (HTML, CSS, DOM, layout, SVG, JS stub, GPU stub) | `src/engine/` | `eBrowser_BUILD_ENGINE` |
| Render | `src/render/` | `eBrowser_BUILD_RENDER` |
| Network (HTTP, cookies, cache, URL) | `src/network/` | `eBrowser_BUILD_NETWORK` |
| Input | `src/input/` | `eBrowser_BUILD_INPUT` |
| Security (crypto, TLS, permissions, secure storage) | `src/security/` | `eBrowser_BUILD_SECURITY` |
| Sandbox, memory safety, firewall, anti-fingerprint, DNS | `src/security/{sandbox,memory,firewall,anti_fingerprint,dns}/` | `eBrowser_BUILD_SANDBOX` |
| Privacy and tracker blocker | `src/privacy/` | `eBrowser_BUILD_PRIVACY` |
| Extensions | `src/extensions/` | `eBrowser_BUILD_EXTENSIONS` |
| Performance (thread pool, LRU cache) | `src/perf/` | `eBrowser_BUILD_PERF` |
| UI (tabs, bookmarks, downloads, devtools, reader mode, themes) | `src/ui/` | `eBrowser_BUILD_UI` |
| Telemetry and plugins | `src/telemetry/`, `src/plugin/` | always built |
| Browser shell | `src/browser/` | `eBrowser_BUILD_BROWSER` |

Note: `eBrowser_BUILD_JS` and `eBrowser_BUILD_FIREWALL` are declared but not
used yet. `js_engine.c` is always compiled into the engine library, and the
firewall is built with the other `eBrowser_BUILD_SANDBOX` modules.

## Quick start

Requirements: CMake 3.16 or newer, a C11 compiler, and SDL2 for the desktop
GUI. If SDL2 is missing, the libraries and tests still build and the GUI
target is skipped. LVGL (`release/v9.2`) and mbedTLS (`v3.6.0`) are fetched
with CMake `FetchContent` on first configure, so that step needs network
access unless LVGL is vendored under `extern/lvgl/`.

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build -j
ctest --test-dir build --output-on-failure
./build/port/eBrowser https://example.com    # SDL2 desktop GUI
```

The CMake files set the platform from the toolchain:

- **SDL2 desktop** (default): builds the `eBrowser` executable from
  `port/sdl2/`.
- **EoS**: a toolchain file whose name ends in `eos.cmake` builds the
  `eBrowser_eos` static library from `port/eos/`. That toolchain file is not
  in this repo; it comes from the EoS build environment.
- **Web**: an Emscripten build produces `eBrowser_web` from `port/web/`.

See [docs/platform-guide.md](docs/platform-guide.md) for per-platform notes.

### Helper scripts

`setup.sh` (Linux/macOS) and `setup_macos.sh` install missing tools and then
configure and build. On Linux, `setup.sh` runs the system package manager with
`sudo`. On macOS the scripts use Homebrew. `setup.bat` (Windows) needs CMake
already installed; it installs SDL2 through vcpkg if vcpkg is present, and
otherwise builds the libraries and tests without the GUI.

## Tests

- **C tests (CTest):** 25 tests registered in `tests/CMakeLists.txt`. They
  cover the DOM, HTML, CSS, layout/flex, SVG, URL, omnibox, input, platform,
  crypto, TLS, security, memory safety, sandbox, firewall, anti-fingerprinting,
  extensions, privacy (including privacy invariants), tabs, bookmarks,
  downloads and the perf cache. They are the tests that exercise the real C
  code.
- **Extra executables:** `benchmark`, `load_test`, `load_test_combined` and
  `perf_regression` are built but are not CTest tests. `http2_server` is built
  only where `sys/epoll.h` exists (Linux).
- **Fuzzing:** `-DeBrowser_BUILD_FUZZ=ON` with Clang builds libFuzzer targets
  for the HTML, CSS and URL parsers, the XSS filter and the firewall
  (`fuzz/`).
- **Python suite:** `python run_all_tests.py` runs `pytest` over
  `tests/unit`, `tests/functional`, `tests/performance` and
  `tests/simulation`. These tests do not load or call the C code. They check
  standalone Python helpers and placeholders, so passing them says nothing
  about the browser. They use `unittest`, so they also run without pytest:
  `python3 -m unittest discover -s tests -t .`

## Repository layout

```
src/                Browser modules (C)
include/ebrowser/   Public headers (sources include them as "eBrowser/...";
                    include/eBrowser is a symlink to this directory)
platform/           Platform abstraction (platform.c)
port/               Entry points: sdl2/, eos/, web/ (Emscripten)
extern/             LVGL config, version header template
tests/              C tests (CTest), benchmarks, Python suites
fuzz/               libFuzzer harnesses and corpus (opt-in)
docs/               Architecture, platform guide, privacy invariants, book, wiki, site
sbom/               CycloneDX SBOM and check script
extension/          Separate Manifest V3 browser extension (JS; does not use the C engine)
web-app/            Separate React/Vite web front-end (does not use the C engine)
mobile/             Separate Expo / React Native app (does not use the C engine)
enterprise/         Docker Compose, Helm chart, deployment guide
installer/          Windows installer assets
```

The root `Dockerfile` is a generic Python service template. It does not build
the C browser.

## Documentation

- [docs/architecture.md](docs/architecture.md): layers and modules
- [docs/platform-guide.md](docs/platform-guide.md): SDL2, EoS and Emscripten builds
- [docs/privacy-invariants.md](docs/privacy-invariants.md): privacy engine guarantees
- [docs/wiki/](docs/wiki/): getting started, development, FAQ
- [docs/book/](docs/book/): long-form documentation
- Project site (from `docs/site/`): https://embeddedos-org.github.io/eBrowser/
- [SECURITY.md](SECURITY.md): how to report a vulnerability
- [CHANGELOG.md](CHANGELOG.md)

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md). In short, write C11 that compiles
clean with `-Wall -Wextra`, use `snake_case` and `<stdint.h>` types, follow
Conventional Commits, and run `ctest` before you open a pull request. Community
expectations are in [CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md).

## License

MIT. See [LICENSE](LICENSE). Copyright (c) 2024-2026 EmbeddedOS (EoS) Research
Foundation.

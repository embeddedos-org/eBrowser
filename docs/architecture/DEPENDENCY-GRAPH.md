# eBrowser: Dependency graph

- Status: Proposed
- Last verified against: master at c20e17c
- Organisation design: EoS v10.2.1 (`.github/docs/ecosystem/`)

## Build and runtime dependencies

C browser (the subject of this set):

| Dependency | Version or ref | Where it is pinned | Use |
| --- | --- | --- | --- |
| CMake | 3.16 or newer | `cmake_minimum_required` in [`CMakeLists.txt`](../../CMakeLists.txt) | Build |
| C compiler | C11 | `CMAKE_C_STANDARD 11` in [`CMakeLists.txt`](../../CMakeLists.txt) | Build |
| LVGL | Branch `release/v9.2`, shallow clone; or a copy under `extern/lvgl/` if present | `FetchContent_Declare(lvgl ...)` in [`CMakeLists.txt`](../../CMakeLists.txt); configuration in [`extern/lv_conf.h`](../../extern/lv_conf.h) | User interface and drawing |
| mbedTLS | Tag `v3.6.0`, shallow clone; only when `eBrowser_USE_MBEDTLS=ON` (default) | `FetchContent_Declare(mbedtls ...)` in [`CMakeLists.txt`](../../CMakeLists.txt) | TLS and crypto (`src/security/`) |
| SDL2 | Any version found by `find_package`, `pkg-config` or `find_library` | [`port/CMakeLists.txt`](../../port/CMakeLists.txt) | Desktop window and input; the GUI target is skipped when SDL2 is absent |
| Emscripten | Not pinned | Toolchain supplied by the builder | Web target |
| EoS toolchain file (`*eos.cmake`) | Not pinned; not in this repository | Matched by name in [`CMakeLists.txt`](../../CMakeLists.txt) | EoS target |
| POSIX sockets, Winsock (`ws2_32`), `shell32`, `pthread` | System | [`src/network/CMakeLists.txt`](../../src/network/CMakeLists.txt), [`src/browser/CMakeLists.txt`](../../src/browser/CMakeLists.txt), [`src/perf/CMakeLists.txt`](../../src/perf/CMakeLists.txt) | Platform services |

Test and tooling dependencies: Python 3 with `pytest` or `unittest` for the Python suites ([`run_all_tests.py`](../../run_all_tests.py)); Clang with libFuzzer for `fuzz/` ([`fuzz/CMakeLists.txt`](../../fuzz/CMakeLists.txt)); Valgrind and cppcheck installed in [`.github/workflows/nightly.yml`](../../.github/workflows/nightly.yml).

JavaScript products (separate, listed for completeness): the web app pins ranges in [`web-app/package.json`](../../web-app/package.json) with a lock file [`web-app/package-lock.json`](../../web-app/package-lock.json); the mobile app pins ranges in [`mobile/package.json`](../../mobile/package.json) with no lock file in [`mobile/`](../../mobile/); the extension has no package manifest ([`extension/`](../../extension/)).

## Organisation repositories consumed and consuming

| Direction | Repository | Relation | Evidence |
| --- | --- | --- | --- |
| Consumed | `.github` | Reusable `linked-issue-policy.yml`, pinned to commit `9c70a24` | [`.github/workflows/linked-issue.yml`](../../.github/workflows/linked-issue.yml) |
| Consumed | eos | None in code: no eos header or library is referenced; the EoS target relies on an external toolchain file | [`port/eos/main_eos.c`](../../port/eos/main_eos.c), [`platform/platform.c`](../../platform/platform.c) |
| Consuming | eApps | Carries an eBrowser build directory (`desktop-apps/ebrowser/CMakeLists.txt`) as a copy; organisation architecture records that eApps vendors plain copies of eDB, eBrowser and eOffice | architecture.md §2 eApps row; GitHub contents API on eApps, 2026-12-15 |
| Consuming | embeddedos-stack | Lists eBrowser in `ecosystem.json` and `build-matrix.json` | GitHub code search on embeddedos-stack, 2026-12-15 |

## Dependency diagram

```mermaid
flowchart LR
  subgraph repo["eBrowser (C11)"]
    exe["eBrowser / eBrowser_eos / eBrowser_web"]
    libs["Internal libraries (src/*)"]
    exe --> libs
  end
  libs --> lvgl["LVGL release/v9.2 (FetchContent)"]
  libs --> mbedtls["mbedTLS v3.6.0 (FetchContent)"]
  exe --> sdl2["SDL2 (system)"]
  libs --> os["POSIX sockets / Winsock (system)"]
  gh["embeddedos-org/.github (reusable workflow, SHA pin)"] -.-> repo
  eapps["eApps (copy of build files)"] -.->|"target: pinned ref (EI21)"| repo
  stack["embeddedos-stack (inventory)"] -.-> repo
  repo -.->|"target: network via eos/net? (design silent)"| eosnet["eos/net"]
```

## Licence notes

- eBrowser is MIT ([`LICENSE`](../../LICENSE), [`NOTICE`](../../NOTICE)); the committed SBOM records MIT for the application ([`sbom/ebrowser-2.0.2.cdx.json`](../../sbom/ebrowser-2.0.2.cdx.json)).
- Third-party licences are not recorded in this repository. Upstream, LVGL is MIT, mbedTLS 3.6 is Apache-2.0 or GPL-2.0-or-later, and SDL2 is zlib; these are upstream statements and are not verified against the fetched sources here.
- The JavaScript products bring their own npm dependency trees; no licence inventory for them is committed.

## Current state

- Both fetched C dependencies are resolved at configure time over the network, unless LVGL is vendored under `extern/lvgl/`, which is absent at `c20e17c` ([`extern/`](../../extern/) holds `eb_version.h.in`, `lv_conf.h` and `lvgl.h` only).
- The committed SBOM lists LVGL 9.2 and SDL2 2.x as third-party components and does not list mbedTLS ([`sbom/ebrowser-2.0.2.cdx.json`](../../sbom/ebrowser-2.0.2.cdx.json)). The release SBOMs are generated separately by `anchore/sbom-action` ([`.github/workflows/release.yml`](../../.github/workflows/release.yml)).
- The version header is generated from `PROJECT_VERSION` ([`extern/eb_version.h.in`](../../extern/eb_version.h.in)).

## Target state (v10.2.1)

- Component releases are composed by embeddedos-stack through locks with pinned commits and digests (ADR-203; end-to-end stage 6). The organisation layout rule is: do not copy vendor code into every repository; the stack lock stores immutable source and artifact references (architecture.md §14).
- eApps replaces its vendored eBrowser copy with a pinned ref carrying digest, signature and compatibility fields (EI21).
- Release SBOMs come from the reusable SBOM workflow (end-to-end stage 7).

## Gaps

| Gap | Evidence | Tracked by |
| --- | --- | --- |
| LVGL is fetched by branch name, and both fetched dependencies are refs rather than immutable commits with digests | `FetchContent_Declare` blocks in [`CMakeLists.txt`](../../CMakeLists.txt); ADR-203; architecture.md §14 | [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |
| Committed SBOM omits mbedTLS, which the default build fetches and links | [`sbom/ebrowser-2.0.2.cdx.json`](../../sbom/ebrowser-2.0.2.cdx.json); `eBrowser_USE_MBEDTLS` default `ON` in [`CMakeLists.txt`](../../CMakeLists.txt) | [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |
| eApps carries a copy of eBrowser build files instead of a pinned ref | architecture.md §2 eApps row; eApps `desktop-apps/ebrowser/CMakeLists.txt` | EI21 |
| eBrowser's relation to `eos` is undefined: no eos interface is consumed, and the design does not say whether an L9 browser on an EoS target uses `eos/net` and the eos HAL | [`port/eos/main_eos.c`](../../port/eos/main_eos.c); [`src/network/http.c`](../../src/network/http.c); ADR-207 decision 3 | [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |
| Mobile app has no committed lock file | [`mobile/`](../../mobile/) contains `app.json`, `eas.json`, `package.json`, `src/` only | [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |

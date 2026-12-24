# eBrowser: Dependency graph

- Status: Proposed
- Last verified against: master at c20e17c
- Organisation design: EoS v10.2.1 (`.github/docs/ecosystem/`)

## Build and runtime dependencies

### C browser

| Dependency | Version or ref | Where it is pinned | Use |
| --- | --- | --- | --- |
| CMake | 3.16 or newer | `cmake_minimum_required` in [`CMakeLists.txt`](../../CMakeLists.txt) | Build |
| C compiler | C11 | `CMAKE_C_STANDARD 11` in [`CMakeLists.txt`](../../CMakeLists.txt) | Build |
| LVGL | Branch `release/v9.2`, shallow clone; or a copy under `extern/lvgl/` if present | `FetchContent_Declare(lvgl ...)` in [`CMakeLists.txt`](../../CMakeLists.txt); configuration in [`extern/lv_conf.h`](../../extern/lv_conf.h) | User interface and drawing (`eBrowser_render`, `eBrowser_browser`, ports) |
| mbedTLS | Tag `v3.6.0`, shallow clone; only when `eBrowser_USE_MBEDTLS=ON` (default); its tests and programs are switched off | `FetchContent_Declare(mbedtls ...)` in [`CMakeLists.txt`](../../CMakeLists.txt) | TLS (`src/security/tls.c`); linked as `mbedtls`, `mbedcrypto`, `mbedx509` ([`src/security/CMakeLists.txt`](../../src/security/CMakeLists.txt)) |
| SDL2 | Any version found by `find_package`, `pkg-config` or `find_library` | [`port/CMakeLists.txt`](../../port/CMakeLists.txt) | Desktop window and input; the GUI target is skipped when SDL2 is absent |
| Emscripten | Not pinned | Toolchain supplied by the builder | Web target |
| EoS toolchain file (`*eos.cmake`) | Not pinned; not in this repository | Matched by name in [`CMakeLists.txt`](../../CMakeLists.txt) | EoS target |
| POSIX sockets, Winsock (`ws2_32`), `shell32`, `pthread`, `libm` | System | [`src/network/CMakeLists.txt`](../../src/network/CMakeLists.txt), [`src/browser/CMakeLists.txt`](../../src/browser/CMakeLists.txt), [`src/perf/CMakeLists.txt`](../../src/perf/CMakeLists.txt), [`tests/CMakeLists.txt`](../../tests/CMakeLists.txt) | Platform services |

Vendored code: none at `c20e17c`. [`extern/`](../../extern/) holds only `eb_version.h.in`, `lv_conf.h` and a stand-in `lvgl.h`; `extern/lvgl/` is absent, so the build fetches LVGL.

### Test, analysis and packaging tools

| Tool | Version or ref | Where it is pinned | Use |
| --- | --- | --- | --- |
| Clang with libFuzzer | Not pinned (runner image) | [`fuzz/CMakeLists.txt`](../../fuzz/CMakeLists.txt), [`.github/workflows/fuzz.yml`](../../.github/workflows/fuzz.yml) | Fuzz harnesses |
| Valgrind, cppcheck | Ubuntu 22.04 packages | `apt-get install` in [`.github/workflows/nightly.yml`](../../.github/workflows/nightly.yml) | Nightly analysis |
| Python 3 with pytest | Not pinned; no `requirements*.txt` in the repository | [`run_all_tests.py`](../../run_all_tests.py) | Python suites |
| Python 3.11 with Manim | `python-version: '3.11'`; Manim not pinned | [`.github/workflows/video-build.yml`](../../.github/workflows/video-build.yml), `release.yml` job `build-video`, [`promo/promo_scene.py`](../../promo/promo_scene.py) | Promo video |
| Inno Setup | Not pinned (`choco install innosetup` in `release.yml`) | `release.yml` job `build-windows`, [`installer/windows/ebrowser-setup.iss`](../../installer/windows/ebrowser-setup.iss) | Windows installer |
| Ubuntu 22.04 base image | Tag `ubuntu:22.04` | [`enterprise/docker/Dockerfile`](../../enterprise/docker/Dockerfile) (both stages) | Container image |
| Python 3.12 base image | Tag `python:3.12-slim` | Root [`Dockerfile`](../../Dockerfile) | Generic template; does not build the browser |
| Runners | `ubuntu-22.04`, `macos-15`, `windows-2022`, `ubuntu-latest`, `macos-latest`, `windows-latest` | Workflow `runs-on` keys under [`.github/workflows/`](../../.github/workflows/) | CI and release |

### GitHub Actions references

Counted with `rg -o "uses: [^ ]+" .github/workflows` at `c20e17c`. All references except the organisation reusable workflow are major-version tags.

| Action | Ref | Files |
| --- | --- | --- |
| `actions/checkout` | `v7` (26 uses), `v4` (3 uses, all in `ci.yml`) | most workflows |
| `actions/upload-artifact`, `actions/download-artifact` | `v4` | `release.yml`, `book-build.yml`, `fuzz.yml`, `perf-regression.yml`, `web-app.yml`, `video-build.yml` |
| `actions/setup-node` | `v4` (Node 20) | `web-app.yml` |
| `actions/setup-python` | `v5` (Python 3.11) | `release.yml`, `video-build.yml` |
| `actions/github-script` | `v7` | `auto-assign.yml`, `perf-regression.yml` |
| `actions/configure-pages`, `actions/upload-pages-artifact`, `actions/deploy-pages` | `v4`, `v3`, `v4` | `deploy-pages.yml` |
| `github/codeql-action` (`init`, `analyze`, `upload-sarif`) | `v3` | `codeql.yml`, `scorecard.yml` |
| `ossf/scorecard-action` | `v2.4.4` | `scorecard.yml` |
| `anchore/sbom-action` | `v0` | `release.yml` |
| `sigstore/cosign-installer` | `v3` | `release.yml` |
| `softprops/action-gh-release` | `v2` | `release.yml`, `book-build.yml`, `video-build.yml` |
| `docker/setup-buildx-action`, `docker/login-action`, `docker/build-push-action` | `v3`, `v3`, `v6` | `release.yml` |
| `embeddedos-org/.github/.github/workflows/linked-issue-policy.yml` | commit `9c70a2440f2cfca5551523fc0a18d7e77bf31ab3` | `linked-issue.yml` |

### JavaScript products (separate)

| Product | Key pins | Lock file |
| --- | --- | --- |
| Web app ([`web-app/package.json`](../../web-app/package.json)) | `react ^18.3.1`, `react-router-dom ^6.23.1`, `zustand ^4.5.2`, `dexie ^3.2.7`, `i18next ^23.11.5`, `axios ^1.7.2`, `crypto-js ^4.2.0`, `workbox-window ^7.1.0`; dev `vite ^5.2.13`, `typescript ^5.4.5`, `vitest ^1.6.0`, `eslint ^8.57.0` | [`web-app/package-lock.json`](../../web-app/package-lock.json) |
| Mobile app ([`mobile/package.json`](../../mobile/package.json)) | `expo ~51.0.0`, `react 18.2.0`, `react-native 0.74.1`, `react-native-webview ^13.8.6`, `expo-secure-store ~13.0.1` and other Expo modules | none in [`mobile/`](../../mobile/) |
| Extension ([`extension/manifest.json`](../../extension/manifest.json)) | No package manifest; plain JavaScript | not applicable |

## Organisation repositories consumed and consuming

| Direction | Repository | Relation | Evidence |
| --- | --- | --- | --- |
| Consumed | `.github` | Reusable `linked-issue-policy.yml`, pinned to commit `9c70a24` | [`.github/workflows/linked-issue.yml`](../../.github/workflows/linked-issue.yml) |
| Consumed | eos | None in code: no eos header or library is referenced; the EoS target relies on an external toolchain file | [`port/eos/main_eos.c`](../../port/eos/main_eos.c), [`platform/platform.c`](../../platform/platform.c) |
| Consumed | eSec | None in code: TLS, crypto, secret storage, permission records and a firewall module are implemented in this repository, while the capability register assigns these functions to eSec (register A05, C04, C10, G10, S2-34) | [`src/security/`](../../src/security/); capability register |
| Consuming | eApps | Carries an eBrowser build directory (`desktop-apps/ebrowser/CMakeLists.txt`) as a copy; organisation architecture records that eApps vendors plain copies of eDB, eBrowser and eOffice | architecture.md §2 eApps row; GitHub contents API on eApps, 2026-12-15 |
| Consuming | embeddedos-stack | Lists eBrowser in `ecosystem.json` and `build-matrix.json` | GitHub code search on embeddedos-stack, 2026-12-15 |

## Dependency diagram

Library link graph inside the repository ([`src/*/CMakeLists.txt`](../../src/), [`port/CMakeLists.txt`](../../port/CMakeLists.txt)) and its external dependencies:

```mermaid
flowchart LR
  subgraph exes["Targets"]
    exe["eBrowser (port/sdl2)"]
    eoslib["eBrowser_eos (port/eos)"]
    web["eBrowser_web (port/web)"]
  end
  exe --> browser["eBrowser_browser"]
  eoslib --> browser
  web --> browser
  browser --> engine["eBrowser_engine"]
  browser --> render["eBrowser_render"]
  browser --> network["eBrowser_network"]
  browser --> input["eBrowser_input"]
  browser --> platform["eBrowser_platform"]
  browser --> ui["eb_ui"]
  browser --> security["eBrowser_security"]
  browser --> privacy["eb_privacy"]
  render --> engine
  network --> security
  ui --> telemetry["eBrowser_telemetry"]
  security --> mbedtls["mbedTLS v3.6.0 (FetchContent tag)"]
  render --> lvgl["LVGL release/v9.2 (FetchContent branch)"]
  browser --> lvgl
  exe --> sdl2["SDL2 (system)"]
  network --> os["POSIX sockets or Winsock"]
  gh["embeddedos-org/.github reusable workflow (SHA pin)"] -.-> exes
  eapps["eApps (copy of build files)"] -.->|"target: pinned ref (EI21)"| exes
  stack["embeddedos-stack (inventory)"] -.-> exes
```

Organisation relations (dotted edges are design relations, not code):

```mermaid
flowchart TB
  ebrowser["eBrowser (optional L9 application)"]
  stack["embeddedos-stack: composer, locks (ADR-203)"] -.->|"lists; target: component lock with EC07 manifest"| ebrowser
  eapps["eApps: application catalog (L10)"] -.->|"vendored copy today; target: pinned ref (EI21), package lifecycle (EI32)"| ebrowser
  ebrowser -.->|"design silent: eos/net and HAL use"| eos["eos"]
  ebrowser -.->|"target: identity delegated (ADR-207 decision 8)"| esec["eSec"]
  ebrowser -.->|"no contract yet"| apid["eos-apid operator API (owner TBD)"]
  gh[".github: allowlisted workflows, guard (EI18)"] -.-> ebrowser
```

## Licence notes

- eBrowser is MIT ([`LICENSE`](../../LICENSE), [`NOTICE`](../../NOTICE)); the committed SBOM records MIT for the application ([`sbom/ebrowser-2.0.2.cdx.json`](../../sbom/ebrowser-2.0.2.cdx.json)).
- [`docs/manifest.json`](../../docs/manifest.json) carries `"license": "Apache-2.0"` for the organisation manifest it copies; it is not a licence statement for this repository, but it is a second licence string in the tree (EI35 tracks licence and version metadata disagreement across repositories).
- Third-party licences are not recorded in this repository. Upstream, LVGL is MIT, mbedTLS 3.6 is Apache-2.0 or GPL-2.0-or-later, and SDL2 is zlib; these are upstream statements and are not verified against the fetched sources here.
- The JavaScript products bring their own npm dependency trees; no licence inventory for them is committed.

## Current state

- Both fetched C dependencies are resolved at configure time over the network, unless LVGL is vendored under `extern/lvgl/`, which is absent at `c20e17c`.
- The committed SBOM lists LVGL 9.2 and SDL2 2.x as third-party components and does not list mbedTLS ([`sbom/ebrowser-2.0.2.cdx.json`](../../sbom/ebrowser-2.0.2.cdx.json)). The release SBOMs are generated separately by `anchore/sbom-action` ([`.github/workflows/release.yml`](../../.github/workflows/release.yml)).
- The version header is generated from `PROJECT_VERSION` ([`extern/eb_version.h.in`](../../extern/eb_version.h.in)); `CMakeLists.txt` says 2.0.2, [`CITATION.cff`](../../CITATION.cff) says 3.0.0, [`CHANGELOG.md`](../../CHANGELOG.md) lists 3.0.1, and the JavaScript products, Helm chart and extension say 2.0.0.
- No organisation runtime repository is consumed in code.

## Target state (v10.2.1)

- Component releases are composed by embeddedos-stack through locks with pinned commits and digests (ADR-203; end-to-end stage 6). The organisation layout rule is: do not copy vendor code into every repository; the stack lock stores immutable source and artifact references (architecture.md §14).
- Dependency resolution uses exact revisions and licence metadata without floating branch dependencies (register F09).
- eApps replaces its vendored eBrowser copy with a pinned ref carrying digest, signature and compatibility fields (EI21).
- Release SBOMs come from the reusable SBOM workflow (end-to-end stage 7) and cover the target-specific component inventory (register F05).
- The design states whether an optional L9 application uses eSec providers for TLS, crypto, secrets and permissions, as the register assigns them (Gaps).

## Gaps

| Gap | Evidence | Tracked by |
| --- | --- | --- |
| LVGL is fetched by branch name, and both fetched dependencies are refs rather than immutable commits with digests | `FetchContent_Declare` blocks in [`CMakeLists.txt`](../../CMakeLists.txt); ADR-203; architecture.md §14; register F09 | [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |
| Committed SBOM omits mbedTLS, which the default build fetches and links | [`sbom/ebrowser-2.0.2.cdx.json`](../../sbom/ebrowser-2.0.2.cdx.json); `eBrowser_USE_MBEDTLS` default `ON` in [`CMakeLists.txt`](../../CMakeLists.txt) | [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |
| eApps carries a copy of eBrowser build files instead of a pinned ref | architecture.md §2 eApps row; eApps `desktop-apps/ebrowser/CMakeLists.txt` | EI21 |
| eBrowser's relation to `eos` is undefined: no eos interface is consumed, and the design does not say whether an L9 browser on an EoS target uses `eos/net` and the eos HAL | [`port/eos/main_eos.c`](../../port/eos/main_eos.c); [`src/network/http.c`](../../src/network/http.c); ADR-207 decision 3 | [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |
| The capability register assigns TLS (A05), secrets (C04), crypto provider (C10), application sandboxing and permissions (G10), firewall (S2-34) and DNS (A03) to eSec or `eos/net`; eBrowser implements its own modules for each, and the design does not say whether an optional application may keep local providers (ADR-207 decision 8 covers identity only) | [`src/security/`](../../src/security/), [`src/security/firewall/`](../../src/security/firewall/), [`src/security/dns/`](../../src/security/dns/); capability register rows A03, A05, C04, C10, G10, S2-34 | tracked in [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |
| Mobile app has no committed lock file | [`mobile/`](../../mobile/) contains `app.json`, `eas.json`, `package.json`, `src/` only | [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |

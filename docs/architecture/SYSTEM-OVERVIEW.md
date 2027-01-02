# eBrowser: System overview

- Status: Proposed
- Last verified against: master at c20e17c
- Organisation design: EoS v10.2.1 (`.github/docs/ecosystem/`)

## Purpose and scope

eBrowser is a small web browser written in C11 for constrained devices and desktops ([`README.md`](../../README.md), [`CMakeLists.txt`](../../CMakeLists.txt) sets `CMAKE_C_STANDARD 11`). It has its own HTML, CSS, DOM, layout and SVG code (`src/engine/`), fetches pages over HTTP/1.1 with optional TLS through mbedTLS (`src/network/http.c`, `src/security/tls.c`), and draws its user interface with LVGL (`src/browser/browser.c`, `src/render/render.c`).

In the organisation design it is the **optional operator browser at L9** (adoption map; architecture.md §1.2 L9 row). Its target responsibility is an "isolated browser experience"; isolation is a requirement and is not implemented (architecture.md §2 ownership table, ADR-207, EI24). The design names eBrowser in end-to-end stage 10 only; the component catalog does not name it as the home of any cluster, it owns no capability register entry, it appears in none of the ecosystem diagrams, and its runtime host has no trust zone yet (EI30). The README traceability table lists each of these.

## Out of scope

- Full web-platform compatibility. The README states the engine renders a limited subset of HTML and CSS.
- Script execution. [`src/engine/js_engine.c`](../../src/engine/js_engine.c) is a stub (timers and a `console.log` handler); the README says there is no script interpreter.
- GPU drawing. [`src/engine/gpu_renderer.c`](../../src/engine/gpu_renderer.c) reports no GPU.
- Any trusted device, actuator or maintenance path. The organisation architecture lists "trusted device or maintenance path" as a non-responsibility of eBrowser, and ADR-207 forbids a direct route from applications to a HAL or actuator.
- The JavaScript subprojects. [`web-app/`](../../web-app/), [`mobile/`](../../mobile/) and [`extension/`](../../extension/) are separate products that do not use the C engine (README "Repository layout"). This set describes them only as neighbours.

## Context diagram

```mermaid
flowchart TB
  user["Operator or desktop user"] --> shell["eBrowser shell (src/browser)"]
  shell --> engine["Engine: HTML, CSS, DOM, layout (src/engine)"]
  shell --> net["HTTP/1.1 client (src/network)"]
  net --> tls["TLS via mbedTLS (src/security/tls.c)"]
  tls --> web["Web servers (outside the ecosystem)"]
  net --> web
  shell --> lvgl["LVGL (FetchContent or extern/lvgl)"]
  lvgl --> sdl["SDL2 desktop window"]
  lvgl --> eoshost["EoS host integration (port/eos, toolchain external)"]
  lvgl --> wasm["Emscripten canvas (port/web)"]
  shell -->|"fallback: open URL"| sysbrowser["System default browser (port/sdl2/platform_open_url.c)"]
  eapps["eApps (copy of eBrowser build files)"] -.-> shell
  stack["embeddedos-stack (lists eBrowser)"] -.-> shell
  apid["Gateway operator API apid (owner TBD)"] -.->|"no contract yet"| shell
```

Dotted edges are relations recorded in organisation documents, not code in this repository.

## Deployment or build targets

| Target | How it is selected | Output | Source |
| --- | --- | --- | --- |
| SDL2 desktop (default) | No EoS toolchain and not Emscripten | `eBrowser` executable, built only when SDL2 is found | [`port/CMakeLists.txt`](../../port/CMakeLists.txt), [`port/sdl2/main_sdl2.c`](../../port/sdl2/main_sdl2.c) |
| EoS | A toolchain file whose name ends in `eos.cmake` | `eBrowser_eos` static library exporting `eBrowser_eos_main`, `eBrowser_eos_tick`, `eBrowser_eos_deinit` | [`CMakeLists.txt`](../../CMakeLists.txt), [`port/eos/main_eos.c`](../../port/eos/main_eos.c) |
| Web | `EMSCRIPTEN` set by the toolchain | `eBrowser_web` executable | [`port/web/main_web.c`](../../port/web/main_web.c) |
| Desktop packages | Tag push `v*` | `.deb`, AppImage, Windows installer, macOS DMG | [`.github/workflows/release.yml`](../../.github/workflows/release.yml) |
| Container image | After a release | `ghcr.io/<owner>/ebrowser` from `enterprise/docker/Dockerfile` | [`.github/workflows/release.yml`](../../.github/workflows/release.yml), [`enterprise/docker/Dockerfile`](../../enterprise/docker/Dockerfile) |
| Compose and Kubernetes | Manual | Service `ebrowser` on port 8080; Helm chart `ebrowser` 2.0.0 | [`enterprise/docker/docker-compose.yml`](../../enterprise/docker/docker-compose.yml), [`enterprise/helm/Chart.yaml`](../../enterprise/helm/Chart.yaml) |
| Libraries only | `eBrowser_BUILD_STANDALONE=OFF` (every `ci.yml` job) | Static libraries and test binaries, no executable | [`.github/workflows/ci.yml`](../../.github/workflows/ci.yml) |
| Web app, mobile app, extension | `web-app.yml` (web app and extension zip); no workflow for mobile | Vite bundle, `ebrowser-extension-v2.zip` | [`.github/workflows/web-app.yml`](../../.github/workflows/web-app.yml) |

The EoS toolchain file is not in this repository (README "Quick start"). The root [`Dockerfile`](../../Dockerfile) is a generic Python service template that does not build the browser (README "Repository layout").

## Current state

- **Code size.** About 9,200 lines of C across `src/`, `platform/` and `port/` (`wc -l` at `c20e17c`). The largest file is [`src/browser/browser.c`](../../src/browser/browser.c) (1,367 lines).
- **Build.** CMake 3.16 or newer; fifteen feature options, all `ON` except `eBrowser_BUILD_JS` ([`CMakeLists.txt`](../../CMakeLists.txt)); `eBrowser_BUILD_FUZZ` is declared later in the same file and defaults to `OFF`.
- **Tests.** 25 CTest tests registered in [`tests/CMakeLists.txt`](../../tests/CMakeLists.txt). The `ci.yml` job "Native C tests" runs them on Ubuntu 22.04 and macOS 15 ([`.github/workflows/ci.yml`](../../.github/workflows/ci.yml)); the run on `c20e17c` (run 49240293136) concluded success according to `gh run list`.
- **Ports.** Only the SDL2 port has a working network backend. In the EoS and Web builds, the socket functions in [`src/network/http.c`](../../src/network/http.c) return an invalid socket, and [`platform/platform.c`](../../platform/platform.c) marks the EoS branch "EoS platform stubs". No workflow builds the EoS or Web target (`rg emscripten|emcmake|eos.cmake .github/workflows` finds nothing).
- **Isolation.** The README states that the sandbox, firewall, anti-fingerprinting and DNS modules are experimental and must not be relied on as a security boundary ([`README.md`](../../README.md) "Status").
- **Version.** `CMakeLists.txt` says 2.0.2, [`CITATION.cff`](../../CITATION.cff) says 3.0.0, [`CHANGELOG.md`](../../CHANGELOG.md) lists 3.0.1; the README records the disagreement.

## Target state (v10.2.1)

- eBrowser is an **optional** L9 component. It enters an operator profile only after EI24's isolation tests pass and after EI15 security clearance (EI24 acceptance criteria; ADR-207 decision 9).
- As an application and parser, it is expected to run in trust zone **Z3** (glossary: "Z3 model workers, apps, agents and parsers"), with isolated identity, budget and allowed data (architecture.md §5.3); the placement of the eBrowser runtime host is open under EI30. Isolation claims require MPU, MMU, IOMMU, ACL or equivalent enforcement plus tests (ADR-207 decision 10).
- Isolation is documented as a requirement until implemented; README and security documents make no isolation claim beyond what is linked and tested (EI24).
- The JavaScript web-app, mobile and extension subprojects are split out or documented as separate products (EI24).
- Identity is delegated to eSec; eBrowser has no repository-local identity authority in a profile (ADR-207 decision 8 and ratification row).

## Gaps

| Gap | Evidence | Tracked by |
| --- | --- | --- |
| Isolation is a design requirement and is not implemented; no isolation boundary is verified by tests on any platform | README "Status" table; ADR-207 context; architecture.md §2 eBrowser row | EI24, [eBrowser#123](https://github.com/embeddedos-org/eBrowser/issues/123) |
| JavaScript web-app, mobile and extension products share the repository with the C browser | [`web-app/package.json`](../../web-app/package.json), [`mobile/package.json`](../../mobile/package.json), [`extension/manifest.json`](../../extension/manifest.json), [`.github/workflows/web-app.yml`](../../.github/workflows/web-app.yml) | EI24, [eBrowser#123](https://github.com/embeddedos-org/eBrowser/issues/123) |
| The design does not say which runtime hosts the L9 browser (native eos device or Linux gateway), and the EoS port has no network or platform services: socket calls return an invalid socket and the platform layer is stubbed, while ADR-207 places the socket API in `eos/net` | [`src/network/http.c`](../../src/network/http.c) EoS/Web branches; [`platform/platform.c`](../../platform/platform.c); ADR-207 decisions 3 and 6; end-to-end stage 9 lists no browser on Device D or Gateway G | [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |
| Platform guide says the EoS port "Uses EoS HAL", which the port code does not show | [`docs/platform-guide.md`](../../docs/platform-guide.md) table; [`port/eos/main_eos.c`](../../port/eos/main_eos.c) includes only LVGL and `eBrowser/browser.h` | [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |
| eBrowser is placed by the design only as a name in architecture.md §1.2 (L9) and end-to-end stage 10: the component catalog's Operator UX cluster and register entry V1037 name "gateway UI/eApps" as home, no register entry names eBrowser, and no ecosystem diagram (00 to 09, baseline 01 to 08) has an eBrowser or L9 client node | `baseline/component-catalog.md` Operator UX row; `baseline/capability-register.md` V1037; `diagrams/06-runtime.mmd`; architecture.md §1.2 | tracked in [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |
| No trust zone is assigned to the eBrowser runtime host | end-to-end flow "Where the flow breaks today" item 28 | EI30, [.github#62](https://github.com/embeddedos-org/.github/issues/62) |

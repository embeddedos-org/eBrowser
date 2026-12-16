# eBrowser: Execution flow

- Status: Proposed
- Last verified against: master at c20e17c
- Organisation design: EoS v10.2.1 (`.github/docs/ecosystem/`)

## Entry points

| Entry point | Kind | Behaviour | Source |
| --- | --- | --- | --- |
| `main` in the `eBrowser` executable | Desktop process | Reads `EBROWSER_WIDTH`, `EBROWSER_HEIGHT` and `EBROWSER_DARK`; initialises SDL2 and LVGL; calls `eb_browser_init`; navigates to `argv[1]` if given, otherwise the home page; runs an event loop that polls SDL events, routes shortcuts through `handle_browser_shortcut`, calls `lv_timer_handler` and sleeps 5 ms; exits on window close or `quit_requested` | [`port/sdl2/main_sdl2.c`](../../port/sdl2/main_sdl2.c) |
| `eBrowser_eos_main`, `eBrowser_eos_tick`, `eBrowser_eos_deinit` | Library calls for an EoS host | Initialise LVGL and the browser on the active screen and open the home page; the host calls `tick` from its loop; `deinit` tears down | [`port/eos/main_eos.c`](../../port/eos/main_eos.c) |
| `main` in `eBrowser_web` | Emscripten program | Initialises LVGL and the browser, then hands `lv_timer_handler` to `emscripten_set_main_loop` | [`port/web/main_web.c`](../../port/web/main_web.c) |
| `eb_browser_*` functions | Library calls | Navigation, tabs and UI toggles for any embedder | [`include/ebrowser/browser.h`](../../include/ebrowser/browser.h) |
| `setup.sh`, `setup_macos.sh`, `setup.bat` | Developer scripts | Install missing tools, configure and build | [`setup.sh`](../../setup.sh), [`setup_macos.sh`](../../setup_macos.sh), [`setup.bat`](../../setup.bat) |
| `run_all_tests.py` | Developer script | `pytest tests/unit tests/functional tests/performance tests/simulation -v` | [`run_all_tests.py`](../../run_all_tests.py) |
| `sbom/check_sbom.py` | CI script | SBOM version drift check | [`sbom/check_sbom.py`](../../sbom/check_sbom.py) |
| Container entry | Image built from `enterprise/docker/Dockerfile` | Runtime stage under `/opt/ebrowser` with the browser binary, `benchmark`, `load_test` and eight test binaries | [`enterprise/docker/Dockerfile`](../../enterprise/docker/Dockerfile) |
| `npm run dev`, `npm run build`, `npm test` | Web app scripts | Vite dev server, `tsc && vite build`, `vitest run --coverage` | [`web-app/package.json`](../../web-app/package.json) |

## Main sequence

Desktop start-up and one navigation:

```mermaid
sequenceDiagram
  participant U as User
  participant M as main (port/sdl2)
  participant B as eb_browser (src/browser)
  participant N as eb_http_get (src/network)
  participant T as eb_tls (src/security)
  participant E as Engine (src/engine)
  participant R as eb_render (src/render)
  M->>M: SDL_Init, lv_init, flush and input callbacks
  M->>B: eb_browser_init(root screen)
  B->>B: eb_bm_init, eb_dl_init, eb_dt_init, eb_reader_init, eb_theme_init, eb_priv_init, eb_settings_init, eb_bm_load
  M->>B: eb_browser_navigate(argv[1] or about:home)
  U->>B: Enter text in omnibox
  B->>B: eb_omnibox_normalize, eb_priv_set_mode
  B->>N: eb_http_get(url)
  opt https URL
    N->>T: eb_tls_init, eb_tls_set_hostname, eb_tls_handshake
  end
  N-->>B: 0 and eb_http_response_t, or -1
  alt HTML response
    B->>E: eb_html_parse, eb_css_parse, eb_layout_build, eb_layout_compute
    B->>R: eb_render_init, eb_render_clear, eb_render_paint
  else non-HTML or error
    B->>B: show_engine_fallback_page
  end
  loop every frame
    M->>M: SDL_PollEvent, lv_timer_handler, SDL_Delay(5)
  end
```

Embedded host on an EoS target (the host loop is outside this repository):

```mermaid
sequenceDiagram
  participant H as EoS host (not in this repository)
  participant P as port/eos
  participant B as eb_browser
  H->>P: eBrowser_eos_main()
  P->>P: lv_init, lv_screen_active
  P->>B: eb_browser_init, eb_browser_home
  loop host main loop
    H->>P: eBrowser_eos_tick()
    P->>P: lv_timer_handler
  end
  H->>P: eBrowser_eos_deinit()
  P->>B: eb_browser_deinit
```

On the EoS target the socket helpers return `EB_INVALID_SOCKET` and the platform tick returns 0 ([`src/network/http.c`](../../src/network/http.c), [`platform/platform.c`](../../platform/platform.c)), so any non-internal navigation reaches the fallback page.

## Build, test and release flow

Workflows present at `c20e17c` ([`.github/workflows/`](../../.github/workflows/)):

| Workflow | Trigger | Jobs and commands | On the organisation allowlist |
| --- | --- | --- | --- |
| [`ci.yml`](../../.github/workflows/ci.yml) | Push and pull request to `master`, `main`, `develop`; tags `v*` | `test` (Ubuntu 22.04) and `test-macos` (macOS 15): `cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON -DeBrowser_USE_MBEDTLS=ON -DeBrowser_BUILD_STANDALONE=OFF`, build, `ctest --test-dir build -C Debug --output-on-failure --no-tests=error`; `build` matrix (Ubuntu 22.04, macOS 15, Windows 2022): Release configure with `BUILD_TESTING=OFF` and `eBrowser_BUILD_STANDALONE=OFF` | Yes |
| [`codeql.yml`](../../.github/workflows/codeql.yml) | Push, pull request, weekly | `analyze`: installs `libsdl2-dev`, CodeQL init, `cmake -B build`, `cmake --build build`, analyze | Yes |
| [`scorecard.yml`](../../.github/workflows/scorecard.yml) | Weekly, push | `analysis`: OpenSSF Scorecard, SARIF upload | Yes |
| [`release.yml`](../../.github/workflows/release.yml) | Tag `v*` | `build-linux` (configure, build, eight named CTest tests, `.deb`, AppImage), `build-windows` (Inno Setup installer), `build-macos-arm64` (DMG), `build-pdf`, `build-video`, `create-release` (`sha256sum`, two SBOMs, `cosign sign-blob`, optional GPG, GitHub release), `docker-release` (`ghcr.io`) | Yes |
| [`nightly.yml`](../../.github/workflows/nightly.yml) | Daily schedule, dispatch | `nightly-full`: SBOM drift check, debug and release builds, CTest on both, Valgrind, cppcheck, benchmark, load test | No |
| [`weekly.yml`](../../.github/workflows/weekly.yml) | Weekly schedule, dispatch | `full-build` matrix: Release build and `ctest ... \|\| true`; `report` | No |
| [`fuzz.yml`](../../.github/workflows/fuzz.yml) | Weekly schedule, dispatch | `fuzz` matrix over five harnesses: Clang configure, build target, run for `duration` seconds (default 60), upload crashes and corpus | No |
| [`perf-regression.yml`](../../.github/workflows/perf-regression.yml) | Push and pull request on `src/**`, `include/**`; dispatch | `perf-regression`: Release build, `./perf_regression`, upload data, pull-request comment, fail on regression | No |
| [`release-smoke-test.yml`](../../.github/workflows/release-smoke-test.yml) | Release published, dispatch | `test-windows`, `test-macos`, `test-linux-deb`, `test-linux-appimage`, `summary`: download published packages, install and launch under `timeout` | No |
| [`web-app.yml`](../../.github/workflows/web-app.yml) | Push and pull request on `web-app/**` | `quality` (`npm ci --legacy-peer-deps`, `npx tsc --noEmit`, lint), `build` (`npm run build`), `test` (`npm test --if-present`), `extension` (zip `extension/`) | No |
| [`book-build.yml`](../../.github/workflows/book-build.yml) | Push and pull request on `docs/book/**`, tags, release, dispatch | `validate`, `build-pdf`, `attach-to-release`, `dev-release`, `summary` | No |
| [`video-build.yml`](../../.github/workflows/video-build.yml) | Push on `promo/**`, release, dispatch | `render-video` (Python 3.11, Manim, release upload) | No |
| [`deploy-pages.yml`](../../.github/workflows/deploy-pages.yml) | Push on `docs/site/**`, dispatch | `deploy`: GitHub Pages | No |
| [`auto-assign.yml`](../../.github/workflows/auto-assign.yml) | Pull request opened | `assign` (github-script) | No |
| [`linked-issue.yml`](../../.github/workflows/linked-issue.yml) | Pull request | `policy`: calls the `.github` reusable linked-issue policy | No |
| [`sync-release-branch.yml`](../../.github/workflows/sync-release-branch.yml) | Tags `vX.Y.Z` and `vX.Y.Z-rc.N` | `sync`: force-push the tagged commit to the release branch | No |

The organisation allowlist is `ci.yml`, `pr-policy.yml`, `codeql.yml`, `scorecard.yml`, `scheduled.yml`, `release.yml` and `docs.yml` (architecture.md §6.1, "CI rules for releases").

```mermaid
flowchart LR
  pr["Pull request"] --> ci["ci.yml: CTest Linux and macOS, library build matrix"]
  pr --> codeql["codeql.yml: full build incl. SDL2 exe"]
  push["Push to master"] --> ci
  tag["Tag v*"] --> rel["release.yml"]
  rel --> pkgs["deb, AppImage, exe, dmg"]
  pkgs --> sums["SHA256SUMS, SBOMs, cosign bundles"]
  sums --> ghrel["GitHub release"]
  ghrel --> docker["ghcr.io image"]
  ghrel --> smoke["release-smoke-test.yml"]
  sched["Schedules"] --> other["nightly, weekly, fuzz, scorecard"]
```

Every `ci.yml` job sets `eBrowser_BUILD_STANDALONE=OFF`, so the pull-request test jobs build the libraries and tests but not the `eBrowser` executable that `release.yml` packages. Among the pull-request workflows only `codeql.yml` (default options, `libsdl2-dev` installed) compiles the Linux executable, and only for analysis: no pull-request job runs it, and no pull-request job builds the Windows executable that `release.yml` job `build-windows` packages. `perf-regression.yml` (push and pull request on `src/**` and `include/**`) also sets `eBrowser_BUILD_STANDALONE=OFF`, `eBrowser_BUILD_BROWSER=OFF` and `eBrowser_BUILD_RENDER=OFF`.

## Place in the end-to-end flow

| Stage | eBrowser involvement |
| --- | --- |
| Stage 4: Native build (EP4) | CMake build of the C browser for SDL2; EoS and Web builds are not exercised in CI. Generic web and mobile builds (`web-app/`, `mobile/`) are the documented exception to ebuild adapters (stage 4 "Do not") |
| Stage 5: Verification (EP5) | 25 CTest tests in `ci.yml`; fuzzing in `fuzz.yml`; no EoSim or HIL use; no EC06 receipt |
| Stage 6: Composition | Listed by embeddedos-stack; not part of any profile or recipe |
| Stage 7: Release (EP6) | Own `release.yml` with checksums, SBOMs and cosign signatures; no EC07 manifest; recent runs failed (EI27) |
| Stage 9: Deploy | Not placed: the stage names no browser on Device D or Gateway G, and EI30 places the eBrowser runtime host |
| Stage 10: Operate | Named as an optional application (with eApps and eOffice) |
| Stage 11: Update and recovery | No application update path in the design (EI32) |
| Stage 12: Feedback and change | Issues in this repository and the adoption issue [eBrowser#122](https://github.com/embeddedos-org/eBrowser/issues/122) |

### Ecosystem diagrams 05, 07 and 08

| Diagram | Node eBrowser maps to | Status |
| --- | --- | --- |
| `diagrams/05-build-dag.mmd` | `ENV` "Pinned host, tools and SDK" (the CMake build with fetched LVGL and mbedTLS), `VERIFY` "Declared test suites + artifact manifests", `REL` "Release candidate + SBOM + provenance", `APPROVE` "Independent review and signature" | Partial: tools and dependencies are not pinned to digests; test suites are declared in CTest but no artifact manifest exists; release candidate has SBOMs and no provenance; review and signature are not separate roles |
| `diagrams/07-update-feedback.mmd` | `TEST` "Build, affected tests and evidence in allowlisted workflows" and `APPROVE` "Approving review + release signature"; the device-side nodes (`STAGE`, `COMP`, `TRIAL`) do not apply until an application package lifecycle exists (EI32) | Partial: twelve workflow files are outside the allowlist ([eBrowser#120](https://github.com/embeddedos-org/eBrowser/issues/120), EI18) |
| `diagrams/08-qualification-lanes.mmd` | `E5` "G9: profile expansion" (EI24 is a G9 item) and `E0` "G0: inventory, contracts, ownership, security track EI15, claims EI16" | Not started: no G0 or G9 evidence for eBrowser |

```mermaid
flowchart LR
  subgraph dag["Diagram 05 build DAG (eBrowser view)"]
    env["ENV: CMake, LVGL release/v9.2, mbedTLS v3.6.0"] --> verify["VERIFY: 25 CTest tests, fuzz"]
    verify --> relc["REL: packages, SHA256SUMS, SBOMs"]
    relc --> approve["APPROVE: cosign in release.yml (no separate signer role)"]
  end
  subgraph lanes["Diagram 08 lanes"]
    g0["E0: G0 claims (EI16), security track (EI15)"] --> g9["E5: G9 profile expansion (EI24)"]
  end
  approve -.->|"target: EC07 manifest (EI27)"| stack["embeddedos-stack lock"]
  verify -.->|"target: typed receipts (ADR-208)"| g0
```

## Current state

- CI on `master` runs the 25 CTest tests on Linux and macOS ([`.github/workflows/ci.yml`](../../.github/workflows/ci.yml)); `gh run list` shows the run for `c20e17c` (run 49240293136) concluded success.
- The release workflow runs a subset of eight CTest tests before packaging (`ctest -R "test_memory_safety|test_sandbox|..."` in [`.github/workflows/release.yml`](../../.github/workflows/release.yml)).
- The three most recent `release.yml` runs listed by `gh run list` (tags v1.9.0, v1.5.0 and v1.4.0, May 2026) concluded failure. `gh release list` shows v1.9.0 as the latest GitHub release, while `git tag` lists tags up to v3.0.1.
- No job checks that the tag equals the project version; the README records that `CMakeLists.txt`, `CITATION.cff` and `CHANGELOG.md` disagree.
- Neither the EoS target nor the Web target is built by any workflow, and `ci.yml` does not link the SDL2 executable.
- `ci.yml` does not call the organisation workflow guard or approval gate.

## Target state (v10.2.1)

- All lanes live in the allowlisted files under the `.github` reusable workflow guard, and pull-request CI runs after an approving review (architecture.md §6.1, "CI rules for releases"; EI18).
- Each lane produces typed evidence for the exact artifact it covers (ADR-208); the artifact that is released is the artifact that pull-request CI built and tested.
- `release.yml` has one tag-triggered path, a tag-equals-version check, a dry run, publishing only from a green run, checksums, SBOM through the reusable SBOM workflow, provenance and an EC07 component manifest; signing happens only on tag push (end-to-end stage 7; ADR-205; EI27).
- No release is titled "Production Ready" without evidence for that maturity level (end-to-end stage 7 "Do not"; EI16).
- Isolation tests run on each supported platform before eBrowser enters an operator profile (EI24, gate G9).

## Gaps

| Gap | Evidence | Tracked by |
| --- | --- | --- |
| Twelve workflow files are outside the allowlist, and `ci.yml` has no workflow guard or approval gate | [`.github/workflows/`](../../.github/workflows/) listing; [`.github/workflows/ci.yml`](../../.github/workflows/ci.yml) | [eBrowser#120](https://github.com/embeddedos-org/eBrowser/issues/120), EI18 |
| Release path has no tag-equals-version check, recent release runs failed, and tags after v1.9.0 have no GitHub release | [`.github/workflows/release.yml`](../../.github/workflows/release.yml); `gh run list --workflow release.yml`; `gh release list`; versions in [`CMakeLists.txt`](../../CMakeLists.txt), [`CITATION.cff`](../../CITATION.cff), [`CHANGELOG.md`](../../CHANGELOG.md) | [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124), EI27 |
| A GitHub release is titled "Production Ready" | `gh release list -R embeddedos-org/eBrowser`: "eBrowser v1.4.0 — Production Ready" | EI16 |
| EoS and Web targets are not built in CI; the EoS toolchain file named in the platform guide is not in the repository; `eb_platform_open_url_in_system_browser`, called by the shell, is defined only in the SDL2 port, so whether the other targets link is not verified | `rg "emscripten\|emcmake\|eos.cmake" .github/workflows` finds nothing; [`docs/platform-guide.md`](../../docs/platform-guide.md) `cmake/eos.cmake`; [`port/sdl2/platform_open_url.c`](../../port/sdl2/platform_open_url.c); [`src/browser/browser.c`](../../src/browser/browser.c) | [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |
| No pull-request test job builds or runs the shipped executable: all `ci.yml` jobs set `eBrowser_BUILD_STANDALONE=OFF`; only `codeql.yml` compiles the Linux executable for analysis, and the Windows executable is first built in `release.yml` | [`.github/workflows/ci.yml`](../../.github/workflows/ci.yml) configure steps; [`port/CMakeLists.txt`](../../port/CMakeLists.txt); [`.github/workflows/codeql.yml`](../../.github/workflows/codeql.yml); ADR-208 | tracked in [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |

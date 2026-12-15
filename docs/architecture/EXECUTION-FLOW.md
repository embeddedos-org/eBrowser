# eBrowser: Execution flow

- Status: Proposed
- Last verified against: master at c20e17c
- Organisation design: EoS v10.2.1 (`.github/docs/ecosystem/`)

## Entry points

| Entry point | Kind | Behaviour | Source |
| --- | --- | --- | --- |
| `main` in the `eBrowser` executable | Desktop process | Reads `EBROWSER_WIDTH`, `EBROWSER_HEIGHT` and `EBROWSER_DARK`; initialises SDL2 and LVGL; calls `eb_browser_init`; navigates to `argv[1]` if given, otherwise the home page; runs an event loop that polls SDL events, calls `lv_timer_handler` and sleeps 5 ms; exits on window close or `quit_requested` | [`port/sdl2/main_sdl2.c`](../../port/sdl2/main_sdl2.c) |
| `eBrowser_eos_main`, `eBrowser_eos_tick`, `eBrowser_eos_deinit` | Library calls for an EoS host | Initialise LVGL and the browser on the active screen and open the home page; the host calls `tick` from its loop; `deinit` tears down | [`port/eos/main_eos.c`](../../port/eos/main_eos.c) |
| `main` in `eBrowser_web` | Emscripten program | Initialises LVGL and the browser, then hands `lv_timer_handler` to `emscripten_set_main_loop` | [`port/web/main_web.c`](../../port/web/main_web.c) |
| `eb_browser_*` functions | Library calls | Navigation, tabs and UI toggles for any embedder | [`include/ebrowser/browser.h`](../../include/ebrowser/browser.h) |
| `setup.sh`, `setup_macos.sh`, `setup.bat` | Developer scripts | Install missing tools, configure and build | [`setup.sh`](../../setup.sh), [`setup_macos.sh`](../../setup_macos.sh), [`setup.bat`](../../setup.bat) |

## Main sequence

Desktop start-up and one navigation:

```mermaid
sequenceDiagram
  participant U as User
  participant M as main (port/sdl2)
  participant B as eb_browser (src/browser)
  participant N as eb_http_get (src/network)
  participant E as Engine (src/engine)
  participant R as eb_render (src/render)
  M->>M: SDL_Init, lv_init
  M->>B: eb_browser_init(root screen)
  M->>B: eb_browser_navigate(argv[1] or about:home)
  U->>B: Enter text in omnibox
  B->>B: eb_omnibox_normalize, eb_priv_set_mode
  B->>N: eb_http_get(url)
  N-->>B: 0 and eb_http_response_t, or -1
  alt HTML response
    B->>E: eb_html_parse, eb_css_parse, eb_layout_build, eb_layout_compute
    B->>R: eb_render_paint(root box)
  else non-HTML or error
    B->>B: show_engine_fallback_page
  end
  loop every frame
    M->>M: SDL_PollEvent, lv_timer_handler, SDL_Delay(5)
  end
```

## Build, test and release flow

Workflows present at `c20e17c` ([`.github/workflows/`](../../.github/workflows/)):

| Workflow | Trigger | What it runs | On the organisation allowlist |
| --- | --- | --- | --- |
| [`ci.yml`](../../.github/workflows/ci.yml) | Push and pull request to `master`, `main`, `develop`; tags `v*` | CTest on Ubuntu 22.04 and macOS 15 with mbedTLS and without the GUI; release build without tests on Ubuntu, macOS and Windows | Yes |
| [`codeql.yml`](../../.github/workflows/codeql.yml) | Push, pull request, weekly | CodeQL analysis of a full CMake build | Yes |
| [`scorecard.yml`](../../.github/workflows/scorecard.yml) | Weekly, push | OpenSSF Scorecard upload | Yes |
| [`release.yml`](../../.github/workflows/release.yml) | Tag `v*` | Linux `.deb` and AppImage, Windows installer, macOS DMG, PDF guide, promo video; checksums, SBOMs, cosign signing; GitHub release; container image | Yes |
| [`nightly.yml`](../../.github/workflows/nightly.yml) | Daily schedule, dispatch | SBOM drift check, debug and release builds with CTest, benchmarks | No |
| [`weekly.yml`](../../.github/workflows/weekly.yml) | Weekly schedule | Release build and CTest | No |
| [`fuzz.yml`](../../.github/workflows/fuzz.yml) | Weekly schedule, dispatch | libFuzzer targets for HTML, CSS, URL, XSS and firewall | No |
| [`perf-regression.yml`](../../.github/workflows/perf-regression.yml) | Push, pull request, dispatch | Performance regression run and pull-request comment | No |
| [`release-smoke-test.yml`](../../.github/workflows/release-smoke-test.yml) | Release, dispatch | Install and launch checks of published packages | No |
| [`web-app.yml`](../../.github/workflows/web-app.yml) | Push, pull request | `npm ci` and `tsc --noEmit` for `web-app/` | No |
| [`book-build.yml`](../../.github/workflows/book-build.yml), [`video-build.yml`](../../.github/workflows/video-build.yml), [`deploy-pages.yml`](../../.github/workflows/deploy-pages.yml) | Push, release, dispatch | Book PDF, promo video, project site | No |
| [`auto-assign.yml`](../../.github/workflows/auto-assign.yml), [`linked-issue.yml`](../../.github/workflows/linked-issue.yml), [`sync-release-branch.yml`](../../.github/workflows/sync-release-branch.yml) | Pull request, push | Reviewer assignment, linked-issue policy, release-branch sync | No |

The organisation allowlist is `ci.yml`, `pr-policy.yml`, `codeql.yml`, `scorecard.yml`, `scheduled.yml`, `release.yml` and `docs.yml` (architecture.md §6.1, "CI rules for releases").

```mermaid
flowchart LR
  pr["Pull request"] --> ci["ci.yml: CTest Linux and macOS, build matrix"]
  pr --> codeql["codeql.yml"]
  push["Push to master"] --> ci
  tag["Tag v*"] --> rel["release.yml"]
  rel --> pkgs["deb, AppImage, exe, dmg"]
  pkgs --> sums["SHA256SUMS, SBOMs, cosign bundles"]
  sums --> ghrel["GitHub release"]
  ghrel --> docker["ghcr.io image"]
  sched["Schedules"] --> other["nightly, weekly, fuzz, scorecard"]
```

## Place in the end-to-end flow

| Stage | eBrowser involvement |
| --- | --- |
| Stage 4: Native build (EP4) | CMake build of the C browser for SDL2; EoS and Web builds are not exercised in CI |
| Stage 5: Verification (EP5) | 25 CTest tests in `ci.yml`; fuzzing in `fuzz.yml`; no EoSim or HIL use |
| Stage 6: Composition | Listed by embeddedos-stack; not part of any profile |
| Stage 7: Release (EP6) | Own `release.yml` with checksums, SBOMs and cosign signatures |
| Stage 10: Operate | Named as an optional application (with eApps and eOffice) |

## Current state

- CI on `master` runs the 25 CTest tests on Linux and macOS ([`.github/workflows/ci.yml`](../../.github/workflows/ci.yml)); `gh run list` shows the run for `c20e17c` concluded success.
- The release workflow runs a subset of eight CTest tests before packaging (`ctest -R "test_memory_safety|test_sandbox|..."` in [`.github/workflows/release.yml`](../../.github/workflows/release.yml)).
- The three most recent `release.yml` runs listed by `gh run list` (tags v1.9.0, v1.5.0 and v1.4.0, May 2026) concluded failure. `gh release list` shows v1.9.0 as the latest GitHub release, while `git tag` lists tags up to v3.0.1.
- No job checks that the tag equals the project version; the README records that `CMakeLists.txt`, `CITATION.cff` and `CHANGELOG.md` disagree.
- Neither the EoS target nor the Web target is built by any workflow.
- `ci.yml` does not call the organisation workflow guard or approval gate.

## Target state (v10.2.1)

- All lanes live in the allowlisted files under the `.github` reusable workflow guard, and pull-request CI runs after an approving review (architecture.md §6.1, "CI rules for releases"; EI18).
- `release.yml` has one tag-triggered path, a tag-equals-version check, a dry run, publishing only from a green run, checksums, SBOM through the reusable SBOM workflow, and provenance; signing happens only on tag push (end-to-end stage 7; ADR-205).
- No release is titled "Production Ready" without evidence for that maturity level (end-to-end stage 7 "Do not"; EI16).
- Isolation tests run on each supported platform before eBrowser enters an operator profile (EI24, gate G9).

## Gaps

| Gap | Evidence | Tracked by |
| --- | --- | --- |
| Twelve workflow files are outside the allowlist, and `ci.yml` has no workflow guard or approval gate | [`.github/workflows/`](../../.github/workflows/) listing; [`.github/workflows/ci.yml`](../../.github/workflows/ci.yml) | [eBrowser#120](https://github.com/embeddedos-org/eBrowser/issues/120), EI18 |
| Release path has no tag-equals-version check, recent release runs failed, and tags after v1.9.0 have no GitHub release | [`.github/workflows/release.yml`](../../.github/workflows/release.yml); `gh run list --workflow release.yml`; `gh release list`; versions in [`CMakeLists.txt`](../../CMakeLists.txt), [`CITATION.cff`](../../CITATION.cff), [`CHANGELOG.md`](../../CHANGELOG.md) | [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |
| A GitHub release is titled "Production Ready" | `gh release list -R embeddedos-org/eBrowser`: "eBrowser v1.4.0 — Production Ready" | EI16 |
| EoS and Web targets are not built in CI; the EoS toolchain file named in the platform guide is not in the repository; `eb_platform_open_url_in_system_browser`, called by the shell, is defined only in the SDL2 port, so whether the other targets link is not verified | `rg "emscripten\|emcmake\|eos.cmake" .github/workflows` finds nothing; [`docs/platform-guide.md`](../../docs/platform-guide.md) `cmake/eos.cmake`; [`port/sdl2/platform_open_url.c`](../../port/sdl2/platform_open_url.c); [`src/browser/browser.c`](../../src/browser/browser.c) | [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |

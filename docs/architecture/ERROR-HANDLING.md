# eBrowser: Error handling

- Status: Proposed
- Last verified against: master at c20e17c
- Organisation design: EoS v10.2.1 (`.github/docs/ecosystem/`)

## Error model and codes

eBrowser has no single error type. Modules use one of four conventions:

| Convention | Meaning | Examples |
| --- | --- | --- |
| `int` return, `0` success, `-1` failure | Any failure, no detail | `eb_http_get` and `eb_http_post` in [`src/network/http.c`](../../src/network/http.c) |
| `int` count or negative code | Count on success; `-1` failure; `-2` partial or damaged load | `eb_bm_save` and `eb_bm_load` in [`src/ui/bookmark.c`](../../src/ui/bookmark.c) |
| `bool` return | Success or failure | `eb_browser_init` ([`include/ebrowser/browser.h`](../../include/ebrowser/browser.h)), `eb_settings_init` ([`src/browser/settings_page.c`](../../src/browser/settings_page.c)) |
| Status enumeration | `EB_STORE_OK`, `EB_STORE_ERR_FULL`, `EB_STORE_ERR_NOT_FOUND`, `EB_STORE_ERR_CRYPTO`, `EB_STORE_ERR_IO`, `EB_STORE_ERR_CORRUPT`, `EB_STORE_ERR_LOCKED`, `EB_STORE_ERR_INVALID`, with `eb_store_status_string` | [`include/ebrowser/secure_storage.h`](../../include/ebrowser/secure_storage.h) |

Failures reach the user through the status bar (`eb_browser_set_status`) and, for navigation, through the engine fallback page ([`src/browser/browser.c`](../../src/browser/browser.c)).

```mermaid
flowchart TB
  nav["eb_browser_navigate(url)"] --> get["eb_http_get"]
  get -->|"rc == 0 and body"| html{"Looks like HTML?"}
  get -->|"rc != 0 or no body"| fb1["Fallback page, status: Could not connect"]
  html -->|"yes"| render["render_html"]
  html -->|"no"| fb2["Fallback page with response, status: Engine fallback"]
  fb1 --> open["Option: open in system browser"]
  fb2 --> open
  open -->|"false"| st["Status: Could not open system browser"]
```

## Timeouts and retries

- No timeout or retry policy is documented for the network client, and the public HTTP API takes no timeout or retry parameter ([`include/ebrowser/http.h`](../../include/ebrowser/http.h)).
- The browser does not retry a failed navigation; it shows the fallback page ([`src/browser/browser.c`](../../src/browser/browser.c), `eb_browser_navigate`).
- The desktop event loop sleeps 5 ms per iteration ([`port/sdl2/main_sdl2.c`](../../port/sdl2/main_sdl2.c)).
- The release smoke test launches packaged binaries under `timeout 3` and `timeout 5` ([`.github/workflows/release-smoke-test.yml`](../../.github/workflows/release-smoke-test.yml)).

## Pass, fail and not run

ADR-208 rule: a timeout or a stub is never a pass.

| Lane | How a result is decided | Source |
| --- | --- | --- |
| CTest tests | Each test binary prints "Results: N passed, M failed" and exits 1 if any case failed; `ctest --no-tests=error` fails the job if no test is found | [`tests/test_dom.c`](../../tests/test_dom.c) (pattern), [`.github/workflows/ci.yml`](../../.github/workflows/ci.yml) |
| Release tests | Eight named CTest tests gate packaging | [`.github/workflows/release.yml`](../../.github/workflows/release.yml), job `build-linux` |
| Weekly build | The CTest step ends in `\|\| true`, so test failures do not fail the job | [`.github/workflows/weekly.yml`](../../.github/workflows/weekly.yml) |
| Release packaging | Several packaging steps end in `\|\| true` (for example AppImage creation), and the `build-video` job has `continue-on-error: true` | [`.github/workflows/release.yml`](../../.github/workflows/release.yml) |
| Nightly analysis | Valgrind failures print a warning instead of failing, and cppcheck runs with `--error-exitcode=0`; both are report-only | [`.github/workflows/nightly.yml`](../../.github/workflows/nightly.yml) |
| Fuzzing | Runs for a set duration and uploads crashes | [`.github/workflows/fuzz.yml`](../../.github/workflows/fuzz.yml) |
| Python suites | `run_all_tests.py` prints "Running all production-ready tests" and runs pytest over `tests/unit`, `tests/functional`, `tests/performance`, `tests/simulation`; the README states these tests do not load or call the C code | [`run_all_tests.py`](../../run_all_tests.py), [`README.md`](../../README.md) "Tests" |
| JavaScript stub and GPU stub | Return without doing the work; no test treats them as implemented | [`src/engine/js_engine.c`](../../src/engine/js_engine.c), [`src/engine/gpu_renderer.c`](../../src/engine/gpu_renderer.c) |

Targets that no lane builds (EoS, Web) are **not run**, not passed.

## Recovery and rollback

- **Bookmarks.** Saves are atomic (temporary file, then `.bak`, then rename). A missing main file is restored from `.bak` on load. A load with a bad header or bad lines sets `load_errors`, and a later save is refused so a damaged load cannot overwrite the original ([`src/ui/bookmark.c`](../../src/ui/bookmark.c); [`CHANGELOG.md`](../../CHANGELOG.md) "Unreleased").
- **Settings.** `eb_store_load` is best effort at start-up; a missing file is accepted for first launch ([`src/browser/settings_page.c`](../../src/browser/settings_page.c)).
- **Navigation.** A failed fetch leaves the previous history and tabs intact and shows the fallback page ([`src/browser/browser.c`](../../src/browser/browser.c)).
- **Releases.** There is no documented rollback for published packages or the container image; `release.yml` publishes with `draft: false` and `prerelease: false` ([`.github/workflows/release.yml`](../../.github/workflows/release.yml)).

## Logging

- `eb_log_write` filters by level (default `EB_LOG_INFO`), formats into a 1,024-byte buffer, and either calls the registered callback or writes `[LEVEL][module] message` to stdout, or to stderr for `ERROR` and `FATAL` ([`src/telemetry/logger.c`](../../src/telemetry/logger.c)).
- The bookmark module and the browser shell use the logger ([`src/ui/bookmark.c`](../../src/ui/bookmark.c), [`src/browser/browser.c`](../../src/browser/browser.c)). The desktop entry point writes start-up messages with `printf` and `fprintf` ([`port/sdl2/main_sdl2.c`](../../port/sdl2/main_sdl2.c)).
- Metrics counters for parse, layout, render, network and JavaScript time exist in [`include/ebrowser/metrics.h`](../../include/ebrowser/metrics.h).

## Current state

Errors are reported as return codes and surfaced as status text or the fallback page. Bookmark persistence has explicit damage detection and recovery. CI distinguishes pass and fail for the 25 CTest tests in `ci.yml`, but the weekly lane and parts of the release lane mask failures, and the Python suites test only Python helpers.

## Target state (v10.2.1)

- Every lane reports pass, fail or not run; a timeout or a stub never counts as a pass (ADR-208).
- Required jobs use no `continue-on-error` and no `|| true` (EI18 acceptance criteria).
- Evidence is typed per exact target, operation and artifact, so a green SDL2 run says nothing about the EoS or Web targets (ADR-208).
- Health in an operator profile distinguishes process alive, service ready, stream fresh and workflow healthy (end-to-end stage 10 outputs), if eBrowser is admitted to one.

## Gaps

| Gap | Evidence | Tracked by |
| --- | --- | --- |
| Weekly CTest and several release steps mask failures | [`.github/workflows/weekly.yml`](../../.github/workflows/weekly.yml) `ctest ... \|\| true`; [`.github/workflows/release.yml`](../../.github/workflows/release.yml) `\|\| true` steps and `continue-on-error: true` | EI18, [eBrowser#120](https://github.com/embeddedos-org/eBrowser/issues/120) |
| Python suite is labelled "production-ready tests" but does not exercise the browser | [`run_all_tests.py`](../../run_all_tests.py); [`README.md`](../../README.md) "Tests" | [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |
| No documented timeout and retry policy for network fetches | [`include/ebrowser/http.h`](../../include/ebrowser/http.h) | [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |
| No common error type across modules, so callers cannot tell failure causes apart for HTTP | [`include/ebrowser/http.h`](../../include/ebrowser/http.h) returns `0` or `-1` | [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |

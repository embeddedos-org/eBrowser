# eBrowser: Error handling

- Status: Proposed
- Last verified against: master at c20e17c
- Organisation design: EoS v10.2.1 (`.github/docs/ecosystem/`)

## Error model and codes

eBrowser has no single error type and does not use the organisation status and error contract (EC17). Modules use one of five conventions:

| Convention | Meaning | Examples |
| --- | --- | --- |
| `int` return, `0` success, `-1` failure | Any failure, no detail | `eb_http_get` and `eb_http_post` ([`src/network/http.c`](../../src/network/http.c)); `eb_tls_init`, `eb_tls_handshake`, `eb_tls_read`, `eb_tls_write` ([`src/security/tls.c`](../../src/security/tls.c)); `eb_decompress` ([`src/perf/perf.c`](../../src/perf/perf.c)) |
| `int` count or negative code | Count or ID on success; `-1` failure; a second negative code for a distinct cause | `eb_bm_save` and `eb_bm_load` (`-2` partial or damaged load, [`src/ui/bookmark.c`](../../src/ui/bookmark.c)); `eb_dl_start` (`-1` full or bad argument, `-2` concurrency limit, [`src/ui/download.c`](../../src/ui/download.c)) |
| `bool` return | Success or failure | `eb_browser_init` ([`include/ebrowser/browser.h`](../../include/ebrowser/browser.h)), `eb_settings_init` ([`src/browser/settings_page.c`](../../src/browser/settings_page.c)), `eb_js_init`, `eb_gpu_init`, `eb_threadpool_create`, `eb_ext_parse_manifest` |
| Status enumeration with a string function | Typed cause | `eb_store_status_t`: `EB_STORE_OK`, `EB_STORE_ERR_FULL`, `EB_STORE_ERR_NOT_FOUND`, `EB_STORE_ERR_CRYPTO`, `EB_STORE_ERR_IO`, `EB_STORE_ERR_CORRUPT`, `EB_STORE_ERR_LOCKED`, `EB_STORE_ERR_INVALID`, with `eb_store_status_string` ([`include/ebrowser/secure_storage.h`](../../include/ebrowser/secure_storage.h)); `eb_cert_status_t`: `EB_CERT_OK`, `EB_CERT_EXPIRED`, `EB_CERT_NOT_YET_VALID`, `EB_CERT_HOSTNAME_MISMATCH`, `EB_CERT_UNTRUSTED_CA`, `EB_CERT_SELF_SIGNED`, `EB_CERT_REVOKED`, `EB_CERT_INVALID_SIGNATURE`, `EB_CERT_CHAIN_TOO_LONG`, with `eb_cert_status_string` ([`include/ebrowser/tls.h`](../../include/ebrowser/tls.h)) |
| State fields | The object records its own failure state | TLS context `EB_TLS_STATE_ERROR` set on a failed handshake, which also prints the mbedTLS code and text with `mbedtls_strerror` to stderr ([`src/security/tls.c`](../../src/security/tls.c)); download states `EB_DL_PENDING`, `EB_DL_DOWNLOADING`, `EB_DL_PAUSED`, `EB_DL_COMPLETE`, `EB_DL_FAILED`, `EB_DL_CANCELLED` ([`include/ebrowser/download.h`](../../include/ebrowser/download.h)); permission states prompt, granted, denied ([`include/ebrowser/permissions.h`](../../include/ebrowser/permissions.h)); firewall actions `EB_FW_ALLOW` to `EB_FW_UPGRADE_HTTPS` ([`include/ebrowser/firewall.h`](../../include/ebrowser/firewall.h)) |

Failures reach the user through the status bar (`eb_browser_set_status`) and, for navigation, through the engine fallback page ([`src/browser/browser.c`](../../src/browser/browser.c)). Status texts used by the shell include "Error: Failed to parse HTML", "Could not connect — showing fallback", "Engine fallback (non-HTML response)" and "HTTP %d — %zu bytes".

```mermaid
flowchart TB
  nav["eb_browser_navigate(url)"] --> get["eb_http_get"]
  get -->|"rc == 0 and body"| html{"Looks like HTML?"}
  get -->|"rc != 0 or no body"| fb1["Fallback page, status: Could not connect"]
  html -->|"yes"| parse{"eb_html_parse returns a DOM?"}
  parse -->|"yes"| render["layout and paint, status: HTTP code and bytes"]
  parse -->|"no"| perr["Status: Error: Failed to parse HTML"]
  html -->|"no"| fb2["Fallback page with response, status: Engine fallback"]
  fb1 --> open["Option: open in system browser"]
  fb2 --> open
  open -->|"false"| st["Status: Could not open system browser"]
```

The HTTP client collapses every cause into `-1`: name resolution, connection, TLS initialisation, hostname setting, handshake, send and receive failures all return the same value ([`src/network/http.c`](../../src/network/http.c) `eb_http_get`).

```mermaid
flowchart LR
  start["eb_http_get(url)"] --> parse["eb_url_parse"]
  parse -->|"fail"| m1["return -1"]
  parse --> conn["connect_to_host: getaddrinfo, socket, connect"]
  conn -->|"EB_INVALID_SOCKET (also every EoS or Web build)"| m1
  conn --> tlsq{"https?"}
  tlsq -->|"yes"| tls["eb_tls_init, eb_tls_set_hostname, eb_tls_handshake"]
  tls -->|"non-zero"| m1
  tlsq -->|"no"| send["send_all"]
  tls --> send
  send -->|"fail"| m1
  send --> recv["recv_response, parse_response"]
  recv -->|"fail"| m1
  recv --> ok["return 0 with eb_http_response_t"]
```

## Timeouts and retries

- No timeout or retry policy is documented for the network client, and the public HTTP API takes no timeout or retry parameter ([`include/ebrowser/http.h`](../../include/ebrowser/http.h)).
- The TLS handshake loops while mbedTLS returns `MBEDTLS_ERR_SSL_WANT_READ` or `MBEDTLS_ERR_SSL_WANT_WRITE` ([`src/security/tls.c`](../../src/security/tls.c)).
- The browser does not retry a failed navigation; it shows the fallback page ([`src/browser/browser.c`](../../src/browser/browser.c), `eb_browser_navigate`). `eb_dl_retry` restarts a failed download record ([`src/ui/download.c`](../../src/ui/download.c)).
- The desktop event loop sleeps 5 ms per iteration ([`port/sdl2/main_sdl2.c`](../../port/sdl2/main_sdl2.c)).
- CTest gives `test_perf_cache` a 30-second timeout; other tests use the CTest default ([`tests/CMakeLists.txt`](../../tests/CMakeLists.txt)).
- Fuzzing runs for a fixed duration per target (input `duration`, default 60 seconds) ([`.github/workflows/fuzz.yml`](../../.github/workflows/fuzz.yml)).
- The release smoke test launches packaged binaries under `timeout 3` and `timeout 5` ([`.github/workflows/release-smoke-test.yml`](../../.github/workflows/release-smoke-test.yml)).

## Pass, fail and not run

ADR-208 rule: a timeout or a stub is never a pass.

| Lane | How a result is decided | Source |
| --- | --- | --- |
| CTest tests | Each test binary prints "Results: N passed, M failed" and exits 1 if any case failed; `ctest --no-tests=error` fails the job if no test is found | [`tests/test_dom.c`](../../tests/test_dom.c) (pattern), [`.github/workflows/ci.yml`](../../.github/workflows/ci.yml) |
| Release tests | A `ctest -R` filter of eight test names gates packaging; the regex `test_privacy` also selects `test_privacy_invariants`, so nine tests run | [`.github/workflows/release.yml`](../../.github/workflows/release.yml), job `build-linux` |
| Weekly build | The CTest step ends in `\|\| true`, so test failures do not fail the job | [`.github/workflows/weekly.yml`](../../.github/workflows/weekly.yml) |
| Release packaging | Several packaging steps end in `\|\| true` (for example AppImage creation and `strip`), and the `build-video` job has `continue-on-error: true` | [`.github/workflows/release.yml`](../../.github/workflows/release.yml) |
| Container build | `benchmark` and `load_test_combined` run with `\|\| true`; the eight named tests gate the image build | [`enterprise/docker/Dockerfile`](../../enterprise/docker/Dockerfile) |
| Nightly analysis | Valgrind failures print a warning instead of failing, and cppcheck runs with `--error-exitcode=0`; both are report-only | [`.github/workflows/nightly.yml`](../../.github/workflows/nightly.yml) |
| Performance | `perf-regression.yml` has a "Fail on regression" step after the pull-request comment | [`.github/workflows/perf-regression.yml`](../../.github/workflows/perf-regression.yml) |
| Fuzzing | Runs for a set duration and uploads crashes | [`.github/workflows/fuzz.yml`](../../.github/workflows/fuzz.yml) |
| Python suites | `run_all_tests.py` prints "Running all production-ready tests" and runs pytest over `tests/unit`, `tests/functional`, `tests/performance`, `tests/simulation`; the README states these tests do not load or call the C code; no workflow runs them | [`run_all_tests.py`](../../run_all_tests.py), [`README.md`](../../README.md) "Tests" |
| Web app | `npm test --if-present` and `npm run lint --if-present` pass when the script is absent | [`.github/workflows/web-app.yml`](../../.github/workflows/web-app.yml) |
| Stubs that report success | `eb_js_call_function` returns `true` without running anything; `eb_h2_connect` and `eb_h2_request` return success without network I/O; `eb_prefetch_tick` does nothing | [`src/engine/js_engine.c`](../../src/engine/js_engine.c), [`src/perf/perf.c`](../../src/perf/perf.c) |
| Stubs that report failure | `eb_gpu_init` returns `false` for every backend except `EB_GPU_BACKEND_NONE`; `eb_decompress` returns `-1` for every compressed format | [`src/engine/gpu_renderer.c`](../../src/engine/gpu_renderer.c), [`src/perf/perf.c`](../../src/perf/perf.c) |

Targets that no lane builds (EoS, Web) and the SDL2 executable in pull-request CI are **not run**, not passed.

## Recovery and rollback

- **Bookmarks.** Saves are atomic (temporary file, then `.bak`, then rename). A missing main file is restored from `.bak` on load. A load with a bad header or bad lines sets `load_errors`, and a later save is refused so a damaged load cannot overwrite the original; each case is logged with `EB_LOG_E` or `EB_LOG_W` ([`src/ui/bookmark.c`](../../src/ui/bookmark.c); [`CHANGELOG.md`](../../CHANGELOG.md) "Unreleased").
- **Settings.** `eb_store_load` is best effort at start-up; a missing file is accepted for first launch ([`src/browser/settings_page.c`](../../src/browser/settings_page.c)). The store reports `EB_STORE_ERR_CORRUPT` and `EB_STORE_ERR_IO` as distinct codes ([`include/ebrowser/secure_storage.h`](../../include/ebrowser/secure_storage.h)).
- **Navigation.** A failed fetch leaves the previous history and tabs intact and shows the fallback page ([`src/browser/browser.c`](../../src/browser/browser.c)).
- **Releases.** There is no documented rollback for published packages or the container image; `release.yml` publishes with `draft: false` and `prerelease: false`, and `docker-release` also pushes the `latest` tag ([`.github/workflows/release.yml`](../../.github/workflows/release.yml)). `sync-release-branch.yml` force-pushes each release tag's commit to the release branch ([`.github/workflows/sync-release-branch.yml`](../../.github/workflows/sync-release-branch.yml)).

## Logging

- `eb_log_write` filters by level (default `EB_LOG_INFO`), formats into a 1,024-byte buffer, and either calls the registered callback or writes `[LEVEL][module] message` to stdout, or to stderr for `ERROR` and `FATAL` ([`src/telemetry/logger.c`](../../src/telemetry/logger.c)).
- The bookmark module and the browser shell use the logger macros ([`src/ui/bookmark.c`](../../src/ui/bookmark.c), [`src/browser/browser.c`](../../src/browser/browser.c)). The TLS module writes handshake failures with `fprintf(stderr, ...)` ([`src/security/tls.c`](../../src/security/tls.c)). The desktop entry point writes start-up messages with `printf` and `fprintf` ([`port/sdl2/main_sdl2.c`](../../port/sdl2/main_sdl2.c)).
- DevTools keeps up to 512 console entries in memory; the shell writes to it with `eb_dt_log` ([`include/ebrowser/devtools.h`](../../include/ebrowser/devtools.h)).
- Metrics counters for parse, layout, render, network and JavaScript time exist in [`include/ebrowser/metrics.h`](../../include/ebrowser/metrics.h); no browser source records into them (`rg eb_metrics_record src/browser` finds nothing).

## Current state

Errors are reported as return codes and surfaced as status text or the fallback page. Bookmark persistence has explicit damage detection and recovery, and the secure store and the TLS API have typed status enumerations. CI distinguishes pass and fail for the 25 CTest tests in `ci.yml`, but the weekly lane and parts of the release lane mask failures, the Python suites test only Python helpers and run in no workflow, and three interfaces report success without doing the work.

## Target state (v10.2.1)

- Every lane reports pass, fail or not run; a timeout or a stub never counts as a pass (ADR-208).
- No scaffold, adapter or interface returns success without doing the work; such paths return an explicit not-run or unsupported status (EI28 criterion 1).
- Required jobs use no `continue-on-error` and no `|| true` (EI18 acceptance criteria).
- Evidence is typed per exact target, operation and artifact, so a green SDL2 library run says nothing about the EoS or Web targets or the packaged executable (ADR-208).
- If eBrowser enters a profile, its runtime status and error codes follow EC17 (namespaced codes, unknown-code handling; register CP04 "typed status; unsupported and invalid are distinct from successful zero values").
- Health in an operator profile distinguishes process alive, service ready, stream fresh and workflow healthy (end-to-end stage 10 outputs), if eBrowser is admitted to one.

## Gaps

| Gap | Evidence | Tracked by |
| --- | --- | --- |
| Weekly CTest and several release steps mask failures | [`.github/workflows/weekly.yml`](../../.github/workflows/weekly.yml) `ctest ... \|\| true`; [`.github/workflows/release.yml`](../../.github/workflows/release.yml) `\|\| true` steps and `continue-on-error: true` | EI18, [eBrowser#120](https://github.com/embeddedos-org/eBrowser/issues/120) |
| Python suite is labelled "production-ready tests" but does not exercise the browser | [`run_all_tests.py`](../../run_all_tests.py); [`README.md`](../../README.md) "Tests" | [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |
| No documented timeout and retry policy for network fetches, and no common error type across modules, so callers cannot tell failure causes apart for HTTP | [`include/ebrowser/http.h`](../../include/ebrowser/http.h); [`src/network/http.c`](../../src/network/http.c) returns `0` or `-1` | [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |
| Interfaces that report success without doing the work (`eb_js_call_function`, `eb_h2_connect`, `eb_h2_request`); eBrowser is not among the EI28 owner repositories | [`src/engine/js_engine.c`](../../src/engine/js_engine.c), [`src/perf/perf.c`](../../src/perf/perf.c); backlog EI28 | tracked in [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |

# eBrowser: Data flow

- Status: Proposed
- Last verified against: master at c20e17c
- Organisation design: EoS v10.2.1 (`.github/docs/ecosystem/`)

## Data objects and formats

No cross-repository contract (EC01 to EC19) names eBrowser as producer or consumer ([contract index](https://github.com/embeddedos-org/.github/blob/master/docs/ecosystem/contracts/contract-index.csv)). All formats below are local to this repository.

| Object | Format | Defined in |
| --- | --- | --- |
| URL | Parsed into scheme, host, port, path, query and fragment | [`include/ebrowser/url.h`](../../include/ebrowser/url.h), [`src/network/url.c`](../../src/network/url.c) |
| HTTP response | `eb_http_response_t`: status code, body, body length, content type, headers | [`include/ebrowser/http.h`](../../include/ebrowser/http.h) |
| DOM tree | `eb_dom_node_t` element, text and comment nodes with attributes | [`include/ebrowser/dom.h`](../../include/ebrowser/dom.h) |
| Stylesheet | Parsed rules from `<style>` text, resolved per node | [`include/ebrowser/css_parser.h`](../../include/ebrowser/css_parser.h) |
| Layout box tree | `eb_layout_box_t` with computed positions and sizes | [`include/ebrowser/layout.h`](../../include/ebrowser/layout.h) |
| Tab and history state | `eb_tab_t` array (16) and history array (256 URLs) held in `eb_browser_t` | [`include/ebrowser/browser.h`](../../include/ebrowser/browser.h) |
| Bookmarks file | Text: header line `eBrowser Bookmarks v1`, then `id\|type\|title\|url\|parent_id` per line | [`src/ui/bookmark.c`](../../src/ui/bookmark.c) |
| Settings store | Key-value records managed by the secure storage module, file `settings.kv` | [`src/browser/settings_page.c`](../../src/browser/settings_page.c), [`src/security/secure_storage.c`](../../src/security/secure_storage.c) |
| Cookie jar and cache | In-memory structures | [`src/network/cookies.c`](../../src/network/cookies.c), [`src/network/cache.c`](../../src/network/cache.c) |
| Tracker filter list | Filter lines loaded from a file path supplied by the caller | [`src/privacy/tracker_blocker.c`](../../src/privacy/tracker_blocker.c) |
| SBOM | CycloneDX 1.5 JSON | [`sbom/ebrowser-2.0.2.cdx.json`](../../sbom/ebrowser-2.0.2.cdx.json) |

## Flow diagram

The navigation pipeline in `eb_browser_navigate` and `render_html` ([`src/browser/browser.c`](../../src/browser/browser.c)):

```mermaid
flowchart LR
  omnibox["Omnibox text"] --> normalize["eb_omnibox_normalize (src/browser/omnibox.c)"]
  normalize --> nav["eb_browser_navigate"]
  nav --> mode["eb_priv_set_mode: normal or incognito"]
  nav --> hist["History array (skipped for incognito tabs)"]
  nav -->|"chrome://"| chrome["Internal page renderer"]
  nav -->|"about:home"| home["Built-in home HTML"]
  nav -->|"other URL"| http["eb_http_get"]
  http --> tls["eb_tls over mbedTLS (https only)"]
  http --> resp["eb_http_response_t"]
  resp -->|"looks like HTML"| parse["eb_html_parse to DOM"]
  resp -->|"other or error"| fallback["Engine fallback page"]
  parse --> css["eb_css_parse of style text"]
  css --> layout["eb_layout_build and eb_layout_compute"]
  layout --> paint["eb_render_paint onto LVGL page area"]
  fallback -->|"user choice"| sys["eb_platform_open_url_in_system_browser"]
```

## Persistence

| Data | Location | Write behaviour | Source |
| --- | --- | --- | --- |
| Bookmarks | `$HOME/.config/eBrowser/bookmarks.json` (POSIX) or `%APPDATA%\eBrowser\bookmarks.json` (Windows); the file content is the line format above, not JSON | Write to `<path>.tmp`, move the current file to `<path>.bak`, rename the new file into place; load falls back to `.bak`; a save is refused after a damaged load | `bookmarks_path` in [`src/browser/browser.c`](../../src/browser/browser.c); `eb_bm_save`, `eb_bm_load` in [`src/ui/bookmark.c`](../../src/ui/bookmark.c); [`CHANGELOG.md`](../../CHANGELOG.md) "Unreleased" |
| Settings | `$HOME/.config/eBrowser/settings.kv` or `%APPDATA%\eBrowser\settings.kv` | `eb_store_save` and `eb_store_load` | [`src/browser/settings_page.c`](../../src/browser/settings_page.c), [`src/security/secure_storage.c`](../../src/security/secure_storage.c) |
| History, tabs, cookies, cache | Memory only | Lost on exit | [`include/ebrowser/browser.h`](../../include/ebrowser/browser.h), [`src/network/cookies.c`](../../src/network/cookies.c), [`src/network/cache.c`](../../src/network/cache.c) |

Privacy-mode defaults for cookies, referrer policy and anti-fingerprinting level are written down in [`docs/privacy-invariants.md`](../../docs/privacy-invariants.md) and tested by `test_privacy_invariants` ([`tests/CMakeLists.txt`](../../tests/CMakeLists.txt)).

## Provenance and evidence records produced

- **CI logs.** `ctest --output-on-failure` output in the `ci.yml` jobs ([`.github/workflows/ci.yml`](../../.github/workflows/ci.yml)). No typed evidence record (ADR-208) or test receipt (EC06) is produced.
- **Release records.** On tag push, `release.yml` writes `SHA256SUMS.txt`, CycloneDX and SPDX SBOMs, and Sigstore `cosign sign-blob` bundles for each package ([`.github/workflows/release.yml`](../../.github/workflows/release.yml), job `create-release`).
- **Committed SBOM.** [`sbom/ebrowser-2.0.2.cdx.json`](../../sbom/ebrowser-2.0.2.cdx.json), checked for version drift against `CMakeLists.txt` by [`sbom/check_sbom.py`](../../sbom/check_sbom.py), which runs in [`.github/workflows/nightly.yml`](../../.github/workflows/nightly.yml).
- **Fuzz artefacts.** Crash and corpus uploads from [`.github/workflows/fuzz.yml`](../../.github/workflows/fuzz.yml).

## Current state

The browser is a single-process pipeline: one call to `eb_http_get` per navigation, parsing and layout on the calling thread, painting into LVGL objects ([`src/browser/browser.c`](../../src/browser/browser.c)). Only the bookmarks file and the settings store persist across runs. Data leaves the process only through the HTTP client and through the system-browser hand-off in [`port/sdl2/platform_open_url.c`](../../port/sdl2/platform_open_url.c).

## Target state (v10.2.1)

- Data allowed into a Z3 component is explicit: isolated identity, budget and allowed data and tools (architecture.md §5.3, ADR-207).
- Identity is delegated to eSec; no repository-local identity authority is used in a profile (ADR-207 decision 8).
- Test and release evidence follows ADR-208: typed evidence per exact target, operation and artifact, mapped to the organisation maturity scale; release records reference checksums, SBOMs, provenance and signature verification (end-to-end stage 7).
- If eBrowser presents gateway or device data at L9, the operator-facing interface follows a contract in the contract index; media follows EC19 (media buffer), whose consumer list includes "operator UI".

## Gaps

| Gap | Evidence | Tracked by |
| --- | --- | --- |
| No contract covers what an L9 operator browser consumes from the gateway: the operator API (`apid`) has no owner and no EC entry, and EC19 names "operator UI" without a repository | `contract-index.csv` (no eBrowser row; EC19 consumer "operator UI"); architecture.md §1.2 L9 row "No gateway operator UI owner (`eos-apid` owner TBD)" | [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |
| No typed evidence record or test receipt is produced by CI | [`.github/workflows/ci.yml`](../../.github/workflows/ci.yml) emits CTest console output only; ADR-208; EC06 | [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |
| The bookmarks file is named `bookmarks.json` but holds a line-oriented text format | `bookmarks_path` in [`src/browser/browser.c`](../../src/browser/browser.c); `eb_bm_save` in [`src/ui/bookmark.c`](../../src/ui/bookmark.c) | [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |

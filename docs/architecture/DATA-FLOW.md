# eBrowser: Data flow

- Status: Proposed
- Last verified against: master at c20e17c
- Organisation design: EoS v10.2.1 (`.github/docs/ecosystem/`)

## Data objects and formats

The [contract index](https://github.com/embeddedos-org/.github/blob/master/docs/ecosystem/contracts/contract-index.csv) does not name eBrowser in any row. Two rows apply to it by category: EC07 (component release, producer "each producer repository"), because the repository publishes its own releases, and EC17 (status and error, producer "all runtime components"), if eBrowser enters a profile. EC19 (media buffer) lists "operator UI" as a consumer without naming a repository. All formats below are local to this repository unless a row says otherwise.

### C browser

| Object | Format | Defined in |
| --- | --- | --- |
| URL | `eb_url_t`: scheme (16), host (256), port, path (1,024), query (1,024) and fragment (256), at most 2,048 bytes in total | [`include/ebrowser/url.h`](../../include/ebrowser/url.h), [`src/network/url.c`](../../src/network/url.c) |
| HTTP request | `GET` or `POST` line with `HTTP/1.1`, `Host`, `User-Agent: eBrowser/0.1`, `Connection: close`; `POST` adds a body | [`src/network/http.c`](../../src/network/http.c) |
| HTTP response | `eb_http_response_t`: status code, body, body length, content type, headers | [`include/ebrowser/http.h`](../../include/ebrowser/http.h) |
| DOM tree | `eb_dom_node_t` element, text and comment nodes, up to 64 children and 16 attributes per node, text up to 4,096 bytes | [`include/ebrowser/dom.h`](../../include/ebrowser/dom.h) |
| Stylesheet | `eb_stylesheet_t`: up to 64 rules from `<style>` text, each with a selector, up to 32 properties and a specificity | [`include/ebrowser/css_parser.h`](../../include/ebrowser/css_parser.h) |
| Layout box tree | `eb_layout_box_t` with computed positions and sizes, at most 512 boxes | [`include/ebrowser/layout.h`](../../include/ebrowser/layout.h) |
| Page pixels | One `lv_color_t` buffer per render target, bound to an LVGL canvas | [`src/render/render.c`](../../src/render/render.c) |
| Tab and history state | `eb_tab_t` array (16) and history array (256 URLs) held in `eb_browser_t` | [`include/ebrowser/browser.h`](../../include/ebrowser/browser.h) |
| Bookmarks file | Text: header line `eBrowser Bookmarks v1`, then `id\|type\|title\|url\|parent_id` per line | [`src/ui/bookmark.c`](../../src/ui/bookmark.c) |
| Bookmark export and import | Netscape bookmark HTML (`<!DOCTYPE NETSCAPE-Bookmark-file-1>`) through `eb_bm_export_html` and `eb_bm_import_html` | [`src/ui/bookmark.c`](../../src/ui/bookmark.c) |
| Settings store | `eb_secure_store_t`: up to 256 entries, each with a key (128 bytes), an encrypted value (up to 4,096 bytes) and metadata; file `settings.kv` | [`include/ebrowser/secure_storage.h`](../../include/ebrowser/secure_storage.h), [`src/browser/settings_page.c`](../../src/browser/settings_page.c) |
| Settings keys | `appearance.theme`, `appearance.font_size`, `appearance.show_bookmarks_bar`, `search.default_engine`, `startup.behavior`, `startup.url`, `downloads.directory`, `downloads.ask_where`, `privacy.dnt`, `privacy.gpc`, `privacy.https_only`, `privacy.incognito_on_launch` | [`src/browser/settings_page.c`](../../src/browser/settings_page.c) |
| Cookie jar and cache | In-memory structures, 128 cookies and 128 cache entries | [`include/ebrowser/cookies.h`](../../include/ebrowser/cookies.h), [`include/ebrowser/cache.h`](../../include/ebrowser/cache.h) |
| Tracker filter list | Filter lines loaded from a file path supplied by the caller, `@@` exceptions, up to 16,384 filters | [`src/privacy/tracker_blocker.c`](../../src/privacy/tracker_blocker.c) |
| Privacy headers | `DNT: 1` and `Sec-GPC: 1` lines from `eb_priv_inject_headers` | [`src/privacy/privacy.c`](../../src/privacy/privacy.c) |
| Extension manifest | `<extension dir>/manifest.json`, read by `eb_ext_install` and parsed by key (`manifest_version` and others) | [`src/extensions/extension.c`](../../src/extensions/extension.c) |
| DevTools records | Console entries (512) and network entries (256: URL, method, status, response size) | [`include/ebrowser/devtools.h`](../../include/ebrowser/devtools.h) |
| Log line | `[LEVEL][module] message`, at most 1,024 bytes, to the callback, stdout or stderr | [`src/telemetry/logger.c`](../../src/telemetry/logger.c) |

### Release, evidence and JavaScript products

| Object | Format | Defined in |
| --- | --- | --- |
| Release packages | `.deb`, AppImage, Windows installer (Inno Setup), macOS DMG, book PDF, promo video | [`.github/workflows/release.yml`](../../.github/workflows/release.yml), [`installer/windows/ebrowser-setup.iss`](../../installer/windows/ebrowser-setup.iss) |
| Checksums | `SHA256SUMS.txt` (`sha256sum *`) | `release.yml` job `create-release` |
| Release SBOMs | `sbom.cdx.json` (CycloneDX JSON) and `sbom.spdx.json` (SPDX JSON) from `anchore/sbom-action` | `release.yml` job `create-release` |
| Signatures | `<file>.sig.bundle` from `cosign sign-blob` (keyless); optional GPG detached signatures | `release.yml` job `create-release` |
| Committed SBOM | CycloneDX 1.5 JSON | [`sbom/ebrowser-2.0.2.cdx.json`](../../sbom/ebrowser-2.0.2.cdx.json) |
| Container image | OCI image from [`enterprise/docker/Dockerfile`](../../enterprise/docker/Dockerfile), tags version and `latest` on `ghcr.io` | `release.yml` job `docker-release` |
| Fuzz artefacts | Crash files and corpus uploads | [`.github/workflows/fuzz.yml`](../../.github/workflows/fuzz.yml) |
| Web app data | IndexedDB database `eBrowserDB` (Dexie, schema version 1) with tables `history`, `bookmarks`, `bookmarkFolders`, `downloads`, `cookies`, `passwords`, `tabSessions`, `extensions`, `searchSuggestions`, `readingList`, `notes`, `sitePermissions`; zustand `persist` state | [`web-app/src/utils/database.ts`](../../web-app/src/utils/database.ts), [`web-app/src/store/browserStore.ts`](../../web-app/src/store/browserStore.ts) |
| Extension rules | Declarative net request rule files | [`extension/rules/tracker_rules.json`](../../extension/rules/tracker_rules.json), [`extension/rules/ad_rules.json`](../../extension/rules/ad_rules.json) |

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

Release data flow, from tag to published artefacts ([`.github/workflows/release.yml`](../../.github/workflows/release.yml)):

```mermaid
flowchart LR
  tag["Tag v*"] --> builds["build-linux, build-windows, build-macos-arm64"]
  tag --> pdf["build-pdf"]
  tag --> video["build-video"]
  builds --> collect["create-release: collect files"]
  pdf --> collect
  video --> collect
  collect --> sums["SHA256SUMS.txt"]
  collect --> sbom["sbom.cdx.json, sbom.spdx.json"]
  collect --> sig["cosign sign-blob: .sig.bundle"]
  sums --> ghrel["GitHub release (draft false)"]
  sbom --> ghrel
  sig --> ghrel
  ghrel --> docker["docker-release: ghcr.io image"]
```

## Flow-matrix participation

The baseline [flow matrix](https://github.com/embeddedos-org/.github/blob/master/docs/ecosystem/baseline/flow-matrix.csv) defines flows F01 to F34 between trust zones; F28 to F34 are forbidden. The design does not yet assign the eBrowser runtime host a zone (end-to-end flow, "Where the flow breaks today" item 28; EI30). This table uses the working assumption that the browser process is a Z3 component (architecture.md §5.3 lists "media parsers" and "third-party apps" in Z3) and that its CI and release lane is Z5.

| Flow | Source to destination | eBrowser role | Required authority or constraint | Negative acceptance | Status and evidence |
| --- | --- | --- | --- | --- | --- |
| flow F28 | Z3 any to Z0 output or driver | Must deny | DENY | Direct access negative test | Not implemented as a tested control. The code has no HAL, driver or actuator call (`rg -i "hal_\|gpio\|actuat" src port platform` finds nothing); no negative test exists (EI24 criterion 3) |
| flow F29 | Z3 any to Z1 key export or audit delete | Must deny | DENY | No raw keys or audit deletion | Not implemented as a tested control. The code has no Z1 interface (no eSec client); no negative test |
| flow F30 | Z2 ordinary or Z3 any to Z4 activation or slot write | Must deny | DENY | No maintenance access without separate role | Not implemented as a tested control. The code has no update or install path; no negative test |
| flow F33 | Z3 model worker to arbitrary network or device node | Not applicable by wording | DENY unless an explicit provider contract exists | Sandbox negative test | eBrowser is not a model worker. Its core function is network egress to arbitrary hosts ([`src/network/http.c`](../../src/network/http.c)), and no flow row covers Z3 application egress (Gaps) |
| flow F34 | MQTT any topic to Z0 raw actuation | Not applicable | DENY without authenticated ingress checks | Broker ACK or retained command is not permission | The code has no MQTT client (`rg -i mqtt src port` finds nothing) |
| flow F31 | Z5 coding agent or CI identity to Z5 production signing key | Must deny (release lane) | DENY | Self-sign or self-approve attempt rejected | Required control: release signing is a separate authority (ADR-205); the signing-policy owner is open decision 11 (EI27) |
| flow F24 | Z5 CI to Z5 independent signer | Produces (candidate) | Source digest, tests, role separation | Unapproved candidate rejected; no key export | Partial: `release.yml` builds packages and runs eight CTest tests before packaging; review and signer roles are not separate in the repository (OD-7, OD-11, EI27) |
| flow F25 | Z5 independent signer to Z6 artifact service | Produces (publish) | Signed manifest and actual artifact digest | Consumer verification failure | Partial: `create-release` publishes packages with `SHA256SUMS.txt`, SBOMs and cosign bundles; no EC07 component manifest; no published release carries these files ([eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124)) |
| flow F06, flow F08 | Z2 operator API to Z1 trustd or Z2 deviced | Not applicable (a browser is a client of the operator API, not the API) | Verified user, operation and target scope | Wrong role, expired approval | The design has no flow row for an L9 operator client reaching the Z2 operator API (`eos-apid`, owner TBD) (Gaps) |
| flow F19 | Z6 artifact service to Z4 updated | Not applicable today | Verified metadata, digest, size and trust epoch | Wrong signer, corrupt or expired package | Applies only if eBrowser packages are installed in a profile; application package lifecycle is EI32 |

## Persistence

| Data | Location | Write behaviour | Source |
| --- | --- | --- | --- |
| Bookmarks | `$HOME/.config/eBrowser/bookmarks.json` (POSIX) or `%APPDATA%\eBrowser\bookmarks.json` (Windows); the file content is the line format above, not JSON | Write to `<path>.tmp`, move the current file to `<path>.bak`, rename the new file into place; load falls back to `.bak`; a save is refused after a damaged load | `bookmarks_path` in [`src/browser/browser.c`](../../src/browser/browser.c); `eb_bm_save`, `eb_bm_load` in [`src/ui/bookmark.c`](../../src/ui/bookmark.c); [`CHANGELOG.md`](../../CHANGELOG.md) "Unreleased" |
| Settings | `$HOME/.config/eBrowser/settings.kv` or `%APPDATA%\eBrowser\settings.kv` | `eb_store_save` and `eb_store_load` | [`src/browser/settings_page.c`](../../src/browser/settings_page.c), [`src/security/secure_storage.c`](../../src/security/secure_storage.c) |
| History, tabs, cookies, cache, DevTools records, downloads list | Memory only | Lost on exit | [`include/ebrowser/browser.h`](../../include/ebrowser/browser.h), [`src/network/cookies.c`](../../src/network/cookies.c), [`src/network/cache.c`](../../src/network/cache.c), [`src/ui/devtools.c`](../../src/ui/devtools.c), [`src/ui/download.c`](../../src/ui/download.c) |
| Web app state | Browser IndexedDB `eBrowserDB` and zustand persisted storage | Dexie tables and `persist` middleware | [`web-app/src/utils/database.ts`](../../web-app/src/utils/database.ts), [`web-app/src/store/browserStore.ts`](../../web-app/src/store/browserStore.ts) |
| Container data | Volumes `ebrowser_data`, `ebrowser_extensions`, `ebrowser_cache` under `/opt/ebrowser/data` | Declared by the compose file; no browser code reads these paths (`rg /opt/ebrowser src port`) | [`enterprise/docker/docker-compose.yml`](../../enterprise/docker/docker-compose.yml) |

Privacy-mode defaults for cookies, referrer policy and anti-fingerprinting level are written down in [`docs/privacy-invariants.md`](../../docs/privacy-invariants.md) and tested by `test_privacy_invariants` ([`tests/CMakeLists.txt`](../../tests/CMakeLists.txt)).

## Provenance and evidence records produced

- **CI logs.** `ctest --output-on-failure` output in the `ci.yml` jobs ([`.github/workflows/ci.yml`](../../.github/workflows/ci.yml)). No typed evidence record (ADR-208) or test receipt (EC06) is produced.
- **Release records.** On tag push, `release.yml` writes `SHA256SUMS.txt`, CycloneDX and SPDX SBOMs, and Sigstore `cosign sign-blob` bundles for each package ([`.github/workflows/release.yml`](../../.github/workflows/release.yml), job `create-release`). No provenance attestation and no EC07 component manifest are produced.
- **Committed SBOM.** [`sbom/ebrowser-2.0.2.cdx.json`](../../sbom/ebrowser-2.0.2.cdx.json), checked for version drift against `CMakeLists.txt` by [`sbom/check_sbom.py`](../../sbom/check_sbom.py), which runs in [`.github/workflows/nightly.yml`](../../.github/workflows/nightly.yml).
- **Performance records.** `perf-regression.yml` runs `perf_regression`, writes its output to a file and uploads it as an artefact ([`.github/workflows/perf-regression.yml`](../../.github/workflows/perf-regression.yml)).
- **Fuzz artefacts.** Crash and corpus uploads from [`.github/workflows/fuzz.yml`](../../.github/workflows/fuzz.yml).

## Current state

The browser is a single-process pipeline: one call to `eb_http_get` per navigation, parsing and layout on the calling thread, painting into an LVGL canvas ([`src/browser/browser.c`](../../src/browser/browser.c), [`src/render/render.c`](../../src/render/render.c)). Only the bookmarks file and the settings store persist across runs. Data leaves the process only through the HTTP client and through the system-browser hand-off in [`port/sdl2/platform_open_url.c`](../../port/sdl2/platform_open_url.c). The process exchanges no data with any other organisation component.

## Target state (v10.2.1)

- Data allowed into a Z3 component is explicit: isolated identity, budget and allowed data and tools (architecture.md §5.3, ADR-207), once EI30 places the eBrowser runtime host.
- Every cross-zone operation the browser takes part in is an explicit flow-matrix row with a negative test (register V1003, default-deny flow matrix); the forbidden flows F28 to F30 have negative tests in eBrowser CI (end-to-end stage 10, evidence lane).
- Identity is delegated to eSec; no repository-local identity authority is used in a profile (ADR-207 decision 8).
- Test and release evidence follows ADR-208: typed evidence per exact target, operation and artifact; release records reference checksums, SBOMs, provenance, an EC07 component manifest and signature verification (end-to-end stage 7; EI27).
- If eBrowser presents gateway or device data at L9, the operator-facing interface follows a contract in the contract index; media follows EC19 (media buffer), whose consumer list includes "operator UI".

## Gaps

| Gap | Evidence | Tracked by |
| --- | --- | --- |
| No contract covers what an L9 operator browser consumes from the gateway: the operator API (`apid`) has no owner and no EC entry, and EC19 names "operator UI" without a repository | `contract-index.csv` (no eBrowser row; EC19 consumer "operator UI"); architecture.md §1.2 L9 row "No gateway operator UI owner (`eos-apid` owner TBD)" | [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |
| The flow matrix has no row for an L9 operator client reaching the Z2 operator API, and no row for a Z3 application's network egress, which is the browser's core function; flow F33 covers only model workers | `flow-matrix.csv` rows F06, F08, F33; register V1003; [`src/network/http.c`](../../src/network/http.c) | tracked in [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |
| No typed evidence record or test receipt is produced by CI | [`.github/workflows/ci.yml`](../../.github/workflows/ci.yml) emits CTest console output only; ADR-208; EC06 | [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |
| Releases attach no EC07 component manifest or provenance | `release.yml` job `create-release`; contract index EC07 | EI27, [.github#60](https://github.com/embeddedos-org/.github/issues/60) |
| The bookmarks file is named `bookmarks.json` but holds a line-oriented text format | `bookmarks_path` in [`src/browser/browser.c`](../../src/browser/browser.c); `eb_bm_save` in [`src/ui/bookmark.c`](../../src/ui/bookmark.c) | [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |

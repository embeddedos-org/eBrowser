# eBrowser: Component design

- Status: Proposed
- Last verified against: master at c20e17c
- Organisation design: EoS v10.2.1 (`.github/docs/ecosystem/`)

## Component table

Each component is a CMake library target. Ownership: the repository has a single default rule in [`CODEOWNERS`](../../CODEOWNERS) (`*`), so every component is owned by the eBrowser maintainers; the backlog names the EI24 owner role "eBrowser maintainers" with backup owner TBD at G0.

| Component (target) | Path | Responsibility | In browser link line |
| --- | --- | --- | --- |
| `eBrowser_engine` | [`src/engine/`](../../src/engine/) | DOM, HTML tokenizer and parser, CSS parser and style resolution, block, inline and flex layout, SVG parser; JavaScript and GPU stubs | Yes |
| `eBrowser_render` | [`src/render/render.c`](../../src/render/render.c) | Paints the layout box tree onto an LVGL object | Yes |
| `eBrowser_network` | [`src/network/`](../../src/network/) | URL parser, HTTP/1.1 GET and POST, in-memory cache, cookie jar | Yes |
| `eBrowser_input` | [`src/input/input.c`](../../src/input/input.c) | Callback-based input events | Yes |
| `eBrowser_security` | [`src/security/`](../../src/security/) | Crypto helpers, TLS context over mbedTLS, CSP and XSS helpers, secure key-value store, permission records | Yes |
| `eb_privacy` | [`src/privacy/`](../../src/privacy/) | Privacy modes, URL cleaning, referrer policy, tracker blocker; compiles `src/security/anti_fingerprint/anti_fingerprint.c` into the same library | Yes |
| `eb_ui` | [`src/ui/`](../../src/ui/) | Tab manager, bookmarks, downloads, DevTools records, reader mode, themes | Yes |
| `eBrowser_telemetry` | [`src/telemetry/`](../../src/telemetry/) | Levelled logger with a callback hook, counters for parse, layout, render and network time | Yes, through `eb_ui` |
| `eBrowser_platform` | [`platform/platform.c`](../../platform/platform.c) | Platform detection, tick, sleep, allocation, file read | Yes |
| `eBrowser_browser` | [`src/browser/`](../../src/browser/) | Browser shell: toolbar, omnibox, tabs, history, bookmarks bar, menus, `about:` and `chrome://` pages, settings page, fallback page | Is the shell |
| `eb_sandbox` | [`src/security/sandbox/`](../../src/security/sandbox/) | Sandbox profile data structures and calls | No (standalone, tested by `test_sandbox`) |
| `eb_memory_safety` | [`src/security/memory/`](../../src/security/memory/) | Guarded allocation helpers | No (standalone, tested by `test_memory_safety`) |
| `eb_firewall` | [`src/security/firewall/`](../../src/security/firewall/) | Domain and rule list matching | No (standalone, tested by `test_firewall`) |
| `eb_anti_fingerprint` | [`src/security/anti_fingerprint/`](../../src/security/anti_fingerprint/) | Anti-fingerprinting levels | Source is linked through `eb_privacy`; the separate target is used by `test_anti_fingerprint` |
| `eb_dns_security` | [`src/security/dns/`](../../src/security/dns/) | DNS mode, server list and cache records | No (standalone, no CTest test registered) |
| `eb_extensions` | [`src/extensions/extension.c`](../../src/extensions/extension.c) | WebExtensions-style manifest parsing, match patterns, storage, ports, alarms, menus | No (standalone, tested by `test_extension`) |
| `eb_perf` | [`src/perf/perf.c`](../../src/perf/perf.c) | Thread pool and LRU cache | No (standalone, tested by `test_perf_cache`) |
| `eBrowser_plugin` | [`src/plugin/plugin.c`](../../src/plugin/plugin.c) | Plugin registry and dispatch | No (used by `test_modules`) |
| Ports | [`port/sdl2/`](../../port/sdl2/), [`port/eos/`](../../port/eos/), [`port/web/`](../../port/web/) | Entry points and the main loop for each target | Link `eBrowser_browser` |

The "In browser link line" column is read from [`src/browser/CMakeLists.txt`](../../src/browser/CMakeLists.txt) and [`port/CMakeLists.txt`](../../port/CMakeLists.txt); the test links are in [`tests/CMakeLists.txt`](../../tests/CMakeLists.txt).

## Public interfaces

- **Headers.** 41 public headers in [`include/ebrowser/`](../../include/ebrowser/). Sources include them as `eBrowser/...`; `include/eBrowser` is a symlink to this directory in the git index (mode 120000, `git ls-files -s include/eBrowser`), and several workflows also create it with `ln -sf ebrowser include/eBrowser` ([`.github/workflows/nightly.yml`](../../.github/workflows/nightly.yml)).
- **Shell API.** [`include/ebrowser/browser.h`](../../include/ebrowser/browser.h): `eb_browser_init`, `eb_browser_navigate`, `eb_browser_back`, `eb_browser_forward`, `eb_browser_reload`, `eb_browser_home`, tab functions and UI toggles; fixed limits of 16 tabs, 256 history entries and 2,048-byte URLs.
- **Engine API.** `eb_html_parse` ([`html_parser.h`](../../include/ebrowser/html_parser.h)), `eb_css_parse` and `eb_css_resolve_style` ([`css_parser.h`](../../include/ebrowser/css_parser.h)), `eb_layout_build` and `eb_layout_compute` ([`layout.h`](../../include/ebrowser/layout.h)), `eb_render_paint` ([`render.h`](../../include/ebrowser/render.h)).
- **Network API.** `eb_http_get`, `eb_http_post`, `eb_http_response_free` ([`http.h`](../../include/ebrowser/http.h)).
- **EoS embedding API.** `eBrowser_eos_main`, `eBrowser_eos_tick`, `eBrowser_eos_deinit` in [`port/eos/main_eos.c`](../../port/eos/main_eos.c), documented in [`docs/platform-guide.md`](../../docs/platform-guide.md). There is no header for these three functions in `include/ebrowser/`.

## Component diagram

```mermaid
flowchart TB
  subgraph ports["Ports"]
    sdl2["port/sdl2 (eBrowser exe)"]
    eosport["port/eos (eBrowser_eos lib)"]
    webport["port/web (eBrowser_web)"]
  end
  browser["eBrowser_browser (src/browser)"]
  sdl2 --> browser
  eosport --> browser
  webport --> browser
  browser --> engine["eBrowser_engine"]
  browser --> render["eBrowser_render"]
  browser --> network["eBrowser_network"]
  browser --> input["eBrowser_input"]
  browser --> platform["eBrowser_platform"]
  browser --> ui["eb_ui"]
  browser --> security["eBrowser_security"]
  browser --> privacy["eb_privacy (incl. anti_fingerprint.c)"]
  render --> engine
  network --> security
  ui --> telemetry["eBrowser_telemetry"]
  security --> mbedtls["mbedTLS"]
  render --> lvgl["LVGL"]
  subgraph standalone["Built and tested, not in the browser link line"]
    sandbox["eb_sandbox"]
    memory["eb_memory_safety"]
    firewall["eb_firewall"]
    dns["eb_dns_security"]
    ext["eb_extensions"]
    perf["eb_perf"]
    plugin["eBrowser_plugin"]
  end
```

## Extension points

- **CMake feature options** select modules at configure time ([`CMakeLists.txt`](../../CMakeLists.txt)). `eBrowser_BUILD_JS` and `eBrowser_BUILD_FIREWALL` are declared but not used (README "Build modules").
- **Logger callback.** `eb_log_set_callback` lets an embedder route log lines ([`include/ebrowser/logger.h`](../../include/ebrowser/logger.h)).
- **Plugin registry.** `eb_plugin_register` and `eb_plugin_dispatch` ([`include/ebrowser/plugin.h`](../../include/ebrowser/plugin.h)); not linked into the shell.
- **Extensions.** `eb_ext_install` reads an extension manifest from a directory ([`src/extensions/extension.c`](../../src/extensions/extension.c)); not linked into the shell.
- **Platform layer.** A new target adds a branch to [`platform/platform.c`](../../platform/platform.c) and an entry point under `port/`.
- **Tracker filter lists.** `eb_tb_load_filterlist` loads a filter file ([`src/privacy/tracker_blocker.c`](../../src/privacy/tracker_blocker.c)).

## Current state

- Every module listed in the README "Build modules" table exists as a CMake target, and 25 CTest tests link those targets ([`tests/CMakeLists.txt`](../../tests/CMakeLists.txt)).
- No CTest test or fuzz harness calls `eb_browser_init`, `eb_http_get`, `eb_render_init` or `eb_store_init` (`rg` over `tests/` and `fuzz/` at `c20e17c`). The README states that the HTTP client and secure storage are not unit-tested.
- The download manager's progress is simulated: the comment at [`src/ui/download.c`](../../src/ui/download.c) line 100 reads "Simulate progress - in production this reads from HTTP stream". The README lists downloads as "Implemented, unit-tested".
- `test_emulation_simulation.c` and `test_performance_benchmarks.c` exist in [`tests/`](../../tests/) but are not registered in `tests/CMakeLists.txt`.

## Target state (v10.2.1)

- The sandbox, firewall and DNS libraries are either linked into the browser binary with tests or removed (EI24 acceptance criterion 2).
- Isolation boundaries are verified by automated negative tests on each supported platform (EI24 acceptance criterion 3).
- The JavaScript subprojects are split or documented as separate products (EI24 acceptance criterion 4).
- As a Z3 component, any parser, extension or plugin surface runs under the Z3 admission rules: separate identity, allowlist, no ambient credentials, budgets and boundary tests (architecture.md §5.3, EI14 criteria referenced there).

## Gaps

| Gap | Evidence | Tracked by |
| --- | --- | --- |
| Sandbox, firewall and DNS libraries are built and tested as standalone targets and are not in the browser link line | [`src/browser/CMakeLists.txt`](../../src/browser/CMakeLists.txt), [`port/CMakeLists.txt`](../../port/CMakeLists.txt), [`CMakeLists.txt`](../../CMakeLists.txt) `eBrowser_BUILD_SANDBOX` block | EI24, [eBrowser#123](https://github.com/embeddedos-org/eBrowser/issues/123) |
| Browser shell, renderer, HTTP client and secure store have no automated test | `rg "eb_browser_init\|eb_http_get\|eb_render_init\|eb_store_init" tests fuzz` returns nothing; README "Status" table | [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |
| README lists downloads as implemented while transfer progress is simulated | [`src/ui/download.c`](../../src/ui/download.c) line 100; [`README.md`](../../README.md) "Status" table | [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |
| Older architecture page differs from the code (for example "Tab bar supporting up to 8 tabs" against `EB_BROWSER_MAX_TABS 16`; no mention of privacy, security, UI or extension modules) | [`docs/architecture.md`](../../docs/architecture.md); [`include/ebrowser/browser.h`](../../include/ebrowser/browser.h) | [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |
| EoS embedding functions have no public header | [`port/eos/main_eos.c`](../../port/eos/main_eos.c); no matching declaration in [`include/ebrowser/`](../../include/ebrowser/) | [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |

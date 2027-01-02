# eBrowser: Component design

- Status: Proposed
- Last verified against: master at c20e17c
- Organisation design: EoS v10.2.1 (`.github/docs/ecosystem/`)

## Component table

Each C component is a CMake library target. Ownership: the repository has a single default rule in [`CODEOWNERS`](../../CODEOWNERS) (`*`), so every component is owned by the eBrowser maintainers; the backlog names the EI24 owner role "eBrowser maintainers" with backup owner TBD at G0. Section numbers in the last column point to the subsystem subsections below.

| Component (target) | Path | Responsibility | In browser link line | Subsection |
| --- | --- | --- | --- | --- |
| `eBrowser_engine` | [`src/engine/`](../../src/engine/) | DOM, HTML tokenizer and parser, CSS parser and style resolution, block, inline, table and flex layout, SVG parser; JavaScript and GPU stubs | Yes | 1 |
| `eBrowser_render` | [`src/render/render.c`](../../src/render/render.c) | Paints the layout box tree onto an LVGL canvas | Yes | 2 |
| `eBrowser_network` | [`src/network/`](../../src/network/) | URL parser, HTTP/1.1 GET and POST, in-memory cache, cookie jar | Yes | 3 |
| `eBrowser_input` | [`src/input/input.c`](../../src/input/input.c) | Callback-based input events | Yes | 4 |
| `eBrowser_security` | [`src/security/`](../../src/security/) | Crypto helpers, TLS context over mbedTLS, CSP, XSS, CORS and header helpers, secure key-value store, permission records | Yes | 5 |
| `eb_sandbox` | [`src/security/sandbox/`](../../src/security/sandbox/) | Sandbox profile data structures and calls | No (standalone, tested by `test_sandbox`) | 6 |
| `eb_memory_safety` | [`src/security/memory/`](../../src/security/memory/) | Guarded allocation helpers and pools | No (standalone, tested by `test_memory_safety`) | 7 |
| `eb_firewall` | [`src/security/firewall/`](../../src/security/firewall/) | Domain, wildcard, CIDR and rate-limit rule matching | No (standalone, tested by `test_firewall`) | 8 |
| `eb_anti_fingerprint` | [`src/security/anti_fingerprint/`](../../src/security/anti_fingerprint/) | Anti-fingerprinting levels | Source is linked through `eb_privacy`; the separate target is used by `test_anti_fingerprint` | 9 |
| `eb_dns_security` | [`src/security/dns/`](../../src/security/dns/) | DNS mode, server list and cache records | No (standalone, no CTest test registered) | 10 |
| `eb_privacy` | [`src/privacy/`](../../src/privacy/) | Privacy modes, URL cleaning, referrer policy, privacy headers, tracker blocker; compiles `src/security/anti_fingerprint/anti_fingerprint.c` into the same library | Yes | 11 |
| `eb_ui` | [`src/ui/`](../../src/ui/) | Tab manager, bookmarks, downloads, DevTools records, reader mode, themes | Yes | 12 |
| `eBrowser_telemetry` | [`src/telemetry/`](../../src/telemetry/) | Levelled logger with a callback hook, timing counters | Yes, through `eb_ui` | 13 |
| `eBrowser_browser` | [`src/browser/`](../../src/browser/) | Browser shell: toolbar, omnibox, tabs, history, bookmarks bar, menus, `about:` and `chrome://` pages, settings page, fallback page | Is the shell | 14 |
| `eb_extensions` | [`src/extensions/extension.c`](../../src/extensions/extension.c) | WebExtensions-style manifest parsing, match patterns, storage, ports, alarms, menus | No (standalone, tested by `test_extension`) | 15 |
| `eb_perf` | [`src/perf/perf.c`](../../src/perf/perf.c) | Thread pool, LRU cache, compression dispatch, prefetch queue, HTTP/2 records, timing | No (standalone, tested by `test_perf_cache`) | 16 |
| `eBrowser_plugin` | [`src/plugin/plugin.c`](../../src/plugin/plugin.c) | Plugin registry and hook dispatch | No (used by `test_modules`) | 17 |
| `eBrowser_platform` | [`platform/platform.c`](../../platform/platform.c) | Platform detection, tick, sleep, allocation, file read | Yes | 18 |
| Ports | [`port/sdl2/`](../../port/sdl2/), [`port/eos/`](../../port/eos/), [`port/web/`](../../port/web/) | Entry points and the main loop for each target | Link `eBrowser_browser` | 19 |

The "In browser link line" column is read from [`src/browser/CMakeLists.txt`](../../src/browser/CMakeLists.txt) and [`port/CMakeLists.txt`](../../port/CMakeLists.txt); the test links are in [`tests/CMakeLists.txt`](../../tests/CMakeLists.txt). Non-library subsystems (headers, tests, CI, packaging, JavaScript products, documents) are subsections 20 to 35.

## Public interfaces

- **Headers.** 41 public headers in [`include/ebrowser/`](../../include/ebrowser/) (subsection 20). Sources include them as `eBrowser/...`; `include/eBrowser` is a symlink to this directory in the git index (mode 120000, `git ls-files -s include/eBrowser`), and several workflows and [`enterprise/docker/Dockerfile`](../../enterprise/docker/Dockerfile) also create it with `ln -sf ebrowser include/eBrowser`.
- **Shell API.** [`include/ebrowser/browser.h`](../../include/ebrowser/browser.h): `eb_browser_init`, `eb_browser_deinit`, `eb_browser_navigate`, `eb_browser_back`, `eb_browser_forward`, `eb_browser_reload`, `eb_browser_home`, `eb_browser_new_tab`, `eb_browser_new_incognito_tab`, `eb_browser_close_tab`, `eb_browser_switch_tab`, `eb_browser_next_tab`, `eb_browser_prev_tab`, `eb_browser_set_status`, `eb_browser_focus_omnibox`, `eb_browser_zoom_in`, `eb_browser_zoom_out` and the `eb_browser_toggle_*` functions (bookmarks bar, bookmark current page, downloads panel, DevTools, reader mode); fixed limits `EB_BROWSER_MAX_TABS 16`, `EB_BROWSER_MAX_HISTORY 256` and `EB_BROWSER_MAX_URL 2048`.
- **Engine API.** `eb_html_parse` ([`html_parser.h`](../../include/ebrowser/html_parser.h)), `eb_css_parse` and `eb_css_resolve_style` ([`css_parser.h`](../../include/ebrowser/css_parser.h)), `eb_layout_build` and `eb_layout_compute` ([`layout.h`](../../include/ebrowser/layout.h)), `eb_render_paint` ([`render.h`](../../include/ebrowser/render.h)).
- **Network API.** `eb_http_get`, `eb_http_post`, `eb_http_response_free` ([`http.h`](../../include/ebrowser/http.h)).
- **EoS embedding API.** `eBrowser_eos_main`, `eBrowser_eos_tick`, `eBrowser_eos_deinit` in [`port/eos/main_eos.c`](../../port/eos/main_eos.c), documented in [`docs/platform-guide.md`](../../docs/platform-guide.md). There is no header for these three functions in `include/ebrowser/`.
- **Name collisions in the public headers.** [`cache.h`](../../include/ebrowser/cache.h) and [`perf.h`](../../include/ebrowser/perf.h) both declare `eb_cache_init`, `eb_cache_put`, `eb_cache_get` and `eb_cache_evict_lru` with different signatures, implemented in [`src/network/cache.c`](../../src/network/cache.c) and [`src/perf/perf.c`](../../src/perf/perf.c). [`permissions.h`](../../include/ebrowser/permissions.h) and [`extension.h`](../../include/ebrowser/extension.h) both define the enumerators `EB_PERM_NOTIFICATIONS` and `EB_PERM_STORAGE`. Neither pair can be included in one translation unit (see Gaps).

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

## Subsystems

Every top-level subsystem found by `git ls-tree -r --name-only c20e17c` has a subsection here (template rule 9). Tests are named by their CTest name in [`tests/CMakeLists.txt`](../../tests/CMakeLists.txt).

### 1. `src/engine/`: document engine

- **Target:** `eBrowser_engine` (static), sources `dom.c`, `html_parser.c`, `css_parser.c`, `layout.c`, `svg_parser.c`, `gpu_renderer.c`, `js_engine.c` ([`src/engine/CMakeLists.txt`](../../src/engine/CMakeLists.txt)).
- **Responsibility:** turn HTML text into a DOM, parse `<style>` text into rules, resolve a computed style per node and lay out a box tree.
- **Public interface:** DOM (`eb_dom_create_document`, `eb_dom_create_element`, `eb_dom_append_child`, `eb_dom_find_by_tag`, `eb_dom_find_by_id`, `eb_dom_find_all_by_class`, `eb_dom_get_inner_text`, `eb_dom_clone_node`, `eb_dom_destroy`, [`dom.h`](../../include/ebrowser/dom.h)); tokenizer and parser (`eb_tokenizer_init`, `eb_tokenizer_next`, `eb_html_parse`, `eb_html_is_void_element`, token kinds `EB_TOK_DOCTYPE` to `EB_TOK_COMMENT`); CSS (`eb_css_init_stylesheet`, `eb_css_parse`, `eb_css_default_style`, `eb_css_parse_color`, `eb_css_compute_specificity`, `eb_css_resolve_style`, `eb_css_resolve_style_inherited`, `eb_css_apply_inline_style`); layout (`eb_layout_init`, `eb_layout_build`, `eb_layout_compute`, `eb_layout_print`); SVG (`eb_svg_parse`, [`svg.h`](../../include/ebrowser/svg.h)); stubs `eb_js_*` ([`js_engine.h`](../../include/ebrowser/js_engine.h)) and `eb_gpu_*` ([`gpu_renderer.h`](../../include/ebrowser/gpu_renderer.h)).
- **Internal structure:** fixed-capacity structures: `EB_DOM_MAX_CHILDREN 64`, `EB_DOM_MAX_ATTRS 16`, `EB_DOM_MAX_TEXT_LEN 4096` ([`dom.h`](../../include/ebrowser/dom.h)); `EB_CSS_MAX_RULES 64`, `EB_CSS_MAX_PROPERTIES 32` per rule ([`css_parser.h`](../../include/ebrowser/css_parser.h)); `EB_LAYOUT_MAX_BOXES 512` ([`layout.h`](../../include/ebrowser/layout.h)). Display values `EB_DISPLAY_BLOCK`, `INLINE`, `INLINE_BLOCK`, `NONE`, `FLEX`, `TABLE`, `TABLE_ROW`, `TABLE_CELL`, `LIST_ITEM`; `layout.c` has `build_tree`, `compute_box`, `compute_table` and `compute_flex`. `svg_parser.c` recognises `rect`, `circle`, `ellipse`, `line`, `polyline`, `polygon` and `path`. `js_engine.c` records timers and extracts `console.log(...)` text; it has no interpreter. `gpu_renderer.c` reports `eb_gpu_is_available` false and initialises only the `EB_GPU_BACKEND_NONE` backend.
- **Dependencies:** C standard library only; no LVGL.
- **Tests:** `test_dom`, `test_html_parser`, `test_css_parser`, `test_layout`, `test_layout_flex`, `test_svg`, `test_modules`; fuzz harnesses `fuzz_html_parser` and `fuzz_css_parser` (subsection 24).

```mermaid
flowchart LR
  html["HTML bytes"] --> tok["eb_tokenizer_next"]
  tok --> parse["eb_html_parse"]
  parse --> dom["eb_dom_node_t tree"]
  styletext["style element text"] --> cssp["eb_css_parse"]
  cssp --> ss["eb_stylesheet_t (max 64 rules)"]
  dom --> build["eb_layout_build"]
  ss --> build
  build --> boxes["eb_layout_box_t tree (max 512)"]
  boxes --> compute["eb_layout_compute: block, inline, table, flex"]
  svg["SVG text"] --> svgp["eb_svg_parse"]
  js["js_engine.c (stub)"]
  gpu["gpu_renderer.c (stub)"]
```

### 2. `src/render/`: canvas painter

- **Target:** `eBrowser_render` (static), links `eBrowser_engine` and `lvgl` ([`src/render/CMakeLists.txt`](../../src/render/CMakeLists.txt)).
- **Responsibility:** paint a computed box tree into the page area.
- **Public interface:** `eb_render_init`, `eb_render_clear`, `eb_render_paint`, `eb_render_deinit` ([`render.h`](../../include/ebrowser/render.h)).
- **Internal structure:** `eb_render_init` allocates a pixel buffer of width by height `lv_color_t` and binds it to an `lv_canvas` object; painting uses `lv_canvas_init_layer` and LVGL rectangle draw descriptors ([`src/render/render.c`](../../src/render/render.c)). The shell calls it with a fixed 1200 by 600 page (`render_html` in [`src/browser/browser.c`](../../src/browser/browser.c)).
- **Dependencies:** LVGL, `eBrowser_engine`.
- **Tests:** none registered; `eb_render_init` is not called from `tests/` or `fuzz/`.

### 3. `src/network/`: URL, HTTP/1.1, cache and cookies

- **Target:** `eBrowser_network` (static), sources `http.c`, `url.c`, `cache.c`, `cookies.c`; links `eBrowser_security` privately and `ws2_32` on Windows ([`src/network/CMakeLists.txt`](../../src/network/CMakeLists.txt)).
- **Responsibility:** parse and resolve URLs, fetch a resource with one blocking request per call, keep an in-memory cache and cookie jar.
- **Public interface:** `eb_url_parse`, `eb_url_to_string`, `eb_url_resolve`, `eb_url_default_port` ([`url.h`](../../include/ebrowser/url.h)); `eb_http_get`, `eb_http_post`, `eb_http_response_free` ([`http.h`](../../include/ebrowser/http.h)); `eb_cache_init`, `eb_cache_get`, `eb_cache_put`, `eb_cache_invalidate`, `eb_cache_evict_lru`, `eb_cache_clear` ([`cache.h`](../../include/ebrowser/cache.h)); `eb_cookie_jar_parse_set_cookie`, `eb_cookie_jar_get_for_url`, `eb_cookie_jar_set`, `eb_cookie_jar_remove`, `eb_cookie_jar_purge_expired`, `eb_cookie_jar_count` ([`cookies.h`](../../include/ebrowser/cookies.h)).
- **Internal structure:** `http.c` resolves the host with `getaddrinfo` (IPv4), connects, optionally wraps the socket with `eb_tls_init`, `eb_tls_set_hostname` and `eb_tls_handshake`, sends `GET` or `POST` with `HTTP/1.1`, `User-Agent: eBrowser/0.1` and `Connection: close`, reads into 8,192-byte chunks (`HTTP_BUF_SIZE`) and parses status, headers and body. On `eBrowser_PLATFORM_EOS` and `eBrowser_PLATFORM_WEB` the socket helpers are compiled to return `EB_INVALID_SOCKET` ([`src/network/http.c`](../../src/network/http.c)). Limits: `EB_URL_MAX_FULL 2048` ([`url.h`](../../include/ebrowser/url.h)), `EB_CACHE_MAX_ENTRIES 128` ([`cache.h`](../../include/ebrowser/cache.h)), `EB_COOKIE_JAR_SIZE 128` ([`cookies.h`](../../include/ebrowser/cookies.h)). The shell calls only `eb_http_get` and `eb_http_response_free`; the cache and cookie jar are not called from `src/browser/` (`rg` at `c20e17c`).
- **Dependencies:** `eBrowser_security` (TLS), POSIX sockets or Winsock.
- **Tests:** `test_url`; `test_modules` exercises the cache; fuzz harness `fuzz_url_parser`. No test calls `eb_http_get`.

### 4. `src/input/`: input callbacks

- **Target:** `eBrowser_input` (static).
- **Responsibility:** dispatch pointer and keyboard events to one registered callback.
- **Public interface:** `eb_input_init`, `eb_input_deinit`, `eb_input_register_callback`, `eb_input_process`; event kinds `EB_INPUT_POINTER`, `EB_INPUT_KEYBOARD` and keys `EB_KEY_ENTER` to `EB_KEY_END` ([`input.h`](../../include/ebrowser/input.h)).
- **Internal structure:** a single callback and user-data pointer in [`src/input/input.c`](../../src/input/input.c) (36 lines). The SDL2 port feeds LVGL input devices directly and does not call `eb_input_*` (`rg` over `src/browser` and `port`).
- **Dependencies:** none.
- **Tests:** `test_input`.

### 5. `src/security/` (core): crypto, TLS, content helpers, storage, permissions

- **Target:** `eBrowser_security` (static), sources `crypto.c`, `tls.c`, `security.c`, `secure_storage.c`, `permissions.c`; links `mbedtls`, `mbedcrypto`, `mbedx509` and defines `EB_USE_MBEDTLS=1` when `eBrowser_USE_MBEDTLS` is on ([`src/security/CMakeLists.txt`](../../src/security/CMakeLists.txt)).
- **Responsibility:** provide TLS to the HTTP client, content-policy helpers, an encrypted key-value store used by the settings page, and per-origin permission records.
- **Public interface:** crypto (`eb_sha256`, `eb_hmac_sha256`, `eb_aes128_cbc_encrypt`, `eb_aes128_cbc_decrypt`, `eb_crypto_random_bytes`, `eb_crypto_constant_time_compare`, `eb_crypto_secure_zero`, `eb_crypto_base64_encode`, `eb_crypto_pbkdf2_sha256`, [`crypto.h`](../../include/ebrowser/crypto.h)); TLS (`eb_tls_config_default`, `eb_tls_init`, `eb_tls_set_hostname`, `eb_tls_handshake`, `eb_tls_read`, `eb_tls_write`, `eb_tls_verify_certificate`, `eb_cert_validate_chain`, `eb_cert_hostname_match`, `eb_cert_status_string`, `eb_tls_session_save`, `eb_tls_session_load`, [`tls.h`](../../include/ebrowser/tls.h)); content helpers (`eb_csp_parse`, `eb_csp_allows_source`, `eb_xss_scan_html`, `eb_xss_sanitize_html`, `eb_security_check_url`, `eb_security_is_mixed_content`, `eb_cors_is_allowed`, `eb_security_headers_parse`, `eb_cookie_should_send`, [`security.h`](../../include/ebrowser/security.h)); storage (`eb_store_init`, `eb_store_open`, `eb_store_put_string`, `eb_store_get_string`, `eb_store_save`, `eb_store_load`, `eb_store_status_string`, [`secure_storage.h`](../../include/ebrowser/secure_storage.h)); permissions (`eb_permissions_init`, `eb_permissions_query`, `eb_permissions_request`, `eb_permissions_revoke`, [`permissions.h`](../../include/ebrowser/permissions.h)).
- **Internal structure:** `tls.c` is the only file in `src/security/` that calls mbedTLS (`rg mbedtls src/security/*.c`); `eb_tls_config_default` fills the default TLS configuration ([`src/security/tls.c`](../../src/security/tls.c)). The store holds up to `EB_STORE_MAX_ENTRIES 256` entries of `EB_STORE_MAX_VALUE 4096` bytes, each holding an encrypted value with its metadata and timestamps ([`secure_storage.h`](../../include/ebrowser/secure_storage.h)). Permission records cover camera, microphone, geolocation, notifications, clipboard and storage with states prompt, granted and denied.
- **Dependencies:** mbedTLS v3.6.0 (DEPENDENCY-GRAPH).
- **Tests:** `test_crypto`, `test_tls`, `test_security`, `test_modules`; fuzz harness `fuzz_xss`. No test calls `eb_store_init`.

```mermaid
flowchart LR
  http["eb_http_get (src/network)"] --> tlsapi["eb_tls_* (tls.c)"]
  tlsapi --> mbed["mbedTLS ssl, x509, crypto"]
  settings["settings_page.c"] --> store["eb_store_* (secure_storage.c)"]
  store --> crypto["crypto helpers (crypto.c)"]
  content["eb_csp_*, eb_xss_*, eb_cors_* (security.c)"]
  perms["eb_permissions_* (permissions.c)"]
  tests["test_crypto, test_tls, test_security"] -.-> crypto
  tests -.-> tlsapi
  tests -.-> content
```

### 6. `src/security/sandbox/`: sandbox profiles

- **Target:** `eb_sandbox`; not linked by `eBrowser_browser` or any port.
- **Responsibility:** sandbox profile records (`EB_SANDBOX_RENDERER`, `NETWORK`, `EXTENSION`, `GPU_PROC`, `PLUGIN`, `STRICT`, `CUSTOM`) and capability flags (`EB_CAP_NETWORK` to `EB_CAP_GEOLOCATION`) ([`sandbox.h`](../../include/ebrowser/sandbox.h)).
- **Public interface:** `eb_sandbox_init`, `eb_sandbox_apply_profile`, `eb_sandbox_set_caps`, `eb_sandbox_add_path`, `eb_sandbox_activate`, `eb_sandbox_add_seccomp`, `eb_sandbox_install_seccomp`, `eb_sandbox_create_ns`, `eb_sandbox_drop_privs`, `eb_sandbox_enforce_wxorx`, `eb_sandbox_alloc_guarded`, `eb_sandbox_free_guarded`, `eb_sandbox_set_violation_cb`, `eb_sandbox_destroy`.
- **Internal structure:** one source file, [`src/security/sandbox/sandbox.c`](../../src/security/sandbox/sandbox.c). The README states the module is experimental and is not a security boundary; this set makes no isolation claim for it (SECURITY-ARCHITECTURE).
- **Dependencies:** C library and platform headers.
- **Tests:** `test_sandbox`; release-gating subset in `release.yml`.

### 7. `src/security/memory/`: guarded allocation

- **Target:** `eb_memory_safety`; not in the browser link line.
- **Public interface:** `eb_mem_safety_init`, `eb_mem_safety_set_limit`, `eb_mem_alloc`, `eb_mem_calloc`, `eb_mem_realloc`, `eb_mem_free`, `eb_mem_strdup`, `eb_mem_pool_create`, `eb_mem_pool_alloc`, `eb_mem_pool_free`, `eb_mem_pool_destroy`, `eb_mem_check_canaries`, `eb_mem_detect_leaks`, `eb_mem_get_stats`, `eb_mem_secure_zero` ([`memory_safety.h`](../../include/ebrowser/memory_safety.h)).
- **Internal structure:** one source file, [`src/security/memory/memory_safety.c`](../../src/security/memory/memory_safety.c). No browser source allocates through it (`rg eb_mem_alloc src/browser src/engine`).
- **Dependencies:** C library.
- **Tests:** `test_memory_safety`; used by `benchmark`, `load_test_combined` and `perf_regression`.

### 8. `src/security/firewall/`: rule matching

- **Target:** `eb_firewall`; not in the browser link line.
- **Public interface:** `eb_fw_init`, `eb_fw_add_rule`, `eb_fw_block_domain`, `eb_fw_unblock_domain`, `eb_fw_is_blocked`, `eb_fw_load_blocklist`, `eb_fw_check`, `eb_fw_add_rate_limit`, `eb_fw_check_rate`, `eb_fw_wildcard_match`, `eb_fw_cidr_match`, `eb_fw_get_stats` ([`firewall.h`](../../include/ebrowser/firewall.h)).
- **Internal structure:** actions `EB_FW_ALLOW`, `BLOCK`, `LOG`, `THROTTLE`, `UPGRADE_HTTPS`; match kinds exact, wildcard, CIDR and port range; up to `EB_FW_MAX_RULES 512` rules and `EB_FW_MAX_BLOCKLIST 2048` domains ([`src/security/firewall/firewall.c`](../../src/security/firewall/firewall.c)).
- **Dependencies:** C library.
- **Tests:** `test_firewall`; fuzz harness `fuzz_firewall`.

### 9. `src/security/anti_fingerprint/`: fingerprinting levels

- **Target:** `eb_anti_fingerprint` (test only); the same source is compiled into `eb_privacy` ([`src/privacy/CMakeLists.txt`](../../src/privacy/CMakeLists.txt)).
- **Public interface:** `eb_afp_init`, `eb_afp_set_level`, `eb_afp_inject_canvas_noise`, `eb_afp_should_block_canvas_read`, `eb_afp_get_webgl_vendor`, `eb_afp_get_webgl_renderer`, `eb_afp_jitter_time`, `eb_afp_is_font_allowed`, `eb_afp_get_ua`, `eb_afp_randomize_ua`, `eb_afp_get_screen`, `eb_afp_calculate_score` ([`anti_fingerprint.h`](../../include/ebrowser/anti_fingerprint.h)).
- **Internal structure:** one source file, [`src/security/anti_fingerprint/anti_fingerprint.c`](../../src/security/anti_fingerprint/anti_fingerprint.c); the privacy modes select its level ([`docs/privacy-invariants.md`](../../docs/privacy-invariants.md)).
- **Dependencies:** C library, `libm` (`test_anti_fingerprint` links `m`).
- **Tests:** `test_anti_fingerprint`, `test_privacy_invariants`.

### 10. `src/security/dns/`: DNS records

- **Target:** `eb_dns_security`; not in the browser link line and not linked by any CTest test; linked by `benchmark` only ([`tests/CMakeLists.txt`](../../tests/CMakeLists.txt)).
- **Public interface:** `eb_dns_init`, `eb_dns_set_mode` (`EB_DNS_PLAIN`, `EB_DNS_DOH`, `EB_DNS_DOT`), `eb_dns_add_server`, `eb_dns_resolve`, `eb_dns_resolve_doh`, `eb_dns_cache_lookup`, `eb_dns_cache_insert`, `eb_dns_cache_flush`, `eb_dns_is_rebind_attack` ([`dns_security.h`](../../include/ebrowser/dns_security.h)).
- **Internal structure:** one source file, [`src/security/dns/dns_security.c`](../../src/security/dns/dns_security.c); cache of `EB_DNS_MAX_CACHE 512` records and `EB_DNS_MAX_SERVERS 8` servers. The HTTP client resolves names with `getaddrinfo`, not with this module ([`src/network/http.c`](../../src/network/http.c)).
- **Dependencies:** C library.
- **Tests:** none registered.

### 11. `src/privacy/`: privacy modes and tracker blocker

- **Target:** `eb_privacy`, sources `privacy.c`, `tracker_blocker.c` and `../security/anti_fingerprint/anti_fingerprint.c`.
- **Public interface:** `eb_priv_init`, `eb_priv_set_mode` (`EB_PRIV_NORMAL`, `EB_PRIV_INCOGNITO`, `EB_PRIV_TOR_MODE`), `eb_priv_clean_url`, `eb_priv_is_tracking_param`, `eb_priv_should_allow_cookie`, `eb_priv_apply_referrer`, `eb_priv_inject_headers`, `eb_priv_add_exception` ([`privacy.h`](../../include/ebrowser/privacy.h)); `eb_tb_init`, `eb_tb_load_filterlist`, `eb_tb_parse_filter_line`, `eb_tb_should_block`, `eb_tb_add_custom_filter`, `eb_tb_get_stats` ([`tracker_blocker.h`](../../include/ebrowser/tracker_blocker.h)).
- **Internal structure:** `privacy.c` keeps a built-in list of tracking parameters (`utm_source`, `fbclid`, `gclid` and others) and can emit `DNT: 1` and `Sec-GPC: 1` header lines ([`src/privacy/privacy.c`](../../src/privacy/privacy.c)). `tracker_blocker.c` reads filter lines from a file, with `@@` exception filters, up to `EB_TB_MAX_FILTERS 16384` ([`src/privacy/tracker_blocker.c`](../../src/privacy/tracker_blocker.c)). The shell calls `eb_priv_init`, `eb_priv_set_mode` and `eb_priv_destroy` ([`src/browser/browser.c`](../../src/browser/browser.c)).
- **Dependencies:** C library.
- **Tests:** `test_privacy`, `test_privacy_invariants` (the invariants are documented in [`docs/privacy-invariants.md`](../../docs/privacy-invariants.md)).

### 12. `src/ui/`: browser UI state modules

- **Target:** `eb_ui`, sources `tab_manager.c`, `bookmark.c`, `download.c`, `devtools.c`, `theme.c`, `reader_mode.c`; links `eBrowser_telemetry` publicly ([`src/ui/CMakeLists.txt`](../../src/ui/CMakeLists.txt)).
- **Responsibility:** UI-independent state for tabs, bookmarks, downloads, DevTools, themes and reader mode; no LVGL calls.
- **Public interface:** bookmarks `eb_bm_init`, `eb_bm_add`, `eb_bm_add_folder`, `eb_bm_remove`, `eb_bm_move`, `eb_bm_search`, `eb_bm_save`, `eb_bm_load`, `eb_bm_export_html`, `eb_bm_import_html` ([`bookmark.h`](../../include/ebrowser/bookmark.h)); downloads `eb_dl_init`, `eb_dl_start`, `eb_dl_pause`, `eb_dl_resume`, `eb_dl_cancel`, `eb_dl_retry`, `eb_dl_tick` ([`download.h`](../../include/ebrowser/download.h)); tabs `eb_tabmgr_new`, `eb_tabmgr_close`, `eb_tabmgr_duplicate`, `eb_tabmgr_pin`, `eb_tabmgr_create_group`, `eb_tabmgr_hibernate`, `eb_tabmgr_split`, `eb_tabmgr_reopen_closed`, `eb_tabmgr_search` ([`tab_manager.h`](../../include/ebrowser/tab_manager.h)); DevTools `eb_dt_log`, `eb_dt_record_request`, `eb_dt_inspect_node` ([`devtools.h`](../../include/ebrowser/devtools.h)); reader `eb_reader_can_activate`, `eb_reader_extract` ([`reader_mode.h`](../../include/ebrowser/reader_mode.h)); theme `eb_theme_set_mode`, `eb_theme_apply_light`, `eb_theme_apply_dark`, `eb_theme_get_colors` ([`theme.h`](../../include/ebrowser/theme.h)).
- **Internal structure:** limits `EB_BM_MAX_ITEMS 1024`, `EB_DL_MAX 64`, `EB_TAB_MAX 64` with `EB_TAB_MAX_GROUPS 16` and `EB_TAB_MAX_CLOSED 32`, `EB_DT_MAX_CONSOLE 512`. Bookmarks persist in a line format and export to the Netscape bookmark HTML format (`<!DOCTYPE NETSCAPE-Bookmark-file-1>`, [`src/ui/bookmark.c`](../../src/ui/bookmark.c)). Download progress in `eb_dl_tick` is commented as a simulation ([`src/ui/download.c`](../../src/ui/download.c) line 100). The shell uses bookmarks, downloads, DevTools, reader mode and theme; it keeps its own 16-entry tab array in `eb_browser_t` and does not call `eb_tabmgr_*` (`rg` over `src/browser`).
- **Dependencies:** `eBrowser_telemetry` (logger), `eBrowser_engine` headers for DOM types.
- **Tests:** `test_tab_manager`, `test_bookmark`, `test_download`. No test for DevTools, theme or reader mode.

### 13. `src/telemetry/`: logger and metrics

- **Target:** `eBrowser_telemetry`, sources `logger.c`, `metrics.c`.
- **Public interface:** `eb_log_init`, `eb_log_set_level`, `eb_log_set_callback`, `eb_log_write`, `eb_log_level_name` and macros `EB_LOG_T` to `EB_LOG_F` ([`logger.h`](../../include/ebrowser/logger.h)); `eb_metrics_init`, `eb_metrics_record_parse`, `eb_metrics_record_layout`, `eb_metrics_record_render`, `eb_metrics_record_network`, `eb_metrics_record_js`, `eb_metrics_tick_frame`, `eb_metrics_print` ([`metrics.h`](../../include/ebrowser/metrics.h)).
- **Internal structure:** the logger formats into a 1,024-byte buffer and writes to the callback or to stdout and stderr ([`src/telemetry/logger.c`](../../src/telemetry/logger.c)); metrics are in-process counters only, with no export ([`src/telemetry/metrics.c`](../../src/telemetry/metrics.c)). Nothing leaves the process.
- **Dependencies:** C library.
- **Tests:** `test_modules`.

### 14. `src/browser/`: browser shell

- **Target:** `eBrowser_browser` (static), sources `browser.c` (1,367 lines), `omnibox.c`, `settings_page.c`; links the engine, render, network, input, platform, `eb_ui`, `eBrowser_security`, `eb_privacy` and `lvgl`, plus `shell32` on Windows ([`src/browser/CMakeLists.txt`](../../src/browser/CMakeLists.txt)).
- **Responsibility:** the LVGL user interface and the navigation pipeline.
- **Public interface:** the shell API above; `eb_omnibox_normalize`, `eb_omnibox_has_scheme`, `eb_omnibox_looks_like_url` ([`omnibox.h`](../../include/ebrowser/omnibox.h)); `eb_settings_init`, `eb_settings_get_string`, `eb_settings_set_string`, `eb_settings_get_bool`, `eb_settings_set_bool`, `eb_settings_render` ([`settings_page.h`](../../include/ebrowser/settings_page.h)).
- **Internal structure:** `eb_browser_init` builds the tab strip, toolbar (back, forward, reload, home, omnibox, star, menu), bookmarks bar, page area and status bar. `eb_browser_navigate` sets the privacy mode per tab, records history for non-incognito tabs, routes `chrome://` URLs to `render_chrome_page` (newtab, history, bookmarks, downloads, settings, about, version, extensions), renders built-in HTML for `about:home` and `about:newtab`, and otherwise calls `eb_http_get` and either `render_html` or `show_engine_fallback_page`. The fallback page offers `eb_platform_open_url_in_system_browser`. Bookmarks persist through `persist_bookmarks` and `bookmarks_path`; settings persist through `settings_page.c` keys (DATA-FLOW). The header comment lists the implementation phases A to J ([`src/browser/browser.c`](../../src/browser/browser.c)).
- **Dependencies:** all linked libraries above; LVGL.
- **Tests:** `test_omnibox` compiles `omnibox.c` directly. No test calls `eb_browser_init` or `eb_settings_init`.

```mermaid
flowchart TB
  init["eb_browser_init: tab strip, toolbar, bookmarks bar, page area, status bar"] --> nav["eb_browser_navigate(url)"]
  omni["url_bar_event_cb then eb_omnibox_normalize"] --> nav
  nav --> mode["eb_priv_set_mode per tab"]
  nav --> hist["history[256] unless incognito"]
  nav -->|"chrome://"| chrome["render_chrome_page"]
  nav -->|"about:home, about:newtab"| home["render_html(s_home_html)"]
  nav -->|"other"| get["eb_http_get"]
  get -->|"HTML"| rh["render_html: parse, reader mode or layout and paint"]
  get -->|"non-HTML or error"| fb["show_engine_fallback_page"]
  fb --> sys["eb_platform_open_url_in_system_browser"]
  rh --> dt["eb_dt_record_request when DevTools open"]
  chrome --> settings["eb_settings_render (settings_page.c)"]
  settings --> store["eb_store_* settings.kv"]
  init --> bm["eb_bm_load bookmarks file"]
```

### 15. `src/extensions/`: extension manager

- **Target:** `eb_extensions`; not in the browser link line. The `chrome://extensions` page does not call it (`rg eb_ext_ src/browser`).
- **Public interface:** `eb_ext_mgr_init`, `eb_ext_install`, `eb_ext_uninstall`, `eb_ext_enable`, `eb_ext_disable`, `eb_ext_parse_manifest`, `eb_ext_parse_permission`, `eb_ext_should_inject`, `eb_ext_match_pattern`, `eb_ext_storage_get`, `eb_ext_storage_set`, `eb_ext_connect`, `eb_ext_post_message`, `eb_ext_create_alarm`, `eb_ext_tick_alarms`, `eb_ext_add_menu`, `eb_ext_intercept_request` ([`extension.h`](../../include/ebrowser/extension.h)).
- **Internal structure:** `eb_ext_install` reads `<path>/manifest.json` and parses keys such as `manifest_version` with a key finder ([`src/extensions/extension.c`](../../src/extensions/extension.c)); permission flags `EB_PERM_ACTIVE_TAB` to `EB_PERM_SIDE_PANEL`; limits `EB_EXT_MAX_EXTENSIONS 64`, `EB_EXT_MAX_PORTS 32`, `EB_EXT_MAX_ALARMS 32`. It does not run extension scripts (there is no script interpreter, subsection 1).
- **Dependencies:** C library.
- **Tests:** `test_extension`.

### 16. `src/perf/`: performance helpers

- **Target:** `eb_perf`, links `pthread` on UNIX ([`src/perf/CMakeLists.txt`](../../src/perf/CMakeLists.txt)); not in the browser link line.
- **Public interface:** `eb_threadpool_create`, `eb_threadpool_submit`, `eb_threadpool_wait_all`, `eb_threadpool_destroy`; LRU `eb_cache_init`, `eb_cache_put`, `eb_cache_get`, `eb_cache_remove`, `eb_cache_evict_lru`, `eb_cache_flush`; `eb_detect_encoding`, `eb_decompress`, `eb_compress_data`; `eb_prefetch_init`, `eb_prefetch_add`, `eb_prefetch_tick`, `eb_prefetch_get`; `eb_h2_connect`, `eb_h2_request`, `eb_h2_read_response`, `eb_h2_close`; `eb_perf_start`, `eb_perf_end`, `eb_perf_print` ([`perf.h`](../../include/ebrowser/perf.h)).
- **Internal structure:** the thread pool and LRU cache are implemented. `eb_decompress` copies uncompressed input and returns `-1` for every compressed format. `eb_prefetch_tick` does no network work, and `eb_h2_connect` and `eb_h2_request` fill in connection and stream records without network I/O and report success ([`src/perf/perf.c`](../../src/perf/perf.c) lines 255 to 355).
- **Dependencies:** `pthread`.
- **Tests:** `test_perf_cache` (CTest `TIMEOUT 30`); used by `benchmark`, `http2_server` and `load_test_combined`.

### 17. `src/plugin/`: plugin registry

- **Target:** `eBrowser_plugin` (static); not in the browser link line.
- **Public interface:** `eb_plugin_manager_init`, `eb_plugin_register`, `eb_plugin_unregister`, `eb_plugin_enable`, `eb_plugin_disable`, `eb_plugin_dispatch`, `eb_plugin_find`, `eb_plugin_manager_shutdown`; hooks `EB_HOOK_ON_PAGE_LOAD` to `EB_HOOK_ON_INPUT`; at most `EB_PLUGIN_MAX_PLUGINS 16` ([`plugin.h`](../../include/ebrowser/plugin.h)).
- **Internal structure:** in-process function-pointer table in [`src/plugin/plugin.c`](../../src/plugin/plugin.c); no dynamic loading.
- **Dependencies:** none.
- **Tests:** `test_modules`.

### 18. `platform/`: platform abstraction

- **Target:** `eBrowser_platform` (static) ([`platform/CMakeLists.txt`](../../platform/CMakeLists.txt)).
- **Public interface:** `eb_platform_detect`, `eb_platform_name`, `eb_platform_tick_ms`, `eb_platform_sleep_ms`, `eb_platform_alloc`, `eb_platform_free`, `eb_platform_available_memory`, `eb_platform_file_exists`, `eb_platform_read_file`; `eb_platform_open_url_in_system_browser` is declared here and defined only in [`port/sdl2/platform_open_url.c`](../../port/sdl2/platform_open_url.c) ([`platform.h`](../../include/ebrowser/platform.h)).
- **Internal structure:** compile-time branches for Windows, `eBrowser_PLATFORM_EOS` (marked "EoS platform stubs"; tick returns 0 and sleep does nothing), `eBrowser_PLATFORM_WEB` and POSIX (`clock_gettime(CLOCK_MONOTONIC)`, `usleep`) ([`platform/platform.c`](../../platform/platform.c)).
- **Dependencies:** C library, Windows API on Windows.
- **Tests:** `test_platform` (host branch only).

### 19. `port/`: target entry points

- **Targets:** `eBrowser` executable from `sdl2/main_sdl2.c` and `sdl2/platform_open_url.c`, built only when SDL2 is found and `eBrowser_BUILD_STANDALONE` is on; `eBrowser_eos` static library from `eos/main_eos.c` when the toolchain file name ends in `eos.cmake`; `eBrowser_web` executable from `web/main_web.c` under Emscripten ([`port/CMakeLists.txt`](../../port/CMakeLists.txt)).
- **Responsibility:** create the display and input devices and drive the LVGL loop for one target.
- **Public interface:** `main` (SDL2, Web); `eBrowser_eos_main`, `eBrowser_eos_tick`, `eBrowser_eos_deinit` (EoS); `eb_platform_open_url_in_system_browser` (SDL2).
- **Internal structure:** the SDL2 port reads `EBROWSER_WIDTH`, `EBROWSER_HEIGHT` and `EBROWSER_DARK`, creates an SDL texture with an LVGL flush callback, maps SDL keys to LVGL keys (`sdl_key_to_lv`), handles browser shortcuts in `handle_browser_shortcut` (for example Ctrl+T, Ctrl+W, Ctrl+L, Ctrl+J, Ctrl+Shift+N, Alt+Left, F5) and loops on `SDL_PollEvent`, `lv_timer_handler` and a 5 ms delay ([`port/sdl2/main_sdl2.c`](../../port/sdl2/main_sdl2.c)). The system-browser hand-off uses the operating system's default URL handler (`ShellExecuteA` on Windows, `open` on macOS, `xdg-open` on Linux; [`port/sdl2/platform_open_url.c`](../../port/sdl2/platform_open_url.c)). The EoS and Web ports call `lv_init`, `eb_browser_init` and `eb_browser_home` on the active screen ([`port/eos/main_eos.c`](../../port/eos/main_eos.c), [`port/web/main_web.c`](../../port/web/main_web.c)).
- **Dependencies:** SDL2 (desktop), Emscripten (web), an external EoS toolchain file (not in the repository).
- **Tests:** none; `ci.yml` sets `eBrowser_BUILD_STANDALONE=OFF` in every job, so the pull-request test jobs do not link the `eBrowser` executable ([`.github/workflows/ci.yml`](../../.github/workflows/ci.yml)); only `codeql.yml` compiles it on Linux, for analysis ([`.github/workflows/codeql.yml`](../../.github/workflows/codeql.yml)).

### 20. `include/ebrowser/`: public headers

- **Content:** 41 headers, one per module above plus [`compat.h`](../../include/ebrowser/compat.h); `include/eBrowser` is a git symlink to this directory.
- **Responsibility:** the only declared interface between the libraries and to embedders.
- **Structure:** every library target adds `${CMAKE_SOURCE_DIR}/include` as a public include directory (the subdirectory `CMakeLists.txt` files). There is no versioned API, export macro or installed header set (`rg install( --glob CMakeLists.txt` finds no `install` rule).
- **Tests:** indirectly through the module tests.

### 21. `extern/`: build-time configuration

- **Content:** [`extern/eb_version.h.in`](../../extern/eb_version.h.in) (template for the generated `eb_version.h` from `PROJECT_VERSION`), [`extern/lv_conf.h`](../../extern/lv_conf.h) (LVGL configuration, passed as `LV_CONF_PATH`) and [`extern/lvgl.h`](../../extern/lvgl.h), a minimal stand-in header whose comment says it is for CI builds without the LVGL submodule; no CMake file adds `extern/` to an include path (`rg extern --glob CMakeLists.txt`).
- **Vendored code:** none; `extern/lvgl/` is absent at `c20e17c`, so LVGL is fetched (DEPENDENCY-GRAPH).

### 22. `tests/` (C): CTest suite and tools

- **Content:** 25 CTest tests (named in the subsections above), plus five built tools that are not CTest tests: `benchmark`, `http2_server` (built only where `sys/epoll.h` exists), `load_test`, `load_test_combined` and `perf_regression` ([`tests/CMakeLists.txt`](../../tests/CMakeLists.txt)). `test_emulation_simulation.c` and `test_performance_benchmarks.c` exist but are not registered.
- **Pattern:** each test binary counts passed and failed cases, prints a result line and exits non-zero on failure (for example [`tests/test_dom.c`](../../tests/test_dom.c)).
- **Runs in:** `ci.yml` (all 25), `nightly.yml` (debug and release), `weekly.yml`, `release.yml` (eight named tests), [`enterprise/docker/Dockerfile`](../../enterprise/docker/Dockerfile) (the same eight), `perf-regression.yml` (`perf_regression`).

### 23. `tests/` (Python) and `run_all_tests.py`

- **Content:** [`tests/unit/test_unit_core.py`](../../tests/unit/test_unit_core.py) (24 test functions), and one test function each in [`tests/functional/test_functional_e2e.py`](../../tests/functional/test_functional_e2e.py), [`tests/performance/test_performance_benchmarks.py`](../../tests/performance/test_performance_benchmarks.py) and [`tests/simulation/test_emulation_simulation.py`](../../tests/simulation/test_emulation_simulation.py) (`rg -c "def test_"`). [`run_all_tests.py`](../../run_all_tests.py) runs pytest over the four directories.
- **Relation to the C code:** the README states these tests do not load or call the C code ([`README.md`](../../README.md) "Tests"). No workflow at `c20e17c` runs them (`rg "pytest|run_all_tests" .github/workflows` finds nothing).

### 24. `fuzz/`: libFuzzer harnesses

- **Content:** `fuzz_html_parser`, `fuzz_css_parser`, `fuzz_url_parser`, `fuzz_xss`, `fuzz_firewall`, built with `-fsanitize=fuzzer,address,undefined` when the compiler is Clang or `eBrowser_FORCE_FUZZ` is set, and linked against the engine, network, security, firewall, privacy and extension libraries ([`fuzz/CMakeLists.txt`](../../fuzz/CMakeLists.txt)); seed corpora under [`fuzz/corpus/`](../../fuzz/corpus/) (CSS, HTML, URL).
- **Runs in:** [`.github/workflows/fuzz.yml`](../../.github/workflows/fuzz.yml), weekly or on dispatch, one matrix entry per harness, default 60 seconds per target.

### 25. `.github/`: workflows and repository policy

- **Content:** 16 workflow files, [`.github/PULL_REQUEST_TEMPLATE.md`](../../.github/PULL_REQUEST_TEMPLATE.md) and the root [`CODEOWNERS`](../../CODEOWNERS). Jobs and commands are listed in EXECUTION-FLOW.
- **Structure:** four files are on the organisation allowlist (`ci.yml`, `codeql.yml`, `scorecard.yml`, `release.yml`); the reusable organisation workflow is called only by `linked-issue.yml`, pinned to commit `9c70a24`.

```mermaid
flowchart LR
  pr["pull_request"] --> ci["ci.yml: test, test-macos, build matrix"]
  pr --> codeql["codeql.yml: analyze"]
  pr --> li["linked-issue.yml: .github reusable policy"]
  pr --> aa["auto-assign.yml"]
  pr --> perf["perf-regression.yml"]
  pr --> web["web-app.yml: quality, build, test"]
  tag["tag v*"] --> rel["release.yml: build-linux, build-windows, build-macos-arm64, build-pdf, build-video, create-release, docker-release"]
  tag --> sync["sync-release-branch.yml"]
  relpub["release published"] --> smoke["release-smoke-test.yml"]
  relpub --> book["book-build.yml"]
  relpub --> video["video-build.yml"]
  cron["schedule"] --> nightly["nightly.yml"]
  cron --> weekly["weekly.yml"]
  cron --> fuzz["fuzz.yml"]
  cron --> sc["scorecard.yml"]
  site["push docs/site"] --> pages["deploy-pages.yml"]
```

### 26. `sbom/`: committed SBOM and drift check

- **Content:** [`sbom/ebrowser-2.0.2.cdx.json`](../../sbom/ebrowser-2.0.2.cdx.json) (CycloneDX 1.5) and [`sbom/check_sbom.py`](../../sbom/check_sbom.py), which fails when the file-name version, `metadata.component.version` or a first-party component version differs from `project(... VERSION ...)` in [`CMakeLists.txt`](../../CMakeLists.txt), or when a component lacks a name or version.
- **Runs in:** `nightly.yml` (`python3 sbom/check_sbom.py`).

### 27. `enterprise/`: container and Kubernetes descriptors

- **Content:** [`enterprise/docker/Dockerfile`](../../enterprise/docker/Dockerfile) (two stages on `ubuntu:22.04`: a builder that configures with `BUILD_TESTING=ON` and `eBrowser_BUILD_STANDALONE=ON`, runs the eight release tests, `benchmark` and `load_test_combined`; a runtime stage that copies the `eBrowser` binary, `benchmark`, `load_test` and eight test binaries and adds a system user `ebrowser`); [`enterprise/docker/docker-compose.yml`](../../enterprise/docker/docker-compose.yml) (service `ebrowser`, image `embeddedos/ebrowser:2.0.0`, port 8080, three volumes, environment variables); [`enterprise/helm/Chart.yaml`](../../enterprise/helm/Chart.yaml) and [`enterprise/helm/values.yaml`](../../enterprise/helm/values.yaml) (chart `ebrowser` 2.0.0, `ClusterIP` service on 8080); [`enterprise/docs/deployment-guide.md`](../../enterprise/docs/deployment-guide.md).
- **Relation to the code:** the browser binary reads only `EBROWSER_WIDTH`, `EBROWSER_HEIGHT` and `EBROWSER_DARK` ([`port/sdl2/main_sdl2.c`](../../port/sdl2/main_sdl2.c)); the descriptors set other variables, and no source opens a listening socket (`rg "listen\(|bind\(" src port platform`). `release.yml` job `docker-release` builds this Dockerfile and pushes to `ghcr.io`.
- **Design placement:** the organisation design gives eBrowser no server, container or Kubernetes deployment role (Gaps).

### 28. `installer/windows/`: Windows installer

- **Content:** [`installer/windows/ebrowser-setup.iss`](../../installer/windows/ebrowser-setup.iss), an Inno Setup script (`AppName` eBrowser, `AppVersion` from `EBROWSER_VERSION`, default directory `{autopf}\eBrowser`), used by `release.yml` job `build-windows`.

### 29. `web-app/`: React web browser product

- **Content:** a Vite, React 18 and TypeScript application (`ebrowser-web` 2.0.0, [`web-app/package.json`](../../web-app/package.json)); entry [`web-app/src/main.tsx`](../../web-app/src/main.tsx) and [`web-app/src/App.tsx`](../../web-app/src/App.tsx); 34 files under `web-app/src/components/`, including `pages/` and test files (for example `BrowserShell.tsx`, `TabBar.tsx`, `WebView.tsx`, `pages/SettingsPage.tsx`); state in [`web-app/src/store/browserStore.ts`](../../web-app/src/store/browserStore.ts) (zustand with `persist` and `immer`); IndexedDB through Dexie in [`web-app/src/utils/database.ts`](../../web-app/src/utils/database.ts) (database `eBrowserDB`, twelve tables); i18n in [`web-app/src/i18n/config.ts`](../../web-app/src/i18n/config.ts).
- **Relation to the C browser:** none; it does not call the C engine.
- **Tests:** Vitest files `browserStore.test.ts`, `url.test.ts`, `url.extractTitle.test.ts`, `TabBar.test.tsx`, `WebView.test.tsx`, `addressBarEnter.test.tsx`, `searchEngine.test.tsx`, `BookmarksPage.test.tsx`, `DownloadsPage.test.tsx`; run by `web-app.yml` job `test` (`npm test --if-present`).

### 30. `mobile/`: Expo mobile product

- **Content:** `ebrowser-mobile` 2.0.0 on Expo SDK 51 and React Native 0.74.1 ([`mobile/package.json`](../../mobile/package.json)), [`mobile/app.json`](../../mobile/app.json), [`mobile/eas.json`](../../mobile/eas.json) and one screen, [`mobile/src/screens/BrowserScreen.tsx`](../../mobile/src/screens/BrowserScreen.tsx), which renders pages with `react-native-webview`.
- **Relation to the C browser:** none. No workflow builds it.

### 31. `extension/`: Manifest V3 browser extension

- **Content:** [`extension/manifest.json`](../../extension/manifest.json) (Manifest V3, version 2.0.0, service worker `src/background.js`, content script `src/content.js`, declarative net request rule files [`extension/rules/tracker_rules.json`](../../extension/rules/tracker_rules.json) and [`extension/rules/ad_rules.json`](../../extension/rules/ad_rules.json)); pages `popup.html`, `options.html`, `newtab.html`; locale file [`extension/_locales/en/messages.json`](../../extension/_locales/en/messages.json).
- **Relation to the C browser:** none; it targets other browsers. `web-app.yml` job `extension` zips the directory as `ebrowser-extension-v2.zip` on `main` or `master`.

### 32. `docs/`: documents, book, wiki and site

- **Design documents:** [`docs/architecture.md`](../../docs/architecture.md), [`docs/platform-guide.md`](../../docs/platform-guide.md), [`docs/privacy-invariants.md`](../../docs/privacy-invariants.md), [`docs/security-advisory-v2.0.0.md`](../../docs/security-advisory-v2.0.0.md); reconciled in [README.md](README.md#repository-local-adrs-and-in-repository-design-documents).
- **Book:** [`docs/book/book.md`](../../docs/book/book.md) (13 chapters; built to PDF by `book-build.yml` and `release.yml` job `build-pdf`), with bibliography and CSL style.
- **Wiki and site:** six pages under [`docs/wiki/`](../../docs/wiki/); a static site under [`docs/site/`](../../docs/site/) deployed by `deploy-pages.yml`; screenshots and a video under `docs/screenshots/` and `docs/videos/`.
- **Organisation manifest copy:** [`docs/manifest.json`](../../docs/manifest.json) is a build-chain manifest for the whole organisation (name "EmbeddedOS Foundation", licence field `Apache-2.0`, nine stages listing repositories); no code or workflow reads it (`rg manifest.json` finds only the extension loader's own `manifest.json` path).

### 33. `promo/` and `assets/`: promotional media

- **Content:** [`promo/promo_scene.py`](../../promo/promo_scene.py) (Manim scene) and [`promo/generate_audio.py`](../../promo/generate_audio.py), run by `video-build.yml` and `release.yml` job `build-video`; [`assets/logo.svg`](../../assets/logo.svg).
- **Design placement:** none; marketing material outside the runtime and release scopes.

### 34. Root build and developer scripts

- **Content:** [`CMakeLists.txt`](../../CMakeLists.txt) (project, fifteen feature options plus `eBrowser_BUILD_FUZZ`, platform selection, hardening flags, LVGL and mbedTLS fetch, subdirectories); [`setup.sh`](../../setup.sh), [`setup_macos.sh`](../../setup_macos.sh), [`setup.bat`](../../setup.bat) (install tools, configure, build); [`Dockerfile`](../../Dockerfile) (a generic Python service template that does not build the browser); [`codecov.yml`](../../codecov.yml) and [`.coveragerc`](../../.coveragerc) (coverage settings; no workflow uploads coverage, `rg codecov .github/workflows`); [`.dockerignore`](../../.dockerignore), [`.gitignore`](../../.gitignore).

### 35. Agent and scaffold documents

- **Content:** ten role files under [`.ai/`](../../.ai/) and seven standards files at the root ([`SECURITY-STANDARDS.md`](../../SECURITY-STANDARDS.md), [`QUALITY.md`](../../QUALITY.md), [`TESTING.md`](../../TESTING.md), [`VERIFY.md`](../../VERIFY.md), [`HANDOFF.md`](../../HANDOFF.md), [`MODES.md`](../../MODES.md), [`ORCHESTRATION.md`](../../ORCHESTRATION.md)), all starting with `<!-- generated: eos-ai-scaffold -->`; [`AGENTS.md`](../../AGENTS.md), [`CLAUDE.md`](../../CLAUDE.md), [`MEMORY.md`](../../MEMORY.md), [`TASKS.md`](../../TASKS.md), [`llms.txt`](../../llms.txt), [`llms-full.txt`](../../llms-full.txt).
- **Design placement:** architecture.md §14 keeps one canonical standards set in `.github` and only AGENTS, MEMORY and TASKS per repository (gap tracked in [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124)).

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
- Seven libraries are built but not linked into any port: `eb_sandbox`, `eb_memory_safety`, `eb_firewall`, `eb_dns_security`, `eb_extensions`, `eb_perf` and `eBrowser_plugin` (component table).
- Several interfaces report success without doing the work: `eb_js_call_function` ([`src/engine/js_engine.c`](../../src/engine/js_engine.c)), `eb_h2_connect` and `eb_h2_request` ([`src/perf/perf.c`](../../src/perf/perf.c)).
- `test_emulation_simulation.c` and `test_performance_benchmarks.c` exist in [`tests/`](../../tests/) but are not registered in `tests/CMakeLists.txt`.

## Target state (v10.2.1)

- The sandbox, firewall and DNS libraries are either linked into the browser binary with tests or removed (EI24 acceptance criterion 2).
- Isolation boundaries are verified by automated negative tests on each supported platform (EI24 acceptance criterion 3).
- The JavaScript subprojects are split or documented as separate products (EI24 acceptance criterion 4).
- As a Z3 component (zone placement of the eBrowser runtime host is open under EI30), any parser, extension or plugin surface runs under the Z3 admission rules: separate identity, allowlist, no ambient credentials, budgets and boundary tests (architecture.md §5.3, EI14).
- No interface returns success without doing the work; unsupported paths return an explicit not-run or unsupported status (ADR-208; EI28 criterion 1).
- Runtime status and error codes follow EC17 if eBrowser enters a profile (contract index: EC17 producer "all runtime components").

## Gaps

| Gap | Evidence | Tracked by |
| --- | --- | --- |
| Sandbox, firewall and DNS libraries are built and tested as standalone targets and are not in the browser link line | [`src/browser/CMakeLists.txt`](../../src/browser/CMakeLists.txt), [`port/CMakeLists.txt`](../../port/CMakeLists.txt), [`CMakeLists.txt`](../../CMakeLists.txt) `eBrowser_BUILD_SANDBOX` block | EI24, [eBrowser#123](https://github.com/embeddedos-org/eBrowser/issues/123) |
| Browser shell, renderer, HTTP client and secure store have no automated test | `rg "eb_browser_init\|eb_http_get\|eb_render_init\|eb_store_init" tests fuzz` returns nothing; README "Status" table | [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |
| README lists downloads as implemented while transfer progress is simulated | [`src/ui/download.c`](../../src/ui/download.c) line 100; [`README.md`](../../README.md) "Status" table | [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |
| Older architecture page differs from the code (for example "Tab bar supporting up to 8 tabs" against `EB_BROWSER_MAX_TABS 16`; no mention of privacy, security, UI or extension modules) | [`docs/architecture.md`](../../docs/architecture.md); [`include/ebrowser/browser.h`](../../include/ebrowser/browser.h) | [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |
| EoS embedding functions have no public header | [`port/eos/main_eos.c`](../../port/eos/main_eos.c); no matching declaration in [`include/ebrowser/`](../../include/ebrowser/) | [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |
| Public headers declare colliding names: `eb_cache_*` in `cache.h` and `perf.h` with different signatures, and `EB_PERM_STORAGE` and `EB_PERM_NOTIFICATIONS` in `permissions.h` and `extension.h`; the affected libraries cannot share one translation unit or be offered as one API | [`include/ebrowser/cache.h`](../../include/ebrowser/cache.h), [`include/ebrowser/perf.h`](../../include/ebrowser/perf.h), [`src/network/cache.c`](../../src/network/cache.c), [`src/perf/perf.c`](../../src/perf/perf.c), [`include/ebrowser/permissions.h`](../../include/ebrowser/permissions.h), [`include/ebrowser/extension.h`](../../include/ebrowser/extension.h) | tracked in [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |
| Interfaces return success without doing the work (`eb_js_call_function`, `eb_h2_connect`, `eb_h2_request`), and eBrowser is not among the EI28 owner repositories | [`src/engine/js_engine.c`](../../src/engine/js_engine.c) line 57; [`src/perf/perf.c`](../../src/perf/perf.c) lines 323 to 338; backlog EI28 `owner_repo` | tracked in [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |
| Enterprise container and Helm deployment has no place in the organisation design, and its environment variables differ from those the browser reads | [`enterprise/`](../../enterprise/); [`port/sdl2/main_sdl2.c`](../../port/sdl2/main_sdl2.c) lines 248 to 250; architecture.md §2 eBrowser row; EI30 lists "the eBrowser runtime host" | EI30, [.github#62](https://github.com/embeddedos-org/.github/issues/62) |

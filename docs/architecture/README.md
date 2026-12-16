# eBrowser: Architecture document set

- Status: Proposed
- Last verified against: master at c20e17c
- Organisation design: EoS v10.2.1 (`.github/docs/ecosystem/`)

This directory is the architecture document set for eBrowser, written to the organisation [architecture template](https://github.com/embeddedos-org/.github/blob/master/docs/ecosystem/architecture-template.md). The [adoption map](https://github.com/embeddedos-org/.github/blob/master/docs/ecosystem/adoption-map.md) assigns eBrowser the **standard set**: all eight files, written from the repository's own code and scaled to its size. Every current-state statement cites a path that exists at commit `c20e17c`; every target-state statement cites an organisation ADR, contract (EC), backlog item (EInn) or open decision (OD-n).

## Role in the ecosystem

The adoption map gives eBrowser the role **optional operator browser at layer L9** (operator experience). The organisation [architecture](https://github.com/embeddedos-org/.github/blob/master/docs/ecosystem/architecture.md) places it in the "EoS Applications" product family with the target responsibility "isolated browser experience" and the explicit non-responsibility "trusted device or maintenance path"; §1.2 lists "optional eBrowser, eOffice" in the L9 row, whose current state is "No gateway operator UI owner (`eos-apid` owner TBD)". In the [end-to-end flow](https://github.com/embeddedos-org/.github/blob/master/docs/ecosystem/end-to-end-flow.md) it appears only in stage 10 (Operate), as one of the optional applications (eApps, eBrowser, eOffice), and in the list of components with no trust zone (item 28, EI30). The component catalog, the capability register and the ecosystem diagrams do not name it (see [Design-flow traceability](#design-flow-traceability)).

What the repository holds today:

- a C11 browser built with CMake ([`CMakeLists.txt`](../../CMakeLists.txt)): an HTML, CSS, DOM, layout and SVG engine (`src/engine/`), an HTTP/1.1 client with TLS through mbedTLS (`src/network/`, `src/security/`), an LVGL-based browser shell (`src/browser/`, `src/render/`) and three platform ports (`port/sdl2/`, `port/eos/`, `port/web/`), plus seven libraries that are built and tested but not linked into any port;
- three separate JavaScript products that do not use the C engine: a React web app ([`web-app/package.json`](../../web-app/package.json)), an Expo mobile app ([`mobile/package.json`](../../mobile/package.json)) and a Manifest V3 browser extension ([`extension/manifest.json`](../../extension/manifest.json));
- packaging and deployment assets ([`installer/`](../../installer/), [`enterprise/`](../../enterprise/), [`sbom/`](../../sbom/)), 16 workflows ([`.github/workflows/`](../../.github/workflows/)), documentation ([`docs/`](../../docs/)) and promotional media ([`promo/`](../../promo/)).

```mermaid
flowchart LR
  operator["Operator"] --> l9["L9 operator experience"]
  l9 --> ebrowser["eBrowser (optional, C11 browser)"]
  l9 --> eoffice["eOffice (optional)"]
  ebrowser -.->|"target: Z3 admission (ADR-207, EI24); zone open (EI30)"| profile["Operator profile"]
  ebrowser -.->|"no flow row, no contract"| apid["eos-apid operator API Z2 (owner TBD)"]
  eapps["eApps (L10 catalogue)"] -.->|"carries a copy today (EI21); package lifecycle (EI32)"| ebrowser
  stack["embeddedos-stack"] -.->|"lists; target: EC07 release (EI27)"| ebrowser
  stage10["End-to-end stage 10: Operate"] --- ebrowser
```

## Audited maturity

**Alpha** (Phase 1 audit, 2026-12-15, as printed in the adoption map). The adoption map prints no audit IDs for eBrowser. The repository's own [`README.md`](../../README.md) labels the project "Experimental"; the two labels differ (see Gaps).

## Document index

| File | Content |
| --- | --- |
| [SYSTEM-OVERVIEW.md](SYSTEM-OVERVIEW.md) | Purpose, scope, context, build and deployment targets |
| [COMPONENT-DESIGN.md](COMPONENT-DESIGN.md) | CMake libraries, public headers, and one subsection per subsystem (35) |
| [DATA-FLOW.md](DATA-FLOW.md) | Navigation and release pipelines, data objects, persistence, flow-matrix participation, evidence records |
| [DEPENDENCY-GRAPH.md](DEPENDENCY-GRAPH.md) | Pinned dependencies and actions, library link graph, organisation repositories |
| [EXECUTION-FLOW.md](EXECUTION-FLOW.md) | Entry points, sequences, workflows and jobs, end-to-end stages, diagrams 05, 07 and 08 |
| [ERROR-HANDLING.md](ERROR-HANDLING.md) | Return-code and status models, timeouts, pass/fail/not-run, recovery, logging |
| [SECURITY-ARCHITECTURE.md](SECURITY-ARCHITECTURE.md) | Assets, zones, trust boundaries, controls present and required, forbidden flows |

### Subsystem coverage

Subsystems found with `git ls-tree -r --name-only c20e17c` (vendored, generated and lock files excluded; there is no vendored code). "Described" means a dedicated subsection in [COMPONENT-DESIGN.md](COMPONENT-DESIGN.md) plus the other files named.

| # | Subsystem | Path | Where described | Status |
| --- | --- | --- | --- | --- |
| 1 | Document engine | [`src/engine/`](../../src/engine/) | COMPONENT-DESIGN §1; DATA-FLOW | Described; JS and GPU are stubs |
| 2 | Canvas painter | [`src/render/`](../../src/render/) | COMPONENT-DESIGN §2 | Described; no test |
| 3 | URL, HTTP, cache, cookies | [`src/network/`](../../src/network/) | COMPONENT-DESIGN §3; DATA-FLOW; ERROR-HANDLING | Described; HTTP client untested |
| 4 | Input callbacks | [`src/input/`](../../src/input/) | COMPONENT-DESIGN §4 | Described |
| 5 | Security core | [`src/security/`](../../src/security/) | COMPONENT-DESIGN §5; SECURITY-ARCHITECTURE | Described |
| 6 | Sandbox profiles | [`src/security/sandbox/`](../../src/security/sandbox/) | COMPONENT-DESIGN §6 | Described; not linked (EI24) |
| 7 | Guarded allocation | [`src/security/memory/`](../../src/security/memory/) | COMPONENT-DESIGN §7 | Described; not linked |
| 8 | Firewall rules | [`src/security/firewall/`](../../src/security/firewall/) | COMPONENT-DESIGN §8 | Described; not linked (EI24) |
| 9 | Anti-fingerprinting | [`src/security/anti_fingerprint/`](../../src/security/anti_fingerprint/) | COMPONENT-DESIGN §9 | Described |
| 10 | DNS records | [`src/security/dns/`](../../src/security/dns/) | COMPONENT-DESIGN §10 | Described; not linked, no test (EI24) |
| 11 | Privacy and tracker blocker | [`src/privacy/`](../../src/privacy/) | COMPONENT-DESIGN §11; DATA-FLOW | Described |
| 12 | UI state modules | [`src/ui/`](../../src/ui/) | COMPONENT-DESIGN §12; DATA-FLOW; ERROR-HANDLING | Described |
| 13 | Logger and metrics | [`src/telemetry/`](../../src/telemetry/) | COMPONENT-DESIGN §13; ERROR-HANDLING | Described |
| 14 | Browser shell | [`src/browser/`](../../src/browser/) | COMPONENT-DESIGN §14; DATA-FLOW; EXECUTION-FLOW | Described; no test of `eb_browser_init` |
| 15 | Extension manager | [`src/extensions/`](../../src/extensions/) | COMPONENT-DESIGN §15 | Described; not linked |
| 16 | Performance helpers | [`src/perf/`](../../src/perf/) | COMPONENT-DESIGN §16; ERROR-HANDLING | Described; not linked; stub successes |
| 17 | Plugin registry | [`src/plugin/`](../../src/plugin/) | COMPONENT-DESIGN §17 | Described; not linked |
| 18 | Platform abstraction | [`platform/`](../../platform/) | COMPONENT-DESIGN §18 | Described; EoS branch stubbed |
| 19 | Target entry points | [`port/`](../../port/) | COMPONENT-DESIGN §19; EXECUTION-FLOW | Described; only SDL2 has networking |
| 20 | Public headers | [`include/ebrowser/`](../../include/ebrowser/) | COMPONENT-DESIGN §20 and "Public interfaces" | Described; name collisions |
| 21 | Build-time configuration | [`extern/`](../../extern/) | COMPONENT-DESIGN §21; DEPENDENCY-GRAPH | Described |
| 22 | C tests and tools | [`tests/`](../../tests/) (`*.c`) | COMPONENT-DESIGN §22; ERROR-HANDLING | Described |
| 23 | Python tests | [`tests/`](../../tests/) (`*.py`), [`run_all_tests.py`](../../run_all_tests.py) | COMPONENT-DESIGN §23; ERROR-HANDLING | Described; do not exercise the C code |
| 24 | Fuzz harnesses | [`fuzz/`](../../fuzz/) | COMPONENT-DESIGN §24; SECURITY-ARCHITECTURE | Described |
| 25 | Workflows and policy | [`.github/`](../../.github/), [`CODEOWNERS`](../../CODEOWNERS) | COMPONENT-DESIGN §25; EXECUTION-FLOW; DEPENDENCY-GRAPH | Described; 12 files off the allowlist (EI18) |
| 26 | SBOM | [`sbom/`](../../sbom/) | COMPONENT-DESIGN §26; DATA-FLOW | Described |
| 27 | Container and Helm | [`enterprise/`](../../enterprise/) | COMPONENT-DESIGN §27; SYSTEM-OVERVIEW | Described; no home in the design (EI30) |
| 28 | Windows installer | [`installer/windows/`](../../installer/windows/) | COMPONENT-DESIGN §28 | Described |
| 29 | Web app | [`web-app/`](../../web-app/) | COMPONENT-DESIGN §29; DATA-FLOW | Described; separate product (EI24) |
| 30 | Mobile app | [`mobile/`](../../mobile/) | COMPONENT-DESIGN §30 | Described; separate product (EI24) |
| 31 | Browser extension | [`extension/`](../../extension/) | COMPONENT-DESIGN §31 | Described; separate product (EI24) |
| 32 | Documents, book, wiki, site | [`docs/`](../../docs/) | COMPONENT-DESIGN §32; this README (reconciliation) | Described |
| 33 | Promotional media | [`promo/`](../../promo/), [`assets/`](../../assets/) | COMPONENT-DESIGN §33 | Described; no home in the design |
| 34 | Root build and scripts | [`CMakeLists.txt`](../../CMakeLists.txt), `setup.*`, [`Dockerfile`](../../Dockerfile) | COMPONENT-DESIGN §34 | Described |
| 35 | Agent and scaffold documents | [`.ai/`](../../.ai/), root scaffold files | COMPONENT-DESIGN §35 | Described; duplicate of `.github` set ([eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124)) |

## Design-flow traceability

The table traces eBrowser to the v10.2.1 design flows: [component catalog](https://github.com/embeddedos-org/.github/blob/master/docs/ecosystem/baseline/component-catalog.md) clusters, [capability register](https://github.com/embeddedos-org/.github/blob/master/docs/ecosystem/baseline/capability-register.md) entries, [flow matrix](https://github.com/embeddedos-org/.github/blob/master/docs/ecosystem/baseline/flow-matrix.csv) flows, ecosystem diagrams, end-to-end stages and contracts. The design places almost no responsibility on eBrowser by name: no catalog cluster names it as home, it owns no register entry, and no diagram has a node for it. Rows below therefore list the entries whose responsibility the repository's code touches, with the owner the design names.

| Kind | Item (design owner) | eBrowser relation | Status | Evidence or reason |
| --- | --- | --- | --- | --- |
| Catalog cluster | Operator UX (gateway UI/eApps) | Named optional L9 application; not the cluster's home | Not implemented | The shell is a general web browser and consumes no gateway status, task or fault data ([`src/browser/browser.c`](../../src/browser/browser.c)); design gap: eBrowser is not placed in the catalog (tracked in [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124)) |
| Catalog cluster | Trust/key/identity/policy (eSec) | Carries its own TLS, crypto, secret store and permission records | Not applicable as owner | [`src/security/`](../../src/security/); the design does not say whether an application may keep local providers (tracked in [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) gap) |
| Catalog cluster | eNet/link/time/discovery (eos/net, eNet) | Own HTTP client over host sockets; own DNS module (not linked) | Not applicable as owner | [`src/network/http.c`](../../src/network/http.c), [`src/security/dns/`](../../src/security/dns/); relation to `eos/net` undefined ([eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124)) |
| Catalog cluster | Media/graphics/audio (eos media) | Draws through LVGL; no media buffers | Not applicable | [`src/render/render.c`](../../src/render/render.c) |
| Catalog cluster | Build/SDK/CI (ebuild, .github, EoStudio) | Consumer: own CMake build and 16 workflows; no ebuild adapter | Partial | [`CMakeLists.txt`](../../CMakeLists.txt), [`.github/workflows/`](../../.github/workflows/); allowlist ([eBrowser#120](https://github.com/embeddedos-org/eBrowser/issues/120), EI18) |
| Catalog cluster | Specifications/composer (embeddedos-stack) | Listed in the stack inventory; no lock or manifest | Partial | DEPENDENCY-GRAPH; EC07 manifest (EI27) |
| Register | V1037 Operator experience and accessibility (gateway UI/eApps) | Optional L9 browser | Not implemented | No readiness, fault, approval or maintenance UI; no accessibility test (`rg -i accessib src` finds nothing) |
| Register | V1011 Display/graphics and input (media/experience) | LVGL UI, SDL2 display and input | Partial | [`port/sdl2/main_sdl2.c`](../../port/sdl2/main_sdl2.c); no restart or permission qualification |
| Register | G09 eInput (eos input/HAL; host input adapter) | `src/input/` and SDL2 key mapping | Partial | [`src/input/input.c`](../../src/input/input.c), `test_input` |
| Register | G10 ePermissions (eSec; OS-native sandbox) | Permission records and sandbox library | Not implemented | Not linked and not an enforcement boundary per [`README.md`](../../README.md) "Status" (EI24) |
| Register | CP07 Service isolation | Isolation requirement | Not implemented | EI24, [eBrowser#123](https://github.com/embeddedos-org/eBrowser/issues/123) |
| Register | A05 eTLS (eSec policy; platform TLS adapter) | Local TLS adapter over mbedTLS | Partial | [`src/security/tls.c`](../../src/security/tls.c), `test_tls`; not under eSec policy |
| Register | C04 eVault, C10 eCrypto (eSec) | Local secure store and crypto helpers | Not applicable as owner | [`src/security/secure_storage.c`](../../src/security/secure_storage.c), [`src/security/crypto.c`](../../src/security/crypto.c) (tracked in [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) gap above) |
| Register | A03 eDNS (eos/net), S2-34 eFirewall (eSec) | Local DNS and firewall libraries, not linked | Not applicable as owner | [`src/security/dns/`](../../src/security/dns/), [`src/security/firewall/`](../../src/security/firewall/) |
| Register | E01 eLog (eos core logging) | Local levelled logger | Partial | [`src/telemetry/logger.c`](../../src/telemetry/logger.c); no boot ID or structured fields |
| Register | CP04 Unified error codes (EC17) | Five local error conventions | Not implemented | ERROR-HANDLING |
| Register | F01 eCI, F07 eTest (.github, ebuild, EoSim) | 25 CTest tests in `ci.yml`; actions tag-pinned | Partial | [`.github/workflows/ci.yml`](../../.github/workflows/ci.yml); no evidence tied to commit and profile ([eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124)) |
| Register | F05 eSBOM, F06 eSign, F09 eDeps (ebuild, .github, release engineering) | Release SBOMs, cosign signing, FetchContent refs | Partial | [`.github/workflows/release.yml`](../../.github/workflows/release.yml), [`CMakeLists.txt`](../../CMakeLists.txt); SBOM omits mbedTLS and refs are not digests ([eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124)) |
| Register | G01 eAppManager (eos runtime; eApps adapter) | Would install and run eBrowser in a profile | Not implemented | No application package lifecycle (EI32) |
| Register | V1003 Default-deny flow matrix | Browser egress and operator-API client have no row | Not implemented | DATA-FLOW "Flow-matrix participation" (tracked in [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) gap) |
| Register | V1001 Layer, plane and zone vocabulary | Layer L9 assigned; zone not assigned | Partial | adoption map; EI30 |
| Flow | flow F28, flow F29, flow F30 (forbidden) | Must deny as a Z3 component | Not implemented | No path exists in code, but no negative test (SECURITY-ARCHITECTURE; EI24) |
| Flow | flow F31 (forbidden) | Release lane must deny CI self-signing | Partial | `release.yml` signs only on tag push; signer role and policy owner open (OD-11, EI27) |
| Flow | flow F24, flow F25 | Produces candidate and publishes release | Partial | `release.yml` jobs `build-*`, `create-release`; no EC07 manifest; recent runs failed (EI27) |
| Flow | flow F33 (forbidden) | Not a model worker; browser egress has no row | Not applicable by wording | [`src/network/http.c`](../../src/network/http.c); design gap (tracked in [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124)) |
| Flow | flow F06, flow F08 | A browser would be a client of the Z2 operator API | Not applicable | No row for an L9 client (tracked in [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) gap); no contract ([eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124)) |
| Flow | flow F32, flow F34 | No fleet or MQTT role | Not applicable | `rg -i mqtt src port` finds nothing |
| Diagram | `diagrams/00-end-to-end-flow.mmd`: `S4`, `S5`, `S7`, `S10` | Build, verification and release lanes; named in stage 10 | Partial | EXECUTION-FLOW "Place in the end-to-end flow" |
| Diagram | `diagrams/02-ownership-and-dependencies.mmd`: `PORTAL` "eApps, docs and portals: verified catalog" | Would reach users through the eApps catalog | Not implemented | eApps carries a copy (EI21, EI32) |
| Diagram | `diagrams/05-build-dag.mmd`: `ENV`, `VERIFY`, `REL`, `APPROVE` | CMake build, CTest, release candidate | Partial | EXECUTION-FLOW "Ecosystem diagrams 05, 07 and 08" |
| Diagram | `diagrams/06-runtime.mmd` and `baseline/diagrams/01-system.mmd` | No node; the nearest node is `API` / `U` "Operator API Z2" | Not implemented | Design gap: no L9 client node (tracked in [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124)) |
| Diagram | `diagrams/07-update-feedback.mmd`: `TEST`, `APPROVE` | Allowlisted evidence and approval | Partial | [eBrowser#120](https://github.com/embeddedos-org/eBrowser/issues/120), EI18 |
| Diagram | `diagrams/08-qualification-lanes.mmd`: `E0`, `E5`; `baseline/diagrams/08-gates.mmd`: `G9` | EI24 is a G9 item; claims and security track at G0 | Not implemented | EI24, EI15, EI16 |
| Diagram | `diagrams/04-hardware-authorization.mmd`, `baseline/diagrams/06-control-authority.mmd` | eBrowser must never reach these paths | Not applicable | ADR-207 decision 2 |
| Diagram | `diagrams/01`, `03`, `09`; `baseline/diagrams/02` to `05`, `07` | No eBrowser role | Not applicable | Hardware, storage, boot, update and engineering paths |
| Stage | 4 Native build, 5 Verification, 7 Release | CMake build, CTest, own release workflow | Partial | EXECUTION-FLOW |
| Stage | 6 Composition | Listed by embeddedos-stack; in no recipe | Partial | DEPENDENCY-GRAPH |
| Stage | 9 Deploy | No placement on Device D or Gateway G | Not implemented | EI30 ([eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) first item) |
| Stage | 10 Operate | Named optional application | Not implemented | EI24 admission not met |
| Stage | 11 Update and recovery | No application update path | Not implemented | EI32 |
| Contract | EC07 Component release (producer: each producer repository) | Producer by category | Not implemented | No component manifest in `release.yml` (EI27) |
| Contract | EC17 Status/error (producer: all runtime components) | Producer if admitted to a profile | Not implemented | ERROR-HANDLING |
| Contract | EC06 Test receipt | Would supply receipts for its suites | Not implemented | [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |
| Contract | EC19 Media buffer (consumer: operator UI) | Unnamed "operator UI" consumer | Not applicable today | No media path in code; contract gap ([eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124)) |
| Contract | EC08, EC09, EC10, EC14 | No role | Not applicable | No stack lock, installer, observation or agent interface in code |

## Organisation ADRs

| ADR | Relation | Ratification status in this repository |
| --- | --- | --- |
| [ADR-207](https://github.com/embeddedos-org/.github/blob/master/decisions/ADR-207-runtime-domains-trust-zones-and-local-control-authority.md) C/I/O/A domains, seven trust zones Z0 to Z6, local control authority | Reference (ref) | Not started: `decisions/RATIFY-ADR-207.md` does not exist at `c20e17c` (the repository has no `decisions/` directory). ADR-207 records the eBrowser consequence as "identity delegated to eSec; eBrowser isolation labelled a requirement". |

ADR-203 (component locks and pinned inputs), ADR-205 (signing as a separate authority) and ADR-208 (typed evidence; a timeout or a stub is never a pass) are cited in target-state sections for the constraints they place on dependencies, release and test evidence; eBrowser does not ratify them.

## Contracts produced and consumed

The [contract index](https://github.com/embeddedos-org/.github/blob/master/docs/ecosystem/contracts/contract-index.csv) names eBrowser in no row. By category, eBrowser is a producer of EC07 (component release; producer "each producer repository") because it publishes releases, and would produce EC17 (status and error; producer "all runtime components") inside a profile; it implements neither today. EC19 (media buffer) lists "operator UI" as a consumer without naming a repository. The interface between an L9 operator browser and the gateway operator API (`apid`, owner TBD) has no contract; see [DATA-FLOW.md](DATA-FLOW.md#gaps).

## Backlog items owned

The [ecosystem backlog](https://github.com/embeddedos-org/.github/blob/master/docs/ecosystem/backlog/ecosystem-backlog.yaml) lists eBrowser in `owner_repo` for four items:

| Item | Title | Priority and gate | GitHub issue |
| --- | --- | --- | --- |
| EI24 | eBrowser isolation implementation | P2, G9; depends on EI15 | [eBrowser#123](https://github.com/embeddedos-org/eBrowser/issues/123) |
| EI27 | Component release-lane conformance | P1, G4 | [.github#60](https://github.com/embeddedos-org/.github/issues/60) |
| EI30 | Trust-zone and plane placement for unplaced components | P1, G3 | [.github#62](https://github.com/embeddedos-org/.github/issues/62) |
| EI32 | Application package lifecycle | P2, G9; depends on EI29, EI30 | [eApps#104](https://github.com/embeddedos-org/eApps/issues/104) |

The adoption map's "Backlog items owned" column lists only EI24 for eBrowser (see Gaps). Items owned by other repositories that act on eBrowser: EI21 (eApps replaces vendored copies, including its eBrowser copy, with pinned refs), EI16 (release titles and maturity claims), EI18 (allowlisted workflows, no `|| true` in required jobs), EI15 (private security advisories gate profile entry), EI28 (typed results and not-run reporting; eBrowser is not in its owner list) and EI29 (contract index coverage).

## Repository-local ADRs and in-repository design documents

There are no repository-local ADRs: the repository has no `decisions/`, `adr/` or `docs/adr/` directory at `c20e17c`. The in-repository design documents are reconciled with this set below.

| Document | What it covers | Relation to this set |
| --- | --- | --- |
| [`docs/architecture.md`](../../docs/architecture.md) | Layered diagram and module tables for engine, rendering, network, input and PAL | Superseded. It predates the privacy, security, UI, extension and perf modules and differs from the code (for example "up to 8 tabs" against `EB_BROWSER_MAX_TABS 16`) ([eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124)) |
| [`docs/platform-guide.md`](../../docs/platform-guide.md) | Supported platforms, build commands, EoS embedding functions | Conflict with the code: says the EoS port "Uses EoS HAL" and uses `cmake/eos.cmake` and `cmake/emscripten.cmake`, which do not exist ([eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124)); the three EoS functions agree with [`port/eos/main_eos.c`](../../port/eos/main_eos.c) |
| [`docs/privacy-invariants.md`](../../docs/privacy-invariants.md) | Referrer, cookie and anti-fingerprinting invariants per privacy mode | Agrees; tested by `test_privacy_invariants`; acts as a local decision record |
| [`docs/security-advisory-v2.0.0.md`](../../docs/security-advisory-v2.0.0.md) | Advisory for v2.0.0 | Superseded for architecture content by SECURITY-ARCHITECTURE; its findings content is not restated here (template rule 4) |
| [`docs/book/book.md`](../../docs/book/book.md) | 13-chapter product book, chapters 2 to 13 on architecture, engine, PAL, network, input, build, embedding API, JavaScript, rendering, testing, performance and deployment | Conflict with the code: chapter 8 documents an embedding API (`eb_config_default`, `eb_create`, `eb_navigate`, `eb_run`, `eb_destroy`) and chapter 7 a build option `EB_ENABLE_JS` and `cmake/eos.cmake`, none of which exist (`rg` over `include/`, `src/`, `port/`, `CMakeLists.txt`); tracked in [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |
| [`docs/wiki/`](../../docs/wiki/) | Getting started, development, FAQ, security pages | Agrees in scope; `Security.md` records an inspected commit `bb37c5b`, not `c20e17c` |
| [`docs/manifest.json`](../../docs/manifest.json) | Organisation build-chain manifest copy (nine stages, repository lists, licence `Apache-2.0`) | Conflict with the organisation design: a further organisation inventory and stage model inside a component repository, against the single inventory authority (OD-1, EI01) and the twelve-stage end-to-end flow; names repositories that are not in the organisation design; tracked in [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |
| [`enterprise/docs/deployment-guide.md`](../../enterprise/docs/deployment-guide.md) | Docker, Compose and Helm deployment | Conflict with the organisation design: the design gives eBrowser no server or container deployment role (EI30) |
| [`SECURITY.md`](../../SECURITY.md) "Security Architecture" | Eight protection layers and test counts | Conflict: claims beyond linked and tested code (EI24, [eBrowser#123](https://github.com/embeddedos-org/eBrowser/issues/123)) |
| [`AGENTS.md`](../../AGENTS.md) "Scope and architecture" | One-paragraph layout of `src/`, `include/ebrowser/`, `platform/`, `port/` | Agrees |
| [`.ai/architect.md`](../../.ai/architect.md) and other scaffold files | Generated role and standards templates | Superseded by the `.github` canonical set (architecture.md §14; [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124)) |

## Organisation design

- Package: <https://github.com/embeddedos-org/.github/tree/master/docs/ecosystem>
- End-to-end flow: <https://github.com/embeddedos-org/.github/blob/master/docs/ecosystem/end-to-end-flow.md>
- Adoption issue: [eBrowser#122](https://github.com/embeddedos-org/eBrowser/issues/122)
- Backlog issues: [EI24, eBrowser#123](https://github.com/embeddedos-org/eBrowser/issues/123); [EI27, .github#60](https://github.com/embeddedos-org/.github/issues/60); [EI30, .github#62](https://github.com/embeddedos-org/.github/issues/62); [EI32, eApps#104](https://github.com/embeddedos-org/eApps/issues/104)
- Related repository issue: [eBrowser#120](https://github.com/embeddedos-org/eBrowser/issues/120) (workflow consolidation and approval gate)

## How to keep this set current

- Re-check every cited path and update "Last verified against" in each file whenever a file here is edited.
- Change COMPONENT-DESIGN, DEPENDENCY-GRAPH and SECURITY-ARCHITECTURE in the same pull request that changes the browser link line in [`src/browser/CMakeLists.txt`](../../src/browser/CMakeLists.txt) or [`port/CMakeLists.txt`](../../port/CMakeLists.txt).
- Add a COMPONENT-DESIGN subsection and a coverage row in the same pull request that adds a top-level directory or library target.
- Change EXECUTION-FLOW in the same pull request that adds, removes or renames a workflow under [`.github/workflows/`](../../.github/workflows/).
- Update the traceability table when the organisation design changes the catalog, register, flow matrix, diagrams or contract index rows that name eBrowser.
- Do not record security findings here. They go through private advisories (EI15).
- Close a gap only by citing the commit or file that closes it.

## Current state

The set is at its second pass at `c20e17c`: every subsystem has a subsection, and the set is traced to the v10.2.1 design flows. An older single-file description exists at [`docs/architecture.md`](../../docs/architecture.md) and is superseded by this set.

## Target state (v10.2.1)

eBrowser references ADR-207 with `decisions/RATIFY-ADR-207.md`, keeps this set current, links EI24, EI27, EI30 and EI32 from its README, is placed in a trust zone (EI30) and in the design's catalog, flow matrix and diagrams, and makes no isolation or maturity claim beyond what is linked and tested (EI24, EI16).

## Gap tracking

The gaps in this set that no existing backlog item covered are tracked in [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) (one checklist; P1 gaps have their own linked issues). Organisation-level gaps found in the first pass became backlog items EI27 to EI35 in the [ecosystem backlog](https://github.com/embeddedos-org/.github/blob/master/docs/ecosystem/backlog/ecosystem-backlog.yaml). Gaps found in the second pass (2026-12-16, design-flow traceability) are in the "Second pass" section of [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124); those whose fix belongs in the organisation design are tracked there by EI36 to EI40 in the [ecosystem backlog](https://github.com/embeddedos-org/.github/blob/master/docs/ecosystem/backlog/ecosystem-backlog.yaml) or by open decisions OD-13 to OD-16 ([open decisions](https://github.com/embeddedos-org/.github/blob/master/docs/ecosystem/open-decisions.md)).

## Gaps

| Gap | Evidence | Tracked by |
| --- | --- | --- |
| No ADR-207 reference record and no ADR directory | `decisions/` and `docs/adr/` absent at `c20e17c`; ADR-207 ratification table lists `decisions/RATIFY-ADR-207.md` for eBrowser | [eBrowser#122](https://github.com/embeddedos-org/eBrowser/issues/122) |
| Repository README states a different maturity and tier than the organisation design | [`README.md`](../../README.md) says "Experimental" and "tier E, Domain & products"; adoption map says audited Alpha, role L9 | [eBrowser#122](https://github.com/embeddedos-org/eBrowser/issues/122) |
| The adoption map contradicts itself on eBrowser backlog ownership | `adoption-map.md` table row lists EI24; the note below the table says eBrowser "owns no item in this edition" | addressed in open pull request embeddedos-org/.github#44 (not merged on 2026-12-16) |
| The adoption map's "Backlog items owned" column lists only EI24 for eBrowser, while the backlog names eBrowser in `owner_repo` of EI27, EI30 and EI32 | `adoption-map.md` eBrowser row and "Repositories without backlog items" note; `ecosystem-backlog.yaml` EI27, EI30, EI32 | tracked in [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |
| eBrowser is not placed in the component catalog, owns no register entry and appears in no ecosystem diagram, although architecture.md §1.2 and end-to-end stage 10 name it | `baseline/component-catalog.md` Operator UX row; `baseline/capability-register.md` V1037; `diagrams/00` to `09`; `baseline/diagrams/01` to `08` | tracked in [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |
| `docs/manifest.json` is a further organisation inventory and stage model inside the repository | [`docs/manifest.json`](../../docs/manifest.json); OD-1, EI01; end-to-end flow stages 1 to 12 | tracked in [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |
| The product book documents an embedding API, build option and toolchain file that do not exist | [`docs/book/book.md`](../../docs/book/book.md) chapters 7 and 8; [`include/ebrowser/browser.h`](../../include/ebrowser/browser.h); [`CMakeLists.txt`](../../CMakeLists.txt) | tracked in [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |
| Organisation scaffold files are duplicated in this repository | [`SECURITY-STANDARDS.md`](../../SECURITY-STANDARDS.md), [`QUALITY.md`](../../QUALITY.md), [`TESTING.md`](../../TESTING.md), [`VERIFY.md`](../../VERIFY.md), [`HANDOFF.md`](../../HANDOFF.md), [`MODES.md`](../../MODES.md), [`ORCHESTRATION.md`](../../ORCHESTRATION.md) carry `generated: eos-ai-scaffold`; architecture.md §14 says `.github` holds the one canonical set and each repository keeps only AGENTS, MEMORY and TASKS | [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |

# eBrowser: Security architecture

- Status: Proposed
- Last verified against: master at c20e17c
- Organisation design: EoS v10.2.1 (`.github/docs/ecosystem/`)

This file describes assets, trust boundaries and controls. It follows rule 4 of the organisation architecture template. Open security findings are tracked through private security advisories (backlog item EI15); this document does not describe them. Vulnerability reports go to the channel in [`SECURITY.md`](../../SECURITY.md) "Reporting a Vulnerability".

## Assets

| Asset | Where it lives | Source |
| --- | --- | --- |
| Browsing state: tabs, history, incognito flag | Process memory | [`include/ebrowser/browser.h`](../../include/ebrowser/browser.h) |
| Bookmarks | User configuration directory, file `bookmarks.json` | [`src/browser/browser.c`](../../src/browser/browser.c), [`src/ui/bookmark.c`](../../src/ui/bookmark.c) |
| Settings | User configuration directory, file `settings.kv`, through the secure storage module | [`src/browser/settings_page.c`](../../src/browser/settings_page.c), [`src/security/secure_storage.c`](../../src/security/secure_storage.c) |
| Cookies and cache | Process memory | [`src/network/cookies.c`](../../src/network/cookies.c), [`src/network/cache.c`](../../src/network/cache.c) |
| TLS sessions | mbedTLS contexts inside `eb_tls_ctx_t` | [`src/security/tls.c`](../../src/security/tls.c), [`include/ebrowser/tls.h`](../../include/ebrowser/tls.h) |
| Web app user data | Browser IndexedDB `eBrowserDB` | [`web-app/src/utils/database.ts`](../../web-app/src/utils/database.ts) |
| Release artifacts and their signatures | GitHub releases and `ghcr.io` | [`.github/workflows/release.yml`](../../.github/workflows/release.yml) |
| Source and build inputs | This repository and the fetched LVGL and mbedTLS sources | [`CMakeLists.txt`](../../CMakeLists.txt) |

## Trust boundaries and zones

ADR-207 defines seven trust zones Z0 to Z6. The design has not yet placed the eBrowser runtime host in a zone: the end-to-end flow lists it among "components with no trust zone" and EI30 owns the placement. This set uses Z3 as the working assumption, because architecture.md §5.3 puts "media parsers" and "third-party apps" in Z3 and the glossary defines Z3 as "model workers, apps, agents and parsers". The organisation architecture lists "trusted device or maintenance path" as a non-responsibility of eBrowser.

| Zone | eBrowser part | Basis | Status |
| --- | --- | --- | --- |
| Z0 device controller and protection | None | ADR-207 decision 2: no route from an application to a HAL or actuator | eBrowser must have no path into Z0 |
| Z1 identity, policy, keys, audit | None in the repository | ADR-207 decision 8: identity delegated to eSec | No Z1 client in code |
| Z2 restricted local services | None; the operator API (`eos-apid`) is Z2 and has no owner | architecture.md §1.2 L9 row | A future operator browser would be a client of Z2, not part of it |
| Z3 apps, parsers, agents | The browser process: HTTP and TLS client, HTML, CSS and SVG parsers, shell | Working assumption pending EI30 | Isolation is a requirement and is not implemented (EI24) |
| Z4 maintenance and updater | None | No update or install path in code | eBrowser must have no path into Z4 |
| Z5 engineering, CI, signing | GitHub Actions workflows, including `release.yml` signing on tag push | architecture.md §5.3 Z5 row; ADR-205 | Signing-policy owner is open decision 11 |
| Z6 site, fleet, artifacts | GitHub releases and `ghcr.io` as the artifact service | flow F25 destination | Release artifacts only |

Ecosystem diagrams for zones: [`diagrams/06-runtime.mmd`](https://github.com/embeddedos-org/.github/blob/master/docs/ecosystem/diagrams/06-runtime.mmd) shows Z3 nodes for optional inference (`INF`) and agents (`AGT`) on the gateway and the Z2 operator API (`API`); it has no node for an operator browser or any L9 client. [`diagrams/04-hardware-authorization.mmd`](https://github.com/embeddedos-org/.github/blob/master/docs/ecosystem/diagrams/04-hardware-authorization.mmd) is not applicable (hardware generation). In the baseline set, `baseline/diagrams/04-daemon-readiness.mmd` lists optional gateway units and no browser, and `baseline/diagrams/06-control-authority.mmd` is the controller state machine that eBrowser must never drive.

```mermaid
flowchart LR
  subgraph internet["Untrusted: network content"]
    web["Web servers"]
  end
  subgraph z3["Assumed zone Z3 (pending EI30): eBrowser process, isolation required (EI24)"]
    net["HTTP and TLS client"]
    parse["HTML, CSS, SVG parsers"]
    shell["Browser shell and LVGL UI"]
  end
  subgraph host["Host OS"]
    fs["User config files (bookmarks, settings)"]
    sys["System default browser"]
  end
  subgraph z5["Z5: CI and release (GitHub Actions)"]
    rel["release.yml: checksums, SBOMs, cosign"]
  end
  subgraph z6["Z6: artifact service"]
    art["GitHub releases, ghcr.io"]
  end
  web -->|"boundary 1: untrusted bytes"| net
  net --> parse
  parse --> shell
  shell -->|"boundary 2: file I/O"| fs
  shell -->|"boundary 3: URL hand-off"| sys
  rel -->|"boundary 4: flow F25 publish"| art
  art --> users["Users and integrators"]
  z3 -.->|"flow F28 DENY"| z0["Z0 output or driver"]
  z3 -.->|"flow F29 DENY"| z1["Z1 key export or audit delete"]
  z3 -.->|"flow F30 DENY"| z4["Z4 activation or slot write"]
  apid["Z2 eos-apid (owner TBD)"] -.->|"no flow row, no contract"| shell
```

## Identities, keys and signing

- **Release signing.** `release.yml` signs each package with Sigstore `cosign sign-blob` in keyless mode, using the workflow's OIDC identity (`id-token: write`), and writes `.sig.bundle` files. An optional GPG detached signature step runs only when a GPG key secret is configured. Both run on tag push, not on pull requests ([`.github/workflows/release.yml`](../../.github/workflows/release.yml), job `create-release`).
- **Container publication.** The `docker-release` job logs in to `ghcr.io` with the workflow token ([`.github/workflows/release.yml`](../../.github/workflows/release.yml)).
- **Workflow token scope.** `ci.yml`, `fuzz.yml`, `nightly.yml`, `weekly.yml` and `release-smoke-test.yml` declare `permissions: contents: read`; `scorecard.yml` declares `read-all`; `release.yml` declares `contents: write`, `packages: write` and `id-token: write` ([`.github/workflows/`](../../.github/workflows/)).
- **User identity.** eBrowser has no user identity or account model. ADR-207 decision 8 requires that identity be delegated to eSec in any profile.

## Supply-chain controls

| Control | Path |
| --- | --- |
| SHA-256 checksums for every release file | [`.github/workflows/release.yml`](../../.github/workflows/release.yml) |
| CycloneDX and SPDX SBOMs generated at release | [`.github/workflows/release.yml`](../../.github/workflows/release.yml) |
| Committed CycloneDX SBOM with a version-drift check | [`sbom/ebrowser-2.0.2.cdx.json`](../../sbom/ebrowser-2.0.2.cdx.json), [`sbom/check_sbom.py`](../../sbom/check_sbom.py), run in [`.github/workflows/nightly.yml`](../../.github/workflows/nightly.yml) |
| Fetched C dependencies pinned to a tag (mbedTLS `v3.6.0`) or a release branch (LVGL `release/v9.2`) | [`CMakeLists.txt`](../../CMakeLists.txt) |
| Reusable organisation workflow pinned by commit SHA | [`.github/workflows/linked-issue.yml`](../../.github/workflows/linked-issue.yml) |
| CodeQL analysis | [`.github/workflows/codeql.yml`](../../.github/workflows/codeql.yml) |
| OpenSSF Scorecard | [`.github/workflows/scorecard.yml`](../../.github/workflows/scorecard.yml) |
| Code-owner review on all files | [`CODEOWNERS`](../../CODEOWNERS) |
| Web app lock file | [`web-app/package-lock.json`](../../web-app/package-lock.json) |

## Controls present today

| Control | What exists | Path |
| --- | --- | --- |
| Compiler and linker hardening | `-fstack-protector-strong`, `-D_FORTIFY_SOURCE=2`, `-fPIE`; on non-Apple targets `-pie` and `-z relro,-z now,-z noexecstack`; on MSVC `/GS /DYNAMICBASE /NXCOMPAT` | [`CMakeLists.txt`](../../CMakeLists.txt) |
| TLS for `https` URLs | The HTTP client wraps `https` connections in a TLS context over mbedTLS created from `eb_tls_config_default` and sets the server name with `eb_tls_set_hostname`; the effective behaviour of this control on each platform is not verified in this set | [`src/network/http.c`](../../src/network/http.c), [`src/security/tls.c`](../../src/security/tls.c) |
| Privacy modes | Normal, incognito and Tor-like modes with cookie, referrer and anti-fingerprinting defaults; invariants documented and tested | [`docs/privacy-invariants.md`](../../docs/privacy-invariants.md), [`src/privacy/privacy.c`](../../src/privacy/privacy.c), `test_privacy_invariants` in [`tests/CMakeLists.txt`](../../tests/CMakeLists.txt) |
| Incognito history | Navigations in incognito tabs are not added to history | `eb_browser_navigate` in [`src/browser/browser.c`](../../src/browser/browser.c) |
| Content helpers | CSP parsing and XSS scanning functions, tested by `test_security` | [`include/ebrowser/security.h`](../../include/ebrowser/security.h), [`src/security/security.c`](../../src/security/security.c) |
| Integrity of user data on disk | Atomic bookmark saves with backup and damage detection | [`src/ui/bookmark.c`](../../src/ui/bookmark.c) |
| Parser fuzzing | libFuzzer harnesses with address and undefined-behaviour sanitizers for HTML, CSS, URL, XSS and firewall input, with seed corpora | [`fuzz/`](../../fuzz/), [`.github/workflows/fuzz.yml`](../../.github/workflows/fuzz.yml) |
| Dynamic and static analysis | Valgrind over eight test binaries and cppcheck over `src/`, both report-only | [`.github/workflows/nightly.yml`](../../.github/workflows/nightly.yml) |
| Least-privilege workflow token for CI | `permissions: contents: read` | [`.github/workflows/ci.yml`](../../.github/workflows/ci.yml) |

The README states that the sandbox, firewall, anti-fingerprinting and DNS modules are experimental and must not be relied on as a security boundary ([`README.md`](../../README.md) "Status"). This file does not count them as controls.

## Controls the design requires

- **Isolation as a requirement.** eBrowser runs as a Z3 component with isolated identity, budget and allowed data (architecture.md §5.3), once EI30 confirms the placement. Isolation claims need MPU, MMU, IOMMU, ACL or equivalent enforcement plus tests; names, containers and process boundaries alone are not isolation evidence (ADR-207 decision 10). Until then, isolation is documented as a requirement and no isolation claim is made beyond what is linked and tested (EI24).
- **Negative tests per platform.** Isolation boundaries are verified by automated negative tests on each supported platform (EI24); the register entries for application sandboxing and service isolation require attempted prohibited filesystem, network and device access to be denied at the enforcement boundary (register G10, CP07).
- **Identity.** Identity is delegated to eSec; no repository-local identity authority is used in a profile (ADR-207 decision 8).
- **Admission.** eBrowser enters an operator profile (L9) only after the EI24 tests pass and after security clearance under EI15 (ADR-207 decision 9; EI24); as a Z3 component it needs a separate identity, a tool allowlist, no ambient credentials, budgets and boundary tests (architecture.md §5.3, EI14).
- **Release authority.** Signing is a separate authority, happens in `release.yml` on tag push and never in a pull-request run, and signing credentials are not exposed to fork pull requests (ADR-205; end-to-end stage 7).
- **CI boundary.** Lanes stay inside the allowlisted workflow files under the reusable workflow guard and approval gate (EI18).

### Forbidden flows eBrowser must deny

The baseline [flow matrix](https://github.com/embeddedos-org/.github/blob/master/docs/ecosystem/baseline/flow-matrix.csv) rows F28 to F34 are forbidden flows. The end-to-end flow (stage 10, evidence lane) asks owning repositories for a negative test per forbidden flow in their `ci.yml`. Each row below is a required control; none has a negative test in this repository at `c20e17c`.

| Flow | Forbidden path | Applies to eBrowser | Required control |
| --- | --- | --- | --- |
| flow F28 | Z3 any to Z0 output or driver | Yes (browser process as Z3) | No direct path from the browser to a HAL, driver or actuator; negative test that direct access fails |
| flow F29 | Z3 any to Z1 key export or audit delete | Yes | No raw key export and no audit deletion from the browser; negative test |
| flow F30 | Z2 ordinary or Z3 any to Z4 activation or slot write | Yes | The browser cannot activate an update or write a boot slot; maintenance needs a separate role; negative test |
| flow F31 | Z5 coding agent or CI identity to Z5 production signing key | Yes (release lane) | Pull-request and agent identities cannot reach a production signing key; self-sign or self-approve attempts are rejected (ADR-205; signing-policy owner OD-11) |
| flow F32 | Z6 cloud or fleet to Z0 actuator | No (eBrowser is not a fleet service) | Not applicable |
| flow F33 | Z3 model worker to arbitrary network or device node | Not by wording (eBrowser is not a model worker) | The design has no rule for Z3 application egress; the browser's network access needs an explicit flow row with a negative test (DATA-FLOW gaps) |
| flow F34 | MQTT any topic to Z0 raw actuation | No (no MQTT client in code) | Not applicable while the browser has no MQTT path |

## Current state

The repository has compiler hardening, TLS through mbedTLS, privacy modes with documented and tested invariants, parser fuzzing, CodeQL and Scorecard, and a release workflow with checksum, SBOM and signing steps (paths above). No published GitHub release carries checksum, SBOM or signature files (checked with `gh release view` over all releases on 2026-12-15), and the three most recent `release.yml` runs failed. Isolation of the browser process is not implemented, and the README says so. No zone has been assigned to the eBrowser runtime host (EI30), no negative test exists for flows F28 to F31, and there is no ADR-207 reference record yet.

## Target state (v10.2.1)

eBrowser meets the EI24 acceptance criteria (isolation linked and tested, or removed; negative tests on each platform; JavaScript products split; no claim beyond evidence), has a zone placement under EI30, carries negative tests for flows F28 to F30 in `ci.yml` and keeps its release lane within flow F31, references ADR-207 in `decisions/RATIFY-ADR-207.md`, and is admitted to an L9 operator profile only through EI15 and EI24.

## Gaps that are not security findings

| Gap | Evidence | Tracked by |
| --- | --- | --- |
| Security documents, project metadata and release notes describe isolation and protection layers beyond what is linked and tested | [`SECURITY.md`](../../SECURITY.md) "Security Architecture" (eight layers, "138 unit tests"; `tests/CMakeLists.txt` registers 25 CTest tests); `DESCRIPTION` in [`CMakeLists.txt`](../../CMakeLists.txt); `description` in [`sbom/ebrowser-2.0.2.cdx.json`](../../sbom/ebrowser-2.0.2.cdx.json) and [`enterprise/helm/Chart.yaml`](../../enterprise/helm/Chart.yaml); "Highlights" in the release body of [`.github/workflows/release.yml`](../../.github/workflows/release.yml) | EI24, [eBrowser#123](https://github.com/embeddedos-org/eBrowser/issues/123) |
| No trust zone is assigned to the eBrowser runtime host | end-to-end flow "Where the flow breaks today" item 28; architecture.md §5.3 | EI30, [.github#62](https://github.com/embeddedos-org/.github/issues/62) |
| No negative tests for forbidden flows F28 to F31 | `rg -l "F2[89]\|F3[01]" tests` finds nothing; end-to-end stage 10 evidence lane | EI24, [eBrowser#123](https://github.com/embeddedos-org/eBrowser/issues/123) |
| The flow matrix has no row for Z3 application egress or for an L9 client of the Z2 operator API | `flow-matrix.csv`; register V1003 | tracked in [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |
| `SECURITY.md` "Supported Versions" lists 2.0.x while tags up to v3.0.1 exist | [`SECURITY.md`](../../SECURITY.md); `git tag` | [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |
| No ADR-207 reference record | `decisions/` absent at `c20e17c` | [eBrowser#122](https://github.com/embeddedos-org/eBrowser/issues/122) |

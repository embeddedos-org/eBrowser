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
| Release artifacts and their signatures | GitHub releases and `ghcr.io` | [`.github/workflows/release.yml`](../../.github/workflows/release.yml) |
| Source and build inputs | This repository and the fetched LVGL and mbedTLS sources | [`CMakeLists.txt`](../../CMakeLists.txt) |

## Trust boundaries and zones

ADR-207 defines seven trust zones. An application and parser such as eBrowser belongs in **Z3** (glossary: "Z3 model workers, apps, agents and parsers"). Release signing belongs in **Z5** (engineering, CI, simulation and offline signing). eBrowser has no role in Z0, Z1, Z2 or Z4, and the organisation architecture lists "trusted device or maintenance path" as a non-responsibility.

```mermaid
flowchart LR
  subgraph internet["Untrusted: network content"]
    web["Web servers"]
  end
  subgraph z3["Target zone Z3: eBrowser process (isolation is a requirement, EI24)"]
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
  web -->|"boundary 1: untrusted bytes"| net
  net --> parse
  parse --> shell
  shell -->|"boundary 2: file I/O"| fs
  shell -->|"boundary 3: URL hand-off"| sys
  rel -->|"boundary 4: release artifacts"| users["Users and integrators"]
  z3 -.->|"forbidden: no path to HAL or actuators (ADR-207)"| hal["Z0 device controller"]
```

## Identities, keys and signing

- **Release signing.** `release.yml` signs each package with Sigstore `cosign sign-blob` in keyless mode, using the workflow's OIDC identity (`id-token: write`), and writes `.sig.bundle` files. An optional GPG detached signature step runs only when a GPG key secret is configured. Both run on tag push, not on pull requests ([`.github/workflows/release.yml`](../../.github/workflows/release.yml), job `create-release`).
- **Container publication.** The `docker-release` job logs in to `ghcr.io` with the workflow token ([`.github/workflows/release.yml`](../../.github/workflows/release.yml)).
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

## Controls present today

| Control | What exists | Path |
| --- | --- | --- |
| Compiler and linker hardening | `-fstack-protector-strong`, `-D_FORTIFY_SOURCE=2`, `-fPIE`; on non-Apple targets `-pie` and `-z relro,-z now,-z noexecstack`; on MSVC `/GS /DYNAMICBASE /NXCOMPAT` | [`CMakeLists.txt`](../../CMakeLists.txt) |
| TLS for `https` URLs | The HTTP client creates a TLS context from `eb_tls_config_default` and sets the server name with `eb_tls_set_hostname` | [`src/network/http.c`](../../src/network/http.c), [`src/security/tls.c`](../../src/security/tls.c) |
| Privacy modes | Normal, incognito and Tor-like modes with cookie, referrer and anti-fingerprinting defaults; invariants documented and tested | [`docs/privacy-invariants.md`](../../docs/privacy-invariants.md), [`src/privacy/privacy.c`](../../src/privacy/privacy.c), `test_privacy_invariants` in [`tests/CMakeLists.txt`](../../tests/CMakeLists.txt) |
| Incognito history | Navigations in incognito tabs are not added to history | `eb_browser_navigate` in [`src/browser/browser.c`](../../src/browser/browser.c) |
| Content helpers | CSP parsing and XSS scanning functions, tested by `test_security` | [`include/ebrowser/security.h`](../../include/ebrowser/security.h), [`src/security/security.c`](../../src/security/security.c) |
| Integrity of user data on disk | Atomic bookmark saves with backup and damage detection | [`src/ui/bookmark.c`](../../src/ui/bookmark.c) |
| Parser fuzzing | libFuzzer harnesses for HTML, CSS, URL, XSS and firewall input, with seed corpora | [`fuzz/`](../../fuzz/), [`.github/workflows/fuzz.yml`](../../.github/workflows/fuzz.yml) |
| Dynamic and static analysis | Valgrind over eight test binaries and cppcheck over `src/`, both report-only | [`.github/workflows/nightly.yml`](../../.github/workflows/nightly.yml) |
| Least-privilege workflow token for CI | `permissions: contents: read` | [`.github/workflows/ci.yml`](../../.github/workflows/ci.yml) |

The README states that the sandbox, firewall, anti-fingerprinting and DNS modules are experimental and must not be relied on as a security boundary ([`README.md`](../../README.md) "Status"). This file does not count them as controls.

## Controls the design requires

- **Isolation as a requirement.** eBrowser runs as a Z3 component with isolated identity, budget and allowed data (architecture.md §5.3). Isolation claims need MPU, MMU, IOMMU, ACL or equivalent enforcement plus tests; names, containers and process boundaries alone are not isolation evidence (ADR-207 decision 10). Until then, isolation is documented as a requirement and no isolation claim is made beyond what is linked and tested (EI24).
- **Negative tests per platform.** Isolation boundaries are verified by automated negative tests on each supported platform (EI24).
- **No control path.** There is no route from an application to a HAL or actuator (ADR-207 decision 2).
- **Identity.** Identity is delegated to eSec; no repository-local identity authority is used in a profile (ADR-207 decision 8).
- **Admission.** eBrowser enters an operator profile (L9) only after the EI24 tests pass and after a security-clearance attestation under EI15 (ADR-207 decision 9; EI24).
- **Release authority.** Signing is a separate authority, happens in `release.yml` on tag push and never in a pull-request run, and signing credentials are not exposed to fork pull requests (ADR-205; end-to-end stage 7).
- **CI boundary.** Lanes stay inside the allowlisted workflow files under the reusable workflow guard and approval gate (EI18).

## Current state

The repository has compiler hardening, TLS through mbedTLS, privacy modes with documented and tested invariants, parser fuzzing, CodeQL and Scorecard, and a release workflow with checksum, SBOM and signing steps (paths above). No published GitHub release carries checksum, SBOM or signature files (checked with `gh release view` over all releases on 2026-12-15), and the three most recent `release.yml` runs failed. Isolation of the browser process is not implemented, and the README says so. There is no ADR-207 reference record yet.

## Target state (v10.2.1)

eBrowser meets the EI24 acceptance criteria (isolation linked and tested, or removed; negative tests on each platform; JavaScript products split; no claim beyond evidence), references ADR-207 in `decisions/RATIFY-ADR-207.md`, and is admitted to an L9 operator profile only through EI15 and EI24.

## Gaps that are not security findings

| Gap | Evidence | Tracked by |
| --- | --- | --- |
| Security documents, project metadata and release notes describe isolation and protection layers beyond what is linked and tested | [`SECURITY.md`](../../SECURITY.md) "Security Architecture" (eight layers, "138 unit tests"; `tests/CMakeLists.txt` registers 25 CTest tests); `DESCRIPTION` in [`CMakeLists.txt`](../../CMakeLists.txt); `description` in [`sbom/ebrowser-2.0.2.cdx.json`](../../sbom/ebrowser-2.0.2.cdx.json); "Highlights" in the release body of [`.github/workflows/release.yml`](../../.github/workflows/release.yml) | EI24, [eBrowser#123](https://github.com/embeddedos-org/eBrowser/issues/123) |
| `SECURITY.md` "Supported Versions" lists 2.0.x while tags up to v3.0.1 exist | [`SECURITY.md`](../../SECURITY.md); `git tag` | [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |
| No ADR-207 reference record | `decisions/` absent at `c20e17c` | [eBrowser#122](https://github.com/embeddedos-org/eBrowser/issues/122) |

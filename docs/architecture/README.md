# eBrowser: Architecture document set

- Status: Proposed
- Last verified against: master at c20e17c
- Organisation design: EoS v10.2.1 (`.github/docs/ecosystem/`)

This directory is the architecture document set for eBrowser, written to the organisation [architecture template](https://github.com/embeddedos-org/.github/blob/master/docs/ecosystem/architecture-template.md). The [adoption map](https://github.com/embeddedos-org/.github/blob/master/docs/ecosystem/adoption-map.md) assigns eBrowser the **standard set**: all eight files, written from the repository's own code and scaled to its size. Every current-state statement cites a path that exists at commit `c20e17c`; every target-state statement cites an organisation ADR, contract (EC), backlog item (EInn) or open decision (OD-n).

## Role in the ecosystem

The adoption map gives eBrowser the role **optional operator browser at layer L9** (operator experience). The organisation [architecture](https://github.com/embeddedos-org/.github/blob/master/docs/ecosystem/architecture.md) places it in the "EoS Applications" product family with the target responsibility "isolated browser experience" and the explicit non-responsibility "trusted device or maintenance path". In the [end-to-end flow](https://github.com/embeddedos-org/.github/blob/master/docs/ecosystem/end-to-end-flow.md) it appears only in stage 10 (Operate), as one of the optional applications (eApps, eBrowser, eOffice).

What the repository holds today:

- a C11 browser built with CMake ([`CMakeLists.txt`](../../CMakeLists.txt)): an HTML, CSS, DOM, layout and SVG engine (`src/engine/`), an HTTP/1.1 client with TLS through mbedTLS (`src/network/`, `src/security/`), an LVGL-based browser shell (`src/browser/`, `src/render/`) and three platform ports (`port/sdl2/`, `port/eos/`, `port/web/`);
- three separate JavaScript products that do not use the C engine: a React web app ([`web-app/package.json`](../../web-app/package.json)), an Expo mobile app ([`mobile/package.json`](../../mobile/package.json)) and a Manifest V3 browser extension ([`extension/manifest.json`](../../extension/manifest.json));
- deployment assets ([`enterprise/`](../../enterprise/)) and documentation ([`docs/`](../../docs/)).

```mermaid
flowchart LR
  operator["Operator"] --> l9["L9 operator experience"]
  l9 --> ebrowser["eBrowser (optional, C11 browser)"]
  l9 --> eoffice["eOffice (optional)"]
  ebrowser -.->|"target: Z3 admission (ADR-207, EI24)"| profile["Operator profile"]
  eapps["eApps (L10 catalogue)"] -.->|"carries a copy today (EI21)"| ebrowser
  stage10["End-to-end stage 10: Operate"] --- ebrowser
```

## Audited maturity

**Alpha** (Phase 1 audit, 2026-12-15, as printed in the adoption map). The adoption map prints no audit IDs for eBrowser. The repository's own [`README.md`](../../README.md) labels the project "Experimental"; the two labels differ (see Gaps).

## Document index

| File | Content |
| --- | --- |
| [SYSTEM-OVERVIEW.md](SYSTEM-OVERVIEW.md) | Purpose, scope, context, build targets |
| [COMPONENT-DESIGN.md](COMPONENT-DESIGN.md) | CMake libraries, public headers, ports and extension points |
| [DATA-FLOW.md](DATA-FLOW.md) | Navigation pipeline, data objects, persistence, evidence records |
| [DEPENDENCY-GRAPH.md](DEPENDENCY-GRAPH.md) | Pinned dependencies, library link graph, organisation repositories |
| [EXECUTION-FLOW.md](EXECUTION-FLOW.md) | Entry points, navigation sequence, CI and release flow |
| [ERROR-HANDLING.md](ERROR-HANDLING.md) | Return-code model, fallbacks, recovery, pass/fail/not-run |
| [SECURITY-ARCHITECTURE.md](SECURITY-ARCHITECTURE.md) | Assets, trust boundaries, controls present and required |

## Organisation ADRs

| ADR | Relation | Ratification status in this repository |
| --- | --- | --- |
| [ADR-207](https://github.com/embeddedos-org/.github/blob/master/decisions/ADR-207-runtime-domains-trust-zones-and-local-control-authority.md) C/I/O/A domains, seven trust zones Z0 to Z6, local control authority | Reference (ref) | Not started: `decisions/RATIFY-ADR-207.md` does not exist at `c20e17c` (the repository has no `decisions/` directory). ADR-207 records the eBrowser consequence as "identity delegated to eSec; eBrowser isolation labelled a requirement". |

ADR-205 (signing as a separate authority) and ADR-208 (typed evidence; a timeout or a stub is never a pass) are cited in target-state sections for the constraints they place on release and test evidence; eBrowser does not ratify them.

## Contracts produced and consumed

The [contract index](https://github.com/embeddedos-org/.github/blob/master/docs/ecosystem/contracts/contract-index.csv) names eBrowser as neither producer nor consumer of any contract (EC01 to EC19). EC19 (media buffer) lists "operator UI" as a consumer without naming a repository. The interface between an L9 operator browser and the gateway operator API (`apid`, owner TBD) has no contract; see [DATA-FLOW.md](DATA-FLOW.md#gaps).

## Backlog items owned

| Item | Title | Priority and gate | GitHub issue |
| --- | --- | --- | --- |
| EI24 | eBrowser isolation implementation | P2, G9; depends on EI15 | [eBrowser#123](https://github.com/embeddedos-org/eBrowser/issues/123) |

Items owned by other repositories that act on eBrowser: EI21 (eApps replaces vendored copies, including its eBrowser copy, with pinned refs), EI16 (release titles and maturity claims), EI18 (allowlisted workflows, no `|| true` in required jobs) and EI15 (private security advisories gate profile entry).

## Repository-local ADRs

None. The repository has no `decisions/` or `docs/adr/` directory at `c20e17c`. Design notes that act as local decisions live in [`docs/privacy-invariants.md`](../../docs/privacy-invariants.md) (dated privacy-mode decisions) and in comments in [`src/security/CMakeLists.txt`](../../src/security/CMakeLists.txt).

## Organisation design

- Package: <https://github.com/embeddedos-org/.github/tree/master/docs/ecosystem>
- End-to-end flow: <https://github.com/embeddedos-org/.github/blob/master/docs/ecosystem/end-to-end-flow.md>
- Adoption issue: [eBrowser#122](https://github.com/embeddedos-org/eBrowser/issues/122)
- Backlog issues: [EI24, eBrowser#123](https://github.com/embeddedos-org/eBrowser/issues/123)
- Related repository issue: [eBrowser#120](https://github.com/embeddedos-org/eBrowser/issues/120) (workflow consolidation and approval gate)

## How to keep this set current

- Re-check every cited path and update "Last verified against" in each file whenever a file here is edited.
- Change COMPONENT-DESIGN, DEPENDENCY-GRAPH and SECURITY-ARCHITECTURE in the same pull request that changes the browser link line in [`src/browser/CMakeLists.txt`](../../src/browser/CMakeLists.txt) or [`port/CMakeLists.txt`](../../port/CMakeLists.txt).
- Change EXECUTION-FLOW in the same pull request that adds, removes or renames a workflow under [`.github/workflows/`](../../.github/workflows/).
- Do not record security findings here. They go through private advisories (EI15).
- Close a gap only by citing the commit or file that closes it.

## Current state

The set is new at `c20e17c`. An older single-file description exists at [`docs/architecture.md`](../../docs/architecture.md); it predates several modules and differs from the code in places (see [COMPONENT-DESIGN.md](COMPONENT-DESIGN.md#gaps)).

## Target state (v10.2.1)

eBrowser references ADR-207 with `decisions/RATIFY-ADR-207.md`, keeps this set current, links EI24 from its README, and makes no isolation or maturity claim beyond what is linked and tested (EI24, EI16).

## Gap tracking

The gaps in this set that no existing backlog item covered are tracked in [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) (one checklist; P1 gaps have their own linked issues). Organisation-level gaps found in the same pass became backlog items EI27 to EI35 in the [ecosystem backlog](https://github.com/embeddedos-org/.github/blob/master/docs/ecosystem/backlog/ecosystem-backlog.yaml).

## Gaps

| Gap | Evidence | Tracked by |
| --- | --- | --- |
| No ADR-207 reference record and no ADR directory | `decisions/` and `docs/adr/` absent at `c20e17c`; ADR-207 ratification table lists `decisions/RATIFY-ADR-207.md` for eBrowser | [eBrowser#122](https://github.com/embeddedos-org/eBrowser/issues/122) |
| Repository README states a different maturity and tier than the organisation design | [`README.md`](../../README.md) says "Experimental" and "tier E, Domain & products"; adoption map says audited Alpha, role L9 | [eBrowser#122](https://github.com/embeddedos-org/eBrowser/issues/122) |
| The adoption map contradicts itself on eBrowser backlog ownership | `adoption-map.md` table row lists EI24; the note below the table says eBrowser "owns no item in this edition" | fixed in embeddedos-org/.github#44 |
| Organisation scaffold files are duplicated in this repository | [`SECURITY-STANDARDS.md`](../../SECURITY-STANDARDS.md), [`QUALITY.md`](../../QUALITY.md), [`TESTING.md`](../../TESTING.md), [`VERIFY.md`](../../VERIFY.md), [`HANDOFF.md`](../../HANDOFF.md), [`MODES.md`](../../MODES.md), [`ORCHESTRATION.md`](../../ORCHESTRATION.md) carry `generated: eos-ai-scaffold`; architecture.md §14 says `.github` holds the one canonical set and each repository keeps only AGENTS, MEMORY and TASKS | [eBrowser#124](https://github.com/embeddedos-org/eBrowser/issues/124) |

---
title: 'DW-7: narrow the P2 trusted scope record and prove narrowing'
type: chore
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
ticket: ''
created: '2026-12-31'
status: built
baseline_revision: 'f78e656b83a7561d0332a1b3eae8e1ea90cc452a'
route: full
route_source: auto
risk: medium
review: quick
review_source: pinned
lenses_ran: [quick]
review_loop_iteration: 0
followup_review_recommended: false
context:
  - tests/architecture/inventory.md
warnings: []
deferred: []
---

<intent-contract>

## Intent

**Problem:** The P2 trusted scope record `tests/architecture/scopes/13-2-isolate-approved-simulation-values.json` allows broad `src/simulation/**`, `src/interaction/**`, `tests/simulation/**` and `tests/architecture/**` trees instead of the files changed in commit `a7886bebb108e139b41f7cccc111eab0f08962c7`, but the scope guard rejects any narrowing because replacement patterns are not literal trusted entries.

**Approach:** Let the scope guard accept candidate `allowed_paths` that narrow the trusted record, including exact paths and narrower trailing-`/**` subroots already covered by a trusted pattern, while continuing to reject any widening; narrow the P2 record to the exact old and new paths changed by `a7886be`; add a positive narrowing fixture with widening rejection; and document the narrowing rule.

## Boundaries & Constraints

**Always:**
- Keep trusted `base` and `ticket` immutable and keep every `untrusted-scope-rewrite` rejection for widening.
- Preserve the existing exact-pattern trusted-record lookup from the introduction commit.
- Include both old and new paths of renamed files in the narrowed P2 record, because the guard examines both rename sides.

**Never:**
- Do not edit the deferred-work ledger or any historical story result file.
- Do not modify any file listed in `a7886be` except the P2 scope record itself; this deferred bundle changes only `tests/architecture/guard.py`, `tests/architecture/test_guards.py`, `tests/architecture/inventory.md` and that scope record.

</intent-contract>

## Code Map

- `tests/architecture/guard.py` -- `glob_match` (66-92) and `_path_allowed` (2575-2576) define path matching; `scope_violations` (2579-2722) loads the trusted scope, computes `trusted_patterns`/`extra` (2652-2660), and chooses the active scope.
- `tests/architecture/scopes/13-2-isolate-approved-simulation-values.json` -- `allowed_paths` (7-22) is the P2 record to narrow from globs to the exact paths changed in `a7886bebb108e139b41f7cccc111eab0f08962c7`.
- `tests/architecture/test_guards.py` -- `make_scope_repo` (1392-1421), `run_scope` (1424-1429), existing trusted-scope tests (1494-1509), and fixture registration (2729-2743).
- `tests/architecture/inventory.md` -- current scope policy paragraph (lines 69-75) documents trusted lookup and rewrite rejection.

## Tasks & Acceptance

**Execution:**
- [x] `tests/architecture/guard.py` -- Replace the exact-membership `extra` test with a helper that accepts a candidate pattern only when it is identical to a trusted pattern, is a literal path matched by a trusted pattern, or is a glob whose literal prefix lies under a trusted trailing `/**` root; keep the `untrusted-scope-rewrite` violation and trusted-scope fallback for any widened pattern -- permits safe narrowing while preserving fail-closed widening rejection.
- [x] `tests/architecture/scopes/13-2-isolate-approved-simulation-values.json` -- Replace the broad `allowed_paths` entries with the sorted exact paths changed by `a7886bebb108e139b41f7cccc111eab0f08962c7` (including both sides of each rename and the scope record itself) -- makes the P2 trusted scope describe only the actual P2 change set.
- [x] `tests/architecture/test_guards.py` -- Add a scope fixture that narrows a trusted record to a literal path subset and asserts the scope check passes, then widens the same record with an untrusted pattern and asserts `untrusted-scope-rewrite` is reported; register it with the scope fixtures -- proves the new behavior at the guard CLI surface.
- [x] `tests/architecture/inventory.md` -- Document that a follow-up scope record may narrow but never widen trusted `allowed_paths`, including the accepted subset forms and rejection result -- records the policy rule.

**Acceptance Criteria:**
- WHEN a candidate scope record keeps the trusted `base` and `ticket` and replaces trusted `allowed_paths` with a literal path matched by a trusted pattern and narrower subroot globs only, the scope guard shall exit 0.
- WHEN a candidate scope record adds any pattern not covered by a trusted allowed pattern, the scope guard shall exit non-zero and report `untrusted-scope-rewrite`.
- WHEN the P2 scope record is parsed, its `allowed_paths` list shall equal the exact old and new file paths reported for commit `a7886bebb108e139b41f7cccc111eab0f08962c7` with no glob patterns.
- WHEN the architecture guard fixture suite runs, the new narrowing fixture shall pass alongside all existing scope fixtures.

## Implementation Notes

- Narrowed the P2 record to the 51 exact old and new paths reported for `a7886bebb108e139b41f7cccc111eab0f08962c7`, including both rename sides and the scope record; verified against `git show --name-status -M` with no globs remaining.
- Added `_scope_pattern_covered` in `tests/architecture/guard.py`; canonicalizes candidate patterns, accepts exact trusted patterns, literal paths matched by trusted patterns, and narrower globs whose literal prefix lies under a trusted trailing `/**` root; widened entries still produce `untrusted-scope-rewrite`.
- Added `test_scope_narrowing_accepted_and_widening_rejected` in `tests/architecture/test_guards.py`; suite now reports 131 passed, 0 failed.
- No C++ source or desktop target changed; the full desktop gate remains owned by the bmad-loop orchestrator verify step.

## Plan Change Log

## Review Triage Log

### 2026-12-31 — Review pass
- verdicts: 1 findings — high 0, medium 0, low 1, false 0, maybe-false 0
- findings:
  - `[low]` `[patch]` `_scope_pattern_covered` treated `[` as a glob metacharacter although `glob_match` matches it literally, rejecting a literal candidate path containing `[` under a non-`/**` trusted pattern — fixed by checking only `*` and `?` in `tests/architecture/guard.py`; guard check and 131/131 fixtures re-ran successfully.

### 2026-12-31 — Review pass (follow-up)
- verdicts: 0 findings — high 0, medium 0, low 0, false 0, maybe-false 0
- findings:

## Design Notes

A candidate pattern is covered by the trusted record when its matched path set is a subset of the trusted patterns. Literal paths use the existing `glob_match` against trusted patterns. A candidate glob is accepted only under a trusted trailing `/**` root when its literal prefix starts with that root; this covers narrower directory roots without attempting general glob-language inclusion and fails closed for anything else. The P2 narrow list must include both rename sides because `scope_violations` records old and new paths for rename statuses.

## Verification

**Commands:**
- `python3 tests/architecture/guard.py check --root . --allowlist tests/architecture/allowlist.json` -- expected: `OK` with exit 0.
- `python3 tests/architecture/test_guards.py --root .` -- expected: all fixtures pass including the new narrowing fixture.

## Auto Run Result

Status: built
Summary: Follow-up review pass on the built change. The scope guard accepts narrowing trusted `allowed_paths` while still rejecting widening, the P2 trusted scope record lists only the exact paths changed by `a7886be`, the narrowing fixture covers subset acceptance and widening rejection, and the policy is documented. No code changes were needed in this pass.
Files changed:
- `tests/architecture/guard.py` -- added `_scope_pattern_covered` and used it for the trusted-scope narrowing check.
- `tests/architecture/scopes/13-2-isolate-approved-simulation-values.json` -- narrowed `allowed_paths` to the 51 exact old/new paths from `a7886be`.
- `tests/architecture/test_guards.py` -- added the narrowing-accepted/widening-rejected scope fixture.
- `tests/architecture/inventory.md` -- documented the narrowing-only rule and fallback behavior.
Review findings breakdown: This pass reported 0 findings; 0 patches applied, 0 deferred, 0 rejected. Earlier pass: 1 finding (low) patched; 0 deferred; 0 rejected.
Follow-up review recommendation: false — follow-up pass patched nothing, so the work has converged.
Verification performed:
- `python3 tests/architecture/guard.py check --root . --allowlist tests/architecture/allowlist.json` — `OK`, exit 0.
- `python3 tests/architecture/test_guards.py --root .` — 131 passed, 0 failed.
- Architecture guard fixtures and guard check re-ran on the unchanged code state during finalization.
Residual risks: None identified; the full desktop gate is orchestration-owned and was not run by this dev session.


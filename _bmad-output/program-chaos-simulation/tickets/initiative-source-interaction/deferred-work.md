### DW-1: tests/gui/TESTING.md still describes the full desktop run as including "ten Qt-free suites".
origin: spec-deferred 894becf30582
location: tests/gui/TESTING.md:29
source_spec: `tickets/epic-source-interaction-boundary/tickets/story-establish-an-independent-model-boundary-result.md`
severity: low
reason: Pre-existing stale count at baseline 3c296735ab8a0f81576c610ebedd01143f386a60 (eleven Qt-free tests existed before L1; twelve after L1). The GUI-owned guide is outside the trusted L1 scope and no source or test defect results from the stale prose; update it with GUI owner approval.
status: done 2026-12-31
resolution: already resolved: tests/gui/TESTING.md:34 no longer states a Qt-free suite count; it says the run covers 'all Qt-free suites sequentially; the central index owns the current roster and count' (commit 0b510f4, after the stale 'ten Qt-free' text was replaced in 1a48110 with 'eleven Qt-free ... (thirteen tests total)').

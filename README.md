# Test suites for the history-tree simulator

This branch (`tests/iso-harness`) holds test code only. The suites never change the simulator:
they copy `src/`, `networks/` and `website/` out of the refs under test with `git archive` and build or
serve the copies. The refs are `origin/main` (**Original**, which builds the tree by merging per-agent
views with `MergeHistoryTrees`) and `origin/feature/improve_algorithm` (**Current**, the implementation
the thesis describes, which builds one level per round directly).

```
scripts/setup.sh            emsdk, SDL3 headers, Playwright (source it)
scripts/run_all.sh          one entry point: every suite, one RESULT line each (quick | full)
tests/lib/                  shared C helpers: SDL stubs, RNG, canonical labels and reports, network generators
tests/equivalence/          Original vs Current: trees, leaves, vistas, both counting algorithms, bounds
tests/incremental/          Current: random UI edit sequences vs rebuilding the same network
tests/static/               locale completeness (en/ja, page lookups, C messages)
tests/e2e/                  the built page in headless Chromium
baseline/                   last accepted summaries and the list of known differences (K1..K6)
```

## Run

```bash
source scripts/setup.sh                 # once per machine; sets SDL3_INCLUDE, NODE_PATH, emcc
scripts/run_all.sh                      # about 6 minutes
scripts/run_all.sh full                 # adds the heavy equivalence batch (about 30 minutes)
```

Single suites:

```bash
tests/equivalence/build.sh [ORIG_REF] [CUR_REF]          # into $ISO_WORK (default /tmp/iso)
tests/equivalence/compare.sh 2000                        # saved networks + seed/lseed 2000 + cseed 500
ISO_MAXN=40 ISO_MAXR=100 ISO_SEED0=100000 tests/equivalence/compare.sh 300   # heavy
ISO_DUMP="lseed 205" node $ISO_WORK/cur/iso.js 2000 > dump.txt                # every node of one network
tests/incremental/run.sh 300 40                          # small/assume batches 300 sequences, big 40
EP_SEED=70 EP_TRACE=1 node $EDIT_WORK/ep.js inc 300       # replay one sequence, actions on stderr
node tests/static/check_locales.js website src           # on a checkout or an archive of Current
node tests/e2e/page.test.js website
```

## What each suite checks

### tests/lib (shared)
- `canon.c`: the canonical label of a node is a hash of (parent label, input, outdegree, sorted
  multiset of (observed label, multiplicity)), the data that defines an anonymity class, so it does
  not depend on sibling order. `Report()` prints, per network: `tree` (digest of all levels), `leaf`
  (each agent's leaf, agents by id), `vista` (per agent and round, the visible nodes), `algo1`/`algo2`
  (per agent at the last round: visible (label, guess, counted) and the root output), `counted`
  (the counted nodes), and the check lines below. Optional `order` line (sibling and red-edge order,
  meaningful only within one build).
- `netgen.c`: random networks (`seed`: anything; one-leader: exactly one input-0 agent and a random
  spanning tree of two-way links every round), the saved-file parser, snapshot/restore (rebuild the
  same network in a new `Network`), `MeetsAssumptions()`.
- `build.sh`: `extract_ref`, `build_node_js` (Emscripten for node; SDL calls stubbed).

### tests/equivalence (Original vs Current)
Batches: every saved network (outAware 0 and 1), `seed k` (no restrictions), `lseed k` (assumptions
hold), `cseed k` (assumptions hold and R in [3n, 4n]).

| line | expected |
|---|---|
| `tree`, `leaf`, `vista` | identical in both builds (hard failure otherwise) |
| `problems N` (duplicate labels in a level) | 0 |
| `algo1/algo2` root on `lseed`/`cseed` | identical; terminating outputs n or -1; on `cseed` both output n |
| `wrongCounted` (counted with a value that is not the true anonymity) | none on `lseed`/`cseed` |
| `badGuess` (a visible node with guess 0 or below -1) | none on `lseed`/`cseed` |
| `notConverged` (R >= 3n, root output not n) | none |
| `boundMiss` (`cseed`: an agent's output becomes n for good after round 2n-2 stabilizing / 3n-2 terminating) | none; the summary prints the worst `first - limit` |
| other `algo`/`counted` differences | see K1, K2, K4 |

### tests/incremental (Current only)
`edit_parity.c` mirrors, function by function, what `src/events.c` calls for each key and mouse
action (keep the two in step), and applies random sequences: insert/delete/clear rounds in the middle
and at the end, one-way/two-way links in one or all rounds, link removal, input changes (agent or all
agents of a tree node), adding and deleting agents, outdegree toggle, and selection changes between
edits (agent, tree node, arrows, Esc, Tab, Space). Mode `inc` uses the incremental paths
(`ExecuteNetworkFromRound`, `ReExecuteLastRound`, `AppendLastRound`, `RollBackLastRound`); mode `full`
runs the same sequence with every rebuild replaced by `ExecuteNetwork()`. After each checked edit both
print the canonical report; at the end of each sequence `inc` also rebuilds the network from scratch
in a new `Network` (`RESTORE_DIFF` lists the kinds of lines that differ). Batches: `small` (n<=9,
R<=30, any edit), `assume` (one leader, only edits that keep the assumptions), `big` (n<=40, R<=100,
every 4th edit checked, vistas sampled every 9th round). A short AddressSanitizer run catches memory
errors.
Hard failures: tree/leaf/vista or sibling-order differences, a different root output or a check line
on a step whose network meets the assumptions (`assume=1`), a crash, an ASan report.
Accepted: K3.

### tests/static/check_locales.js
en.js and ja.js have the same keys recursively (array lengths, function arity, no empty strings);
every key that index.html (`data-i18n*`) and ui.js look up exists in both; every literal
`DisplayMessage` of the C code has a Japanese translation.

### tests/e2e/page.test.js
Serves `website/` locally, loads the fixed tutorial network, and checks: insert/delete/clear round,
next/previous round, the statistics panel against the WASM getters, the algorithm buttons (with
R >= 3n both output n), Student mode OFF (default) shows no explanation output and records no events
in WASM while running, stepping and hovering, Student mode ON shows the cut explanation, the language
switch, and no page or console errors. External hosts are blocked (K6).

## Reading failures
- `RESULT <suite> FAIL`: the lines above it name the kind. For equivalence, `diffs.txt` in
  `$ISO_WORK` counts differing lines by batch and kind; find the network with
  `paste -d'|' orig.main.txt cur.main.txt | awk -F'|' '/^[^ ]/{h=$1} $1!=$2{print h; exit}'` and dump
  it with `ISO_DUMP`. For incremental, `diff.<batch>.txt` lists the kinds; replay with
  `EP_SEED`/`EP_TRACE`.
- A difference that is not in `baseline/known_differences.md` is a finding; add it there only once it
  is understood and accepted, and update the summaries in `baseline/`.

## Baseline history
- 2026-12-18 (orig 94d149d, cur 25ad8e5): first iso_compare run, 4,060 networks, 20,981 agents,
  328,548 agent-rounds; no tree/leaf/vista difference; K1, K4.
- 2026-12-27 (orig 47daf03, cur 9d0e317): suites reorganised (this layout); added `cseed`, bound
  checks, `badGuess`, the incremental and e2e suites, the locale check. Equivalence unchanged on
  `lseed`; K2 new (db602e2), K3 found by the incremental suite. Summaries in `baseline/`.

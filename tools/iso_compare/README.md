# iso_compare: Original vs Current equivalence test

Test tooling only. It never changes the simulator's sources: `build.sh` copies `src/` out of two
git refs and compiles each copy together with `iso_compare.c` into a node program with Emscripten.

- **Original**: `origin/main`, which builds the history tree by merging per-agent views (`MergeHistoryTrees`).
- **Current**: `origin/feature/improve_algorithm`, which builds it directly, one level per round, with the leader's node first.

## What it checks

Every node gets a canonical label: a hash of (parent label, input, outdegree, sorted multiset of
(observed label, multiplicity)). The label does not depend on sibling order or entity order, so
both builds must print the same lines when their trees are isomorphic.

| line | meaning | expected |
|---|---|---|
| `tree` | digest of the whole final history tree | identical |
| `leaf` | label of each agent's leaf (agents by id, not index) | identical |
| `vista` | per agent and round, the labels of the nodes shown as visible | identical |
| `algo1` / `algo2` | stabilizing / terminating run to the last round: (label, guess, counted) on visible nodes, and the root's guess | see baseline |
| `counted` | the counted nodes only | see baseline |
| `wrongCounted` | counted nodes whose guess is not the true anonymity | never on `lseed` |
| `problems N` | two nodes with the same label in one level | 0 |

The networks are:
- **files**: the saved networks given on the command line, each with outAware 0 and 1.
- **`seed k`**: random networks with no restrictions. They may have several leaders or none, one-way links, or rounds that are not connected.
- **`lseed k`**: random networks that meet the algorithms' assumptions. There is exactly one leader (input 0), and every round is connected through two-way links.

## Run

```bash
git clone --depth 1 https://github.com/libsdl-org/SDL /tmp/SDL   # headers only
export SDL3_INCLUDE=/tmp/SDL/include                             # needs emcc on PATH (emsdk)
tools/iso_compare/build.sh                      # or: build.sh <orig-ref> <cur-ref>
tools/iso_compare/compare.sh 2000               # saved networks + 2000 seed + 2000 lseed
ISO_MAXN=20 ISO_MAXR=60 ISO_SEED0=100000 tools/iso_compare/compare.sh 200   # heavier networks
ISO_DUMP="lseed 205" node /tmp/iso/orig/iso.js 2000 > /dev/null   # print every node of one network
```

## Baseline (2026-12-18, orig 94d149d, cur 25ad8e5, 2000 seeds, n<=9, R<=30)

This run covered 4,060 networks, 20,981 agents and 328,548 agent-rounds.

- **tree / leaf / vista**: 0 differences. **problems**: 0 in both builds.
- **algo1 (stabilizing)**
  - `lseed`: 0 differences.
  - `seed`: 8 differences, all in `seed 475`. That network has one-way links, which is outside the algorithm's assumptions. The root guess was 10 in Original and 12 in Current; the true value is 8, so both are wrong.
- **algo2 (terminating)**
  - `lseed`, root guess: identical everywhere. It is always n or -1 (not halted).
  - `lseed`, `wrongCounted`: 0 in both builds.
  - `lseed`, other differences: 695 agents differ only in tentative (uncounted) guesses, and 48 agents differ in the set of counted nodes by about one node. In 31 of those Original had counted more, in 17 Current had.
  - Example `lseed 1985`: of two input-2 siblings, Original guesses one and Current guesses the other.
  - Example `lseed 205`: Original has counted one level-2 node that Current has not guessed yet. Both values are correct.
  - Saved networks: DefaultNetwork2, DirectedCounterexample, LowerStatic3d and StabilizingCounterexample have the same root but different intermediate guesses.
- **Cause**: the algorithm sources are the same in both refs, apart from comments and the Student-mode gates. They break ties by node index (the first exposed pair, the first unguessed child), so sibling order changes the intermediate state. The trees and vistas themselves are isomorphic.

A new kind of difference is a finding. Examples: any `tree`/`leaf`/`vista` difference, any `wrongCounted` on `lseed`, or a different root guess on `lseed`.

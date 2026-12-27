# Known differences (not findings)

Each entry has an id that the suites' summaries and the weekly Issues refer to. A difference that
matches none of these is a new finding. Machine-readable summaries of the last accepted run are
next to this file (`equivalence-2000.txt`, `equivalence-heavy.txt`, `incremental.txt`).

| id | where | what | why it is accepted |
|---|---|---|---|
| K1 | equivalence, `lseed`/`cseed`/files, `algo2` and `counted algo2` with `sameRoot` | Original and Current reach different *intermediate* terminating-algorithm states (which uncounted node is guessed, which nodes are counted so far) | the algorithms break ties by node index (first exposed pair, first unguessed child) and by red-edge order; sibling order differs between the builds, the trees are isomorphic. Root outputs on `lseed`/`cseed` are identical (n or -1). Baseline 2026-12-18: 695 + 48 lines on `lseed` at 2000 seeds; unchanged 2026-12-27. |
| K2 | equivalence, `seed` and multi-leader files (3LeadersA/B, Conway), `algo2` incl. `diffRoot`; `badGuess`, `wrongCounted` on `seed` | Current's terminating algorithm differs from Original's outside the assumptions | intended change db602e2 (2026-12-18): `CumulativeMultiplicities` sums the children's guesses instead of their true anonymities. Outside the assumptions (several leaders) it now sums `-1` for uncounted children, which also gives guesses `0` that are then *counted* (`badGuess`). See the 2026-12-27 Issue: reported as a finding of low severity, kept here so the suite stays green. |
| K3 | incremental (inc vs full, restore-from-scratch), `order-redEdges` and the algorithm lines that come with it | after edits, the same network gives a different red-edge order, and the counting algorithms' intermediate states (on networks outside the assumptions also root outputs) differ | `history_tree.c` keeps each node's observations sorted by the observed node's *address*, so the order depends on allocation history; `Guessable` and `CumulativeMultiplicities` scan in that order. Tree, leaves, vistas and sibling order never differ. On edits that keep the assumptions, root outputs never differ. Reported 2026-12-27 as a determinism finding. |
| K4 | equivalence, `seed 475`, `algo1 diffRoot` (8 lines) | stabilizing root 10 (Original) vs 12 (Current), true 8 | one-way links, outside the assumptions; both wrong. |
| K5 | equivalence, `lseed`, root `other` for `algo1` (19) and `-1` | the stabilizing algorithm has not converged on short networks (R < 2n-2) | expected; `cseed` (R >= 3n) has root = n everywhere. |
| K6 | e2e note "blocked external requests: unpkg.com/lucide@latest" | the page loads its icons from a CDN, unpinned (`@latest`) | the test blocks external hosts so it does not depend on the network; the page works without the icons. |

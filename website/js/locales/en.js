// ── English locale ─────────────────────────────────────────────────────────
// All user-visible English strings. Add new keys here, then mirror in ja.js.

const LOCALE_EN = {

    algoInfo: [
        null,
        {
            title:      'Stabilizing Counting Algorithm',
            desc:       'Agents exchange vistas each round. The algorithm finds the first non-branching level in its vista and uses red-edge multiplicity ratios to propagate anonymity estimates from the leader. Early guesses may be wrong, but the output is guaranteed to stabilise on the correct count n by round 2n \u2212 2.',
            boundLabel: 'Stabilizes by round',
            bound:      n => n > 0 ? `2n \u2212 2 = ${2 * n - 2}` : '\u2014',
        },
        {
            title:      'Terminating Counting Algorithm',
            desc:       'A stronger variant: the algorithm halts only after a correctness certificate (guessers, heavy nodes, and verified isles/cuts). It never commits an incorrect answer. The cost is a later bound: termination by round 3n \u2212 2.',
            boundLabel: 'Terminates by round',
            bound:      n => n > 0 ? `3n \u2212 2 = ${3 * n - 2}` : '\u2014',
        },
    ],

    tutorial: [
        { title: 'Welcome to the Tour',   text: 'A quick walkthrough of the main UI areas. Press Next to continue, \u2190 Prev to go back, or \u2715 to close at any time.',                                                                                                                                                                                                                                                          sel: null           },
        { title: 'The Canvas',            text: 'The main area is split in two. Left: the network \u2014 anonymous agents (circles). Right: the History Tree \u2014 the network-wide merged history. Each agent holds a Vista (partial history); select an agent or node to highlight its Vista on the right. Two agents are indistinguishable iff their vistas are isomorphic.', sel: '#canvas-wrap' },
        { title: 'Dynamic Rounds',        text: 'Edges can change every round \u2014 that\u2019s what makes the network dynamic. Use \u25b2 / \u25bc in the toolbar or the scroll wheel on the canvas to step through rounds and watch the topology evolve.',                                                                                                                                                                          sel: '#btn-prev-round' },
        { title: 'Counting Algorithms',   text: 'Activate Stabilizing or Terminating to run a counting algorithm. A banner appears below the toolbar with a description of the algorithm and its theoretical round bound.',                                                                                                                                                                                                            sel: '.algo-group'  },
        { title: 'Executing Steps',       text: 'Select an agent or History Tree node, then press \u25b6 Step (or Space) to run one algorithm step. Node colours change on the selected agent\u2019s Vista.',                                                                                                                                                                                                      sel: '#btn-step'    },
        { title: 'Loading Networks',      text: 'Click Load to open an example from the networks/ folder. DefaultNetwork2.txt is a good starting point; BoldiVigna.txt is a well-known example from the research literature.',                                                                                                                                                                                                         sel: '#btn-load'    },
        { title: 'Network Stats',         text: 'The Network Stats panel (bottom-left): agent count n, round count T, distinguishable classes, and uniquely identified agents.',                                                                                                                                                                                                                  sel: '#net-stats'   },
        { title: 'All Done!',             text: 'You\u2019re ready to explore! Open Glossary for key term definitions and Help (H) for keyboard shortcuts. Try loading different networks and comparing how both algorithms behave.',                                                                                                                                                                                                   sel: null           },
    ],

    guidedStab: [
        { title: 'Stabilizing vs Terminating',                    body: 'Learn focuses on what makes the two counting algorithms different. We start with Stabilizing: it may show provisional (even wrong) guesses, then settle on the correct n. It never announces \u201cdone\u201d. Tour covers the UI if you need a refresher.',                                                                 action: null,                                                        highlight: null            },
        { title: 'This Demo Network',                             body: 'Six agents, ten dynamic rounds. L is the unique leader (input 0); the others start identical. Early on, some agents stay indistinguishable, so any count based on incomplete evidence can only be a guess. The view starts at the last round: a vista only covers rounds up to the current one, so the algorithms need it there.',                                                                                                               action: null,                                                        highlight: null            },
        { title: 'Enable Stabilizing',                            body: 'Click Stabilizing. The banner shows the guarantee: the output stabilises by round 2n \u2212 2 (here at most 10). Stabilising means the value stops changing \u2014 not that the algorithm halts.',                                                                                                                       action: 'Click the Stabilizing button',                              highlight: '.algo-group'   },
        { title: 'Select an Agent',                               body: 'Left-click any agent on the left. The algorithm runs on that agent\u2019s vista (its partial history tree).',                                                                                                                                                                                                        action: 'Left-click any agent in the left panel',                    highlight: null            },
        { title: 'Take One Step',                                 body: 'Press \u25b6 Step (or Space). The algorithm looks for a non-branching level and spreads anonymity estimates from the leader using red-edge ratios. Watch the History Tree colours change.',                                                                                                                             action: 'Press \u25b6 Step or Space',                                highlight: '#btn-step'     },
        { title: 'Provisional Guesses',                           body: 'L turns green (anonymity 1). Symmetric groups often start yellow \u2014 guesses, not proven facts. Red means an incorrect guess. Stabilizing is allowed to be wrong before it settles; that is the defining risk. Check the colour legend (bottom-right).',                                              action: null,                                                        highlight: '#node-legend'  },
        { title: 'Why Not Halt Here?',                            body: 'A vista can look \u201cfinished\u201d while still missing agents or links. Stopping as soon as a plausible n appears can lock in a wrong answer. Stabilizing therefore keeps going until the value stops changing \u2014 it has no halt certificate.',                                                                      action: null,                                                        highlight: null            },
        { title: 'Step Until It Settles',                         body: 'Keep pressing \u25b6 Step. When the History Tree root turns green and shows 6, the guess has stabilised on n = 6. The algorithm still does not halt; it simply will not change that answer later (within the bound). If nothing changes, check that the current round is the last one (\u2193).',                                                                                                 action: 'Keep pressing \u25b6 Step until the root shows 6 in green', highlight: '#btn-step'     },
        { title: 'Stabilized \u2014 No \u201cDone\u201d Signal', body: 'Stabilizing reached the correct count, but never proved it was safe to stop. Open the Terminating tab to see the stronger guarantee: halt only after a certificate, at the cost of a later round bound (3n \u2212 2).',                                                                                                   action: null,                                                        highlight: null            },
    ],

    guidedTerm: [
        { title: 'Terminating: Halt With a Proof',                body: 'Terminating only outputs n when evidence proves the count is correct, then stops. Unlike Stabilizing, it never commits a wrong answer. The trade-off: it may need more rounds (bound 3n \u2212 2 instead of 2n \u2212 2). Same 6-agent network.',                                                                          action: null,                                                        highlight: null            },
        { title: 'Enable Terminating',                            body: 'Click Terminating. The banner updates to the 3n \u2212 2 bound (at most 16 rounds for n = 6).',                                                                                                                                                                                                                     action: 'Click the Terminating button',                              highlight: '.algo-group'   },
        { title: 'Select an Agent',                               body: 'Left-click any agent. The algorithm searches that agent\u2019s vista for verifiable structure \u2014 not just a plausible number.',                                                                                                                                                                                  action: 'Left-click any agent',                                      highlight: null            },
        { title: 'Watch Uncommitted Colours',                     body: 'Press \u25b6 Step. Orange marks a node with a guess that is not yet confirmed; green marks a node whose count is confirmed. The top two levels are cyan: the leader\u2019s node is known to be 1 from the start, and the root shows the final count only when the algorithm halts. Nodes do not turn red: the algorithm refuses to lock in an incorrect answer. Match colours with the legend (bottom-right).',                                                                                          action: 'Press \u25b6 Step or Space',                                highlight: '#btn-step, #node-legend' },
        { title: 'Certificates, Not Just Guesses',                body: 'Terminating builds evidence step by step: guessers seed anonymity estimates, heavy nodes check consistency, and verified isles or cuts act as a certificate. Only then does the root show the count, and the algorithm halts.',                                                                                                           action: null,                                                        highlight: '#label-history' },
        { title: 'Step Until It Halts',                           body: 'Keep pressing \u25b6 Step; it takes about 30 steps, and holding Space repeats them. When the root shows 6 (in cyan), the algorithm has terminated: the answer is provably correct and will not change.',                                                                                                                                                                     action: 'Press \u25b6 Step until the root turns green with n = 6',  highlight: '#btn-step'     },
        { title: 'Compare the Two Guarantees',                    body: 'Stabilizing: may be wrong early; settles by 2n \u2212 2; no halt signal. Terminating: never commits a wrong answer; halts with a certificate; bound 3n \u2212 2. Same counting problem, different promises. Switch tabs anytime to compare.',                                                                            action: null,                                                        highlight: null            },
    ],

    commentary: {
        uniqueIdentified: (du, unique, n) => `+${du} agent${du > 1 ? 's' : ''} uniquely identified  (${unique} / ${n})`,
        classesChanged:   (from, to)       => `Distinguishable classes: ${from} \u2192 ${to}`,
        rootGuessChanged: (was, now, ok)   => `Root guess: ${was} \u2192 ${now}${ok ? '  \u2713 correct!' : ''}`,
        nodesGuessed:     (dg, total)      => `${dg} node${dg > 1 ? 's' : ''} assigned a guess  (${total} total)`,
        noChange:         'No observable change \u2014 try selecting a different agent.',
    },

    // Student mode: hover explanations and step details
    explain: {
        lvl: l => l < 0 ? 'root' : `level ${l}`,
        leader:   'The leader is unique, so its class has anonymity 1.',
        ratio:    (g, m1, m2, res, srcLvl) =>
            `a(v) = ⌈ a(u) × m(v→u′) / m(u→v′) ⌉ = ⌈ ${g} × ${m1} / ${m2} ⌉ = ${res}\n` +
            `u: the purple node (${srcLvl}), guess ${g}.\nBoth sides count the messages exchanged between the two classes, so a(u)·m(v→u′) = a(v)·m(u→v′).`,
        copy:     g => `Non-branching node: its unique child is the same class, so it keeps the guess ${g}.`,
        sum:      (terms, res) => `Sum of the guesses of its children: ${terms} = ${res}`,
        guesser:  (terms, m, res, srcLvl) =>
            `guess = ⌈ Σ a(c)·m(c→parent) / m(node→guesser) ⌉ = ⌈ (${terms}) / ${m} ⌉ = ${res}\n` +
            `Guesser: the purple node (${srcLvl}), counted together with all its children c.`,
        isle:     (terms, res) => `Counted inside a complete isle: sum of its children ${terms} = ${res}`,
        final:    (terms, res) => `Final count: sum of the counted classes below ${terms} = ${res}`,
        wrong:    a => `✗ The real anonymity is ${a}: the vista does not contain enough information yet.`,
        countedHeavy: 'Counted: the guessed nodes in its subtree reached its guess (it became heavy).',
        countedIsle:  'Counted as part of a complete isle.',
        countedLeader:'Counted: the leader is unique.',
        pending:  (w, g) => `Not confirmed yet: ${w} / ${g} guessed nodes in its subtree. It becomes counted when this reaches ${g}.`,
        evGuess:  (l, g) => `Guess ${g} at ${l}`,
        evGuessRatio: (l, g, src, m1, m2) => `Guess at ${l}: ⌈ ${src} × ${m1} / ${m2} ⌉ = ${g}`,
        evGuessTerm: (l, s, m, g) => `Guess at ${l}: ⌈ ${s} / ${m} ⌉ = ${g}`,
        evHeavy:  (l, g) => `Node at ${l} became heavy (${g} guessed below) → counted`,
        evIsle:   (l, k) => `Complete isle rooted at ${l} counted (${k} node${k > 1 ? 's' : ''})`,
        evLeaders:'The leader’s nodes are counted as 1',
        more:     k => `… and ${k} more`,
        cutNone:  'No counting cut yet: some branch has no counted node.',
        cutWait:  (d, c, l) => `Counting cut found (pink): deepest ${d}, count ${c}. Halts at level ${d} + ${c} = ${d + c}; the vista reaches level ${l}.`,
        cutHalt:  (d, c, l) => `Halt: deepest level ${d} + count ${c} = ${d + c} ≤ ${l}, so n = ${c} is proved.`,
        legHalo:  'Halo: changed by the last step',
        legSource:'Purple: used by the hovered formula',
        legCut:   'Pink: counting cut',
        legWeight:'w/g: guessed nodes below / guess',
        hoverHint:'Hover a guessed node to see how its value was computed.',
    },

    ui: {
        // Toolbar labels
        tbRound:     'Round',
        tbAlgorithm: 'Algorithm',
        tbEdit:      'Edit',
        tbView:      'Tree',
        // Algo buttons
        btnNone:        'None',
        btnStabilizing: 'Stabilizing',
        btnTerminating: 'Terminating',
        // Icon buttons (text part only)
        btnStep:     'Step',
        btnAgent:    'Agent',
        btnDeselect: 'Deselect',
        btnLoad:     'Load',
        btnSave:     'Save',
        btnOptions:  'Options',
        btnGlossary: 'Glossary',
        btnTour:     'Tour',
        btnLearn:    'Learn',
        btnHelp:     'Help',
        // Options panel
        optOutdegree:   'Toggle outdegree awareness',
        optArrows:      'Toggle arrowheads',
        optRoundNodes:  'Toggle round / square nodes',
        optHighlight:   'Toggle current-level highlight',
        optRedEdge:     'Cycle red-edge draw mode',
        optGrid:        'Snap agents to grid',
        optCaps:        'Two-way links by default (Caps Lock)',
        optStudentMode: 'Student mode',
        optNetStats:    'Show network stats',
        // Canvas labels
        labelNetwork: 'Network',
        labelHistory: 'History Tree',
        roundInfo:    (r, t) => `Round ${r} of ${t}`,
        agentInfo:    n => n === 1 ? '1 agent' : `${n} agents`,
        // Toolbar tooltips
        tipPrevRound:   'Previous round  \u2191',
        tipNextRound:   'Next round  \u2193',
        tipAddRound:    'Insert round  +',
        tipDelRound:    'Delete round  \u2212',
        tipClearRound:  'Clear all links in round  Backspace',
        tipAlgoNone:    'No algorithm',
        tipAlgoStab:    'Stabilizing counting',
        tipAlgoTerm:    'Terminating counting',
        tipStep:        'Execute one algorithm step  Space',
        tipDeleteAgent: 'Delete selected agent  Del',
        tipDeselect:    'Deselect / cancel  Esc',
        tipZoomIn:      'Zoom in history tree  Z / Ctrl+wheel',
        tipZoomOut:     'Zoom out history tree  X',
        tipFit:         'Fit whole tree / readable size  F',
        tipLoad:        'Load network from file  L',
        tipSave:        'Save network to file  S',
        tipOptions:     'Display options',
        tipGlossary:    'Concept glossary',
        tipTour:        'UI overview tour',
        tipLearn:       'Interactive guided tutorial',
        tipHelp:        'Keyboard reference  H',
        tipThemeLight:  'Switch to light theme',
        tipThemeDark:   'Switch to dark theme',
        tipLang:        'Switch language / \u8a00\u8a9e\u5207\u66ff',
        tipStatsHide:   'Hide Network Stats',
        tipStatsShow:   'Show Network Stats',
        ariaStatsClose: 'Close network stats',
        ariaTutClose:   'Close tutorial',
        ariaClose:      'Close',
        // Node legend
        legendTitle:   'Node colours',
        legYellow:     'Not yet guessed',
        legGreen:      'Correctly guessed / counted',
        legStabRed:    'Incorrectly guessed',
        legTermCyan:   'Top two levels (leader, final count)',
        legTermOrange: 'Intermediate guess',
        legTagStab:    '(Stabilizing)',
        legTagTerm:    '(Terminating)',
        // Network stats panel
        statsTitle:   'Network Stats',
        statsShow:    'Network Stats',
        statsAgents:  'Agents',
        statsLeaders: 'Leaders',
        statsRounds:  'Rounds',
        statsLinks:   'Links (this round)',
        statsLinksRound: (links, r) => `${links}  (round ${r})`,
        statsClasses: 'Anonymity classes',
        statsUnique:  'Uniquely identified',
        // Algorithm banner
        bannerHint:    'Select an agent or history-tree node, then press <kbd>Space</kbd> (or <strong>\u25b6 Step</strong>) to execute one step.',
        bannerUniq:    'Uniquely identified',
        bannerAgents:  'agents',
        bannerClasses: 'Anonymity classes',
        // Tutorial (Tour) panel
        tutPrev: '\u2190 Prev',
        tutNext: 'Next \u2192',
        tutDone: '\u2713 Done',
        // Guided (Learn) panel
        guidedBadge: '\ud83c\udf93 Learn',
        guidedSkip:  'Skip action \u2192',
        guidedNext:  'Next \u2192',
        guidedPrev:  '\u2190 Prev',
        guidedDone:  '\u2713 Done',
        // Misc messages
        wasmNotReady: 'WASM not yet ready \u2014 please wait a moment and try again.',
        // Help modal
        helpTitle: 'Anonymous Dynamic Networks \u2014 Controls',
        helpClose: '\u2715 Close',
        helpContent: `<h3>Mouse \u2014 Network Panel</h3>
<table>
<tr><td>Left-click + drag on agent</td><td>Draw a new directed link from that agent</td></tr>
<tr><td>Right-click + drag on agent</td><td>Move the agent</td></tr>
<tr><td>Right-click on empty area</td><td>Create a new agent</td></tr>
<tr><td>Left-click on agent / node</td><td>Select / deselect</td></tr>
<tr><td>Mouse wheel</td><td>Change current round</td></tr>
</table>
<h3>Mouse \u2014 History Tree Panel</h3>
<table>
<tr><td>Drag on empty area</td><td>Scroll the history tree (right / middle drag also works)</td></tr>
<tr><td>Ctrl + wheel  or  pinch</td><td>Zoom the history tree around the cursor</td></tr>
<tr><td>Shift + wheel</td><td>Scroll the history tree horizontally</td></tr>
<tr><td>Minimap (top-left)</td><td>Shown when the tree is larger than the panel; click or drag to jump</td></tr>
<tr><td>Z / X</td><td>Zoom in / out</td></tr>
<tr><td>F</td><td>Toggle: fit the whole tree \u2194 readable size (scrollable)</td></tr>
</table>
<h3>Modifiers while drawing or deleting a link</h3>
<table>
<tr><td>Ctrl  or  Q</td><td>Delete the link instead of creating it</td></tr>
<tr><td>Shift</td><td>Make the link two-way (bidirectional)</td></tr>
<tr><td>Alt</td><td>Apply the change to all rounds</td></tr>
<tr><td>Caps Lock</td><td>Toggle: two-way becomes the default direction</td></tr>
</table>
<h3>Navigation</h3>
<table>
<tr><td>\u2191 / \u2193</td><td>Previous / next round</td></tr>
<tr><td>\u2190 / \u2192</td><td>Previous / next anonymity class in current view</td></tr>
<tr><td>ESC</td><td>Deselect agents and clear view selection</td></tr>
</table>
<h3>Network Editing</h3>
<table>
<tr><td>Del  or  U</td><td>Delete selected agent(s)</td></tr>
<tr><td>+</td><td>Insert a new round after the current round</td></tr>
<tr><td>\u2212</td><td>Delete the current round</td></tr>
<tr><td>Backspace</td><td>Delete all links in the current round</td></tr>
<tr><td>0 \u2013 9</td><td>Set input of selected agent (0 = leader L)</td></tr>
<tr><td>L</td><td>Load network from file</td></tr>
<tr><td>S</td><td>Save network to file</td></tr>
<tr><td>G</td><td>Snap all agents to grid</td></tr>
</table>
<h3>Counting Algorithms  (TAB cycles, Space steps)</h3>
<table>
<tr><td>Tab</td><td>Cycle: None \u2192 Stabilizing \u2192 Terminating \u2192 None</td></tr>
<tr><td>Space</td><td>Execute one algorithm step (select an agent or history node first)</td></tr>
</table>
<table style="margin-top:6px">
<tr><td><span class="swatch node-yellow"></span>Yellow node</td><td>Not yet guessed</td></tr>
<tr><td><span class="swatch node-green"></span>Green node</td><td>Correctly guessed / counted</td></tr>
<tr><td><span class="swatch node-red"></span>Red node</td><td>Incorrectly guessed (Stabilizing)</td></tr>
<tr><td><span class="swatch node-cyan"></span>Cyan node</td><td>Top two levels: the leader, and the final count when it halts (Terminating)</td></tr>
<tr><td><span class="swatch node-orange"></span>Orange node</td><td>Intermediate guess (Terminating)</td></tr>
</table>
<h3>Display Options</h3>
<table>
<tr><td>O</td><td>Toggle outdegree awareness of agents</td></tr>
<tr><td>A</td><td>Toggle arrowheads on edges</td></tr>
<tr><td>D</td><td>Cycle red-edge draw mode: all \u2192 selected view \u2192 hidden</td></tr>
<tr><td>B</td><td>Toggle round / square nodes</td></tr>
<tr><td>C</td><td>Toggle grey highlight bar on current level</td></tr>
<tr><td>H</td><td>Show this reference</td></tr>
</table>
<div id="help-ref">Theoretical background: <a href="https://arxiv.org/abs/2404.02673" target="_blank" rel="noopener">arxiv.org/abs/2404.02673</a></div>`,
        // Glossary modal
        glossaryTitle: 'Anonymous Dynamic Networks \u2014 Glossary',
        glossaryClose: '\u2715 Close',
        glossaryContent: `<div class="gl-entry"><div class="gl-term">Agent</div><div class="gl-def">A computing entity in the network. Agents have no unique identifiers \u2014 they are <em>anonymous</em>. Each agent starts with an integer <em>input</em> value (0 = leader).</div></div>
<div class="gl-entry"><div class="gl-term">Leader</div><div class="gl-def">A special agent with input 0, shown as <strong>L</strong> in the simulator. Counting algorithms use the leader as a reference point to determine the total number of agents <em>n</em>.</div></div>
<div class="gl-entry"><div class="gl-term">Dynamic Network</div><div class="gl-def">A network whose communication links can change every round. Unlike static networks, edges are not permanent \u2014 they may be controlled by an adversary. The key challenge is that agents cannot rely on a fixed topology.</div></div>
<div class="gl-entry"><div class="gl-term">Round</div><div class="gl-def">One time step of communication. In each round a set of directed links is active and agents exchange messages only along those links. Use <strong>\u2191 / \u2193</strong> or the scroll wheel to browse rounds in the simulator.</div></div>
<div class="gl-entry"><div class="gl-term">Interaction (Link)</div><div class="gl-def">A directed edge from agent A to agent B in a given round: A sends a message to B. The <em>multiplicity</em> counts how many parallel copies of the message are sent, which matters for the counting algorithms.</div></div>
<div class="gl-entry"><div class="gl-term">History Tree</div><div class="gl-def">The network-wide history structure shown in the right panel. Each level lists <strong>distinguishable classes</strong> at that round. All agents\u2019 vistas are merged into this global tree (implementation name <code>finalHistory</code>).</div></div>
<div class="gl-entry"><div class="gl-term">Vista</div><div class="gl-def">Each agent\u2019s <strong>partial</strong> history tree \u2014 everything that agent has observed so far. It expands each round as agents exchange messages. In the simulator, select an agent or History Tree node to highlight its vista (bright nodes and edges).</div></div>
<div class="gl-entry"><div class="gl-term">Distinguishable Class</div><div class="gl-def">A group of agents that are indistinguishable at a given time. Each node in the History Tree represents one class; the node\u2019s <em>anonymity</em> is the class size (number of agents in that class). An anonymity of 1 means the agent is uniquely identifiable.</div></div>
<div class="gl-entry"><div class="gl-term">Counting Problem</div><div class="gl-def">The task of determining the total number of agents <em>n</em>. Because agents are anonymous they cannot simply count themselves \u2014 they must deduce <em>n</em> from the patterns of messages received over multiple rounds.</div></div>
<div class="gl-entry"><div class="gl-term">Stabilizing Algorithm</div><div class="gl-def">Eventually outputs the correct answer and <em>never changes it again</em>, but may output wrong values before it settles. It has no halt signal. Guaranteed to stabilise by round 2n \u2212 2. Select <strong>Stabilizing</strong>.</div></div>
<div class="gl-entry"><div class="gl-term">Terminating Algorithm</div><div class="gl-def">Outputs the correct answer and then <em>halts</em> with a correctness certificate. Stronger than stabilizing: once it stops, the answer is proven correct. Bound 3n \u2212 2. Select <strong>Terminating</strong>.</div></div>
<div class="gl-entry"><div class="gl-term">Outdegree Awareness</div><div class="gl-def">An optional capability (toggle with <strong>O</strong>) where each agent also knows how many messages it <em>sent</em> in the previous round. This extra information can help the algorithm make faster or more accurate guesses.</div></div>
<div class="gl-entry"><div class="gl-term">Non-Branching Level</div><div class="gl-def">A level in the History Tree where every node has exactly one child (no branching). When red edges connect two such nodes to each other\u2019s child, the ratio of multiplicities equals the ratio of anonymities. The stabilizing algorithm uses the first non-branching level in its vista to propagate anonymity guesses from the leader outward.</div></div>
<div class="gl-entry"><div class="gl-term">Isle / Cut (Terminating)</div><div class="gl-def">Verified structure in a vista used as a correctness certificate. Terminating builds guesses via guessers and heavy nodes, then commits only after an isle or cut confirms the count.</div></div>
<div id="glossary-ref">Further reading: <a href="https://arxiv.org/abs/2404.02673" target="_blank" rel="noopener"><em>History Trees and Their Applications</em></a> (Viglietta, arXiv 2024)</div>`,
    },
};

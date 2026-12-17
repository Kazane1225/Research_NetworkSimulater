typedef struct{ // inherits the structure of a history tree and adds more data that is used for rendering and computing
    int i,j; // indices in aux
    HistoryTree *h;
    int parent; // index of parent in previous level
    IntVector *children; // black edges; indices of children in next level
    IntVector *observations; // red edges; indices of nodes in previous level
    IntVector *multiplicities; // multiplicities of red edges
    int outdegree; // messages sent in previous round; -1 if not outAware
    int width; // used for drawing the history tree
    float x,y,dx,dy; // used for drawing the history tree
    int anonymity; // computed knowing the network information; not used by counting algorithms
    bool visible; // the node is part of the selected view
    int guess; // estimated anonymity; -1 if no guess has been made
    bool locked; // one of its children is guessed (only used by the terminating algorithm)
    bool counted; // the guess has been proved correct (only used by the terminating algorithm)
    int weight; // number of guessed nodes in subtree (only used by the terminating algorithm)
    int cumulativeAnonymity; // sum of known anonymities of children (only used by the terminating algorithm)
    bool guesser; // this node and all its visible children are counted (only used by the terminating algorithm)
    // Student mode only (written while studentExplain is set; meaningful only when guess!=-1)
    signed char why; // EXPLAIN_* reason for the current guess
    signed char countedWhy; // EXPLAIN_COUNTED_* reason for counted (terminating algorithm)
    int whyJ; // stabilizing: index of the source node in the same level; terminating: index of the guesser in the previous level
    int whyA,whyB; // stabilizing: multiplicities m(v,u') and m(u,v'); terminating: estimated links and multiplicity
    unsigned char explainMark; // EXPLAIN_MARK_* bits, rebuilt by the renderer each frame in Student mode
}AuxData;

// Reasons recorded for Student mode explanations
enum{
    EXPLAIN_NONE=0,
    EXPLAIN_LEADER, // the leader is unique: guess 1
    EXPLAIN_RATIO, // stabilizing: ceil(guess(u)*m(v,u')/m(u,v')) from source node u
    EXPLAIN_COPY, // stabilizing: unique child of a node guessed by ratio, same guess
    EXPLAIN_SUM, // sum of the guesses of the visible children
    EXPLAIN_GUESSER, // terminating: ceil(sum of a(c)*m(c,parent) over guesser's children / m(node,guesser))
    EXPLAIN_ISLE, // terminating: counted inside a complete isle, guess = sum of children
    EXPLAIN_FINAL // terminating: final count at the root and its children
};
enum{
    EXPLAIN_COUNTED_NONE=0,
    EXPLAIN_COUNTED_LEADER,
    EXPLAIN_COUNTED_HEAVY, // number of guessed nodes in its subtree reached its guess
    EXPLAIN_COUNTED_ISLE // counted together with a complete isle
};
// Events of the last executed step (Student mode only)
enum{
    EXPLAIN_EVENT_GUESS=1,
    EXPLAIN_EVENT_HEAVY,
    EXPLAIN_EVENT_ISLE_ROOT,
    EXPLAIN_EVENT_ISLE_NODE,
    EXPLAIN_EVENT_LEADERS
};

enum{
    EXPLAIN_MARK_GUESS=1, // guessed in the last step
    EXPLAIN_MARK_COUNTED=2, // counted in the last step
    EXPLAIN_MARK_CUT=4, // part of the counting cut
    EXPLAIN_MARK_HOVER=8, // the hovered node
    EXPLAIN_MARK_SOURCE=16 // a node the hovered node's guess was computed from
};

extern bool studentExplain;
void ExplainBeginRun(void);
void ExplainEndRun(void);
void ExplainClearEvents(void);
void ExplainAddEvent(int kind,AuxData *node);
void ExplainSetCut(int result,int deepest,int count,int level);
void ExplainAddCutNode(AuxData *node);
void ExplainMarkNodes(void);
int ExplainHoverEdgeCount(void);
bool ExplainHoverEdge(int k,AuxData **from,AuxData **to);

extern Vector *aux; // Vector of Vector of AuxData
extern AuxData *selectedNode;

Vector *GetLevel(int i);
AuxData *GetAuxData(int i,int j);
void ResetAuxDataVariables(void);
void ComputeAuxData(HistoryTree *h);
void AppendAuxDataOneLevel(void);
void TrimAuxDataOneLevel(void);
void DropAuxDataLastLevel(void);
void FreeAuxData(void);
void SelectView(void);
void SelectNodeXY(int x,int y,int *si,int *sj);
bool CorrespondsToSelectedNode(Entity *e);
Entity *FirstEntityCorrespondingToSelectedNode(void);
void SelectNodeFromEntity(Entity *e);
void IncrementSelectedNodeI(void);
void DecrementSelectedNodeI(void);
bool IncrementSelectedNodeJ(void);
bool DecrementSelectedNodeJ(void);

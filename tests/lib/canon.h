/* Canonical, order-independent labels of history-tree nodes and digests of what the page
   shows (vistas, guesses). Two builds whose trees are isomorphic up to sibling order and
   entity order print the same digests. See canon.c. */
#ifndef TEST_CANON_H
#define TEST_CANON_H
#include "main.h"
#include <stdint.h>
#include <stdio.h>

uint64_t H(uint64_t h,uint64_t v);           /* FNV-1a over the 8 bytes of v */
#define H0 14695981039346656037ULL
extern int canonProblems;                     /* duplicate labels inside one level, over all calls */
uint64_t LabelTree(HistoryTree *root);        /* labels every node, returns the tree digest */
uint64_t LabelOf(HistoryTree *h);             /* label of a node labelled by the last LabelTree */
int EntityIndexById(int id);                  /* entities carry their id in x */
uint64_t SortedDigest(uint64_t *rec,int tot);
uint64_t VisibleDigest(bool withGuesses);     /* digest of the visible aux nodes (and guesses) */
void RunView(int entityIndex,int round,int algo); /* select the agent's view and run an algorithm */

/* Report the whole state of the current network: tree, leaves, vistas, both algorithms.
   vistaStride>1 samples every k-th round of the vistas (large networks).
   checks!=0 adds the per-build check lines (wrongCounted, badGuess, notConverged).
   Returns the number of check lines printed. */
/* orderLines: also print, per level, a digest of the labels in aux (sibling) order and of the
   red-edge order; these depend on sibling order, so use them only within one build */
typedef struct{ bool checkConvergence; int vistaStride; bool checks; const char *dumpName; bool orderLines; }ReportOpts;
int Report(FILE *out,const char *name,ReportOpts opt);
#endif

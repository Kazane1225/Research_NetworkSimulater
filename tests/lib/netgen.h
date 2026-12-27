/* Networks for the C suites: empty, random (with or without the algorithms' assumptions),
   saved files, and snapshot/restore for "rebuild the same network from scratch".
   Every entity carries its id in x, so suites can name agents independently of the
   order SortLeaders puts them in. */
#ifndef TEST_NETGEN_H
#define TEST_NETGEN_H
#include "main.h"

void EmptyNetwork(void);
/* n in [1,maxN], R in [1,maxR] unless fixedR>0. oneLeader: exactly one input-0 agent and a random
   spanning tree of two-way links in every round (connected), plus extra two-way links. Otherwise
   any number of leaders, one-way links and disconnected rounds. Executes the network. */
void RandomNetwork(bool oneLeader,int maxN,int maxR,int fixedR);
bool LoadNetworkFile(const char *path); /* same parser as the page; executes the network */

typedef struct{ int n,R,aware; int *input; float *x,*y; int *roundStart; int *e1,*e2,*m; int tot; }Snapshot;
Snapshot TakeSnapshot(void);
void RestoreSnapshot(const Snapshot *s); /* fresh network with the same agents (same order) and links, executed from scratch */
void FreeSnapshot(Snapshot *s);
int NextEntityId(void);                  /* 1 + the largest id in use */
bool MeetsAssumptions(void);             /* one leader; two-way, connected links in every round */
#endif

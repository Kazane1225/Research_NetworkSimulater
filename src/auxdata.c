#include "main.h"

Vector *aux=NULL; // Vector of Vector of AuxData
AuxData *selectedNode=NULL;

Vector *GetLevel(int i){
    return aux->items[i];
}

AuxData *GetAuxData(int i,int j){
    return GetLevel(i)->items[j];
}

static int ComputeAuxDataWidth(HistoryTree *root){
    /* Phase 1: iterative pre-order DFS — allocate and register an AuxData node
       for every HistoryTree node.  Children are pushed right-to-left so left
       subtrees are visited first, which preserves the same level-index assignment
       order as the old recursive version.
       Invariant: when a node is popped, GetLevel(index-1)->tot-1 is that node's
       parent index — identical to what the recursive entry condition guaranteed. */
    Vector *stk=NewVector(64);
    AddVector(stk,root);
    while(stk->tot){
        HistoryTree *h=(HistoryTree*)DeleteVector(stk,stk->tot-1);
        int index=h->level+1;
        while(aux->tot<=index)AddVector(aux,NewVector(8));
        AuxData *data=malloc(sizeof(AuxData));
        data->i=index;
        data->j=AddVector(GetLevel(index),data);
        h->data=data;
        data->h=h;
        data->parent=(index>0)?GetLevel(index-1)->tot-1:-1;
        data->children=NewVectorI(4);
        data->observations=NewVectorI(4);
        data->multiplicities=NewVectorI(4);
        data->outdegree=h->outdegree;
        data->anonymity=0;
        data->visible=false;
        data->width=0;
        for(int i=h->children->tot-1;i>=0;i--)
            AddVector(stk,h->children->items[i]);
    }
    FreeVector(stk);
    /* Phase 2: bottom-up — fill each node's children index list and compute
       widths.  Processing the deepest level first ensures every child's width
       is ready before its parent reads it. */
    for(int lev=aux->tot-1;lev>=0;lev--){
        Vector *v=GetLevel(lev);
        for(int j=0;j<v->tot;j++){
            AuxData *data=(AuxData*)v->items[j];
            HistoryTree *h=data->h;
            for(int k=0;k<h->children->tot;k++){
                AuxData *cdata=(AuxData*)((HistoryTree*)h->children->items[k])->data;
                AddVectorI(data->children,cdata->j);
            }
            if(!data->children->tot){data->width=1;continue;}
            data->width=0;
            for(int k=0;k<data->children->tot;k++)
                data->width+=GetAuxData(lev+1,data->children->items[k])->width;
        }
    }
    return((AuxData*)root->data)->width;
}

static void ComputeAuxDataCoordinates(int i,int j,float x1,float y1,float x2,float y2){
    /* Iterative, level by level, so deep trees cannot overflow the stack (the
       recursive version recursed once per level and crashed near 10000 rounds).
       Pass 1, top-down: split each node's horizontal range [x1,x2] among its
       children in proportion to their widths; leaves take the middle of their range.
       Pass 2, bottom-up: centre each inner node between its first and last child.
       The float operations are the same as in the recursive version, so the
       coordinates are identical. Only the subtree rooted at (i,j) is laid out. */
    static float *lo[2]={NULL,NULL},*hi[2]={NULL,NULL};
    static int cap=0;
    int h=aux->tot;
    for(int lev=i;lev<h;lev++){
        int need=GetLevel(lev)->tot;
        if(need>cap){
            cap=need*2;
            for(int b=0;b<2;b++){
                lo[b]=realloc(lo[b],cap*sizeof(float));
                hi[b]=realloc(hi[b],cap*sizeof(float));
            }
        }
    }
    /* reached[lev] marks the nodes of the subtree; a level's nodes outside it keep
       their coordinates, as with the recursive version */
    Vector *reached=NewVector(16);
    IntVector *first=NewVectorI(1);
    AddVectorI(first,j);
    AddVector(reached,first);
    lo[0][j]=x1; hi[0][j]=x2;
    for(int lev=i;lev<h;lev++){
        IntVector *cur=reached->items[lev-i];
        float *clo=lo[(lev-i)&1],*chi=hi[(lev-i)&1];
        float *nlo=lo[(lev-i+1)&1],*nhi=hi[(lev-i+1)&1];
        IntVector *next=NewVectorI(8);
        for(int k=0;k<cur->tot;k++){
            int jj=cur->items[k];
            AuxData *data=GetAuxData(lev,jj);
            float a=clo[jj],b=chi[jj];
            data->y=y1+(y2-y1)*(lev+0.5f)/h;
            if(!data->children->tot){data->x=(a+b)*0.5f;continue;}
            int w=data->width;
            float nx1=a;
            for(int m=0;m<data->children->tot;m++){
                int c=data->children->items[m];
                float nx2=nx1+(b-a)*GetAuxData(lev+1,c)->width/w;
                nlo[c]=nx1; nhi[c]=nx2;
                AddVectorI(next,c);
                nx1=nx2;
            }
        }
        if(!next->tot){FreeVectorI(next);break;}
        AddVector(reached,next);
    }
    for(int lev=i+reached->tot-1;lev>=i;lev--){
        IntVector *cur=reached->items[lev-i];
        for(int k=0;k<cur->tot;k++){
            AuxData *data=GetAuxData(lev,cur->items[k]);
            if(!data->children->tot)continue;
            data->x=(GetAuxData(lev+1,data->children->items[0])->x+GetAuxData(lev+1,data->children->items[data->children->tot-1])->x)*0.5f;
        }
    }
    for(int k=0;k<reached->tot;k++)FreeVectorI(reached->items[k]);
    FreeVector(reached);
}

static void ComputeAuxDataRedEdges(void){
    SetWindowContext(win1);
    /* For each level i, build a hash map HistoryTree* → AuxData-index for level i-1,
       reducing the lookup from O(n) linear scan to O(1).
       Overall cost drops from O(R×n²×obs) to O(R×n×obs).                          */
    for(int i=1;i<aux->tot;i++){
        int pn=GetLevel(i-1)->tot;
        int cap=pn*2+3;
        HistoryTree **hkeys=calloc(cap,sizeof(HistoryTree*));
        int *hvals=malloc(cap*sizeof(int));
        for(int k=0;k<pn;k++){
            HistoryTree *h=GetAuxData(i-1,k)->h;
            int idx=(int)((uintptr_t)h%(unsigned)cap);
            while(hkeys[idx]&&hkeys[idx]!=h){if(++idx==cap)idx=0;}
            hkeys[idx]=h; hvals[idx]=k;
        }
        for(int j=0;j<GetLevel(i)->tot;j++){
            AuxData *data=GetAuxData(i,j);
            for(int l=0;l<data->h->observations->tot;l++){
                Observation *obs=data->h->observations->items[l];
                int idx=(int)((uintptr_t)obs->history%(unsigned)cap);
                while(hkeys[idx]&&hkeys[idx]!=obs->history){if(++idx==cap)idx=0;}
                if(hkeys[idx]==obs->history){
                    AddVectorI(data->observations,hvals[idx]);
                    AddVectorI(data->multiplicities,obs->multiplicity);
                }
            }
        }
        free(hkeys); free(hvals);
    }
}

static void ComputeAuxDataAnonymities(void){
    for(int i=0;i<network->entities->tot;i++){
        Entity *e=GetEntity(i);
        ((AuxData*)e->finalLeaf->data)->anonymity++;
    }
    for(int i=aux->tot-2;i>=0;i--)
        for(int j=0;j<GetLevel(i)->tot;j++){
            AuxData *data=GetAuxData(i,j);
            for(int k=0;k<data->children->tot;k++){
                AuxData *child=GetAuxData(i+1,data->children->items[k]);
                data->anonymity+=child->anonymity;
            }
        }
}

void ResetAuxDataVariables(void){
    for(int i=0;i<aux->tot;i++){
        Vector *v=GetLevel(i);
        for(int j=0;j<v->tot;j++){
            AuxData *data=v->items[j];
            data->guess=-1; // no guess has been made
            data->locked=false;
            data->counted=false;
            data->weight=0;
            data->cumulativeAnonymity=0;
            data->guesser=false;
        }
    }
}

void ComputeAuxData(HistoryTree *h){
    FreeAuxData();
    aux=NewVector(8);
    ComputeAuxDataWidth(h);
    ComputeAuxDataCoordinates(0,0,-1.0f,-1.0f,1.0f,1.0f);
    ComputeAuxDataRedEdges();
    ComputeAuxDataAnonymities();
    ResetAuxDataVariables();
}

/* Incrementally extend AuxData by exactly one level after ExtendFinalHistoryOneLevel()
   has added one new deepest level to finalHistory.
   Avoids rebuilding all R levels from scratch:
     - AuxData nodes for levels 0..R-1 are reused (no free/realloc)
     - Red-edge computation runs only for the new level: O(n×obs) instead of O(R×n×obs)
     - Width, coordinate, and anonymity passes still touch all levels: O(R×n) unavoidably
*/
void AppendAuxDataOneLevel(void){
    if(!aux)return; /* fall-through guard; caller should use ComputeAuxData instead */
    SetWindowContext(win1);
    int old_depth=aux->tot;    /* number of AuxData levels before this call */
    int new_level=old_depth;   /* index of the level we are about to add */
    AddVector(aux,NewVector(8));

    /* Create AuxData nodes for every HistoryTree node at the new deepest level.
       These are the children of nodes in GetLevel(old_depth-1) that were just
       created by ExtendFinalHistoryOneLevel (h->data == NULL). */
    Vector *old_deepest=GetLevel(old_depth-1);
    for(int j=0;j<old_deepest->tot;j++){
        AuxData *pdata=old_deepest->items[j];
        HistoryTree *ph=pdata->h;
        for(int k=0;k<ph->children->tot;k++){
            HistoryTree *ch=ph->children->items[k];
            if(ch->data!=NULL)continue; /* already handled (shared child from earlier entity) */
            AuxData *cdata=malloc(sizeof(AuxData));
            cdata->i=new_level;
            cdata->j=AddVector(GetLevel(new_level),cdata);
            ch->data=cdata;
            cdata->h=ch;
            cdata->parent=j;
            cdata->children=NewVectorI(4);
            cdata->observations=NewVectorI(4);
            cdata->multiplicities=NewVectorI(4);
            cdata->outdegree=ch->outdegree;
            cdata->anonymity=0;
            cdata->visible=false;
            cdata->width=1; /* leaf */
            cdata->guess=-1;
            cdata->locked=false;
            cdata->counted=false;
            cdata->weight=0;
            cdata->cumulativeAnonymity=0;
            cdata->guesser=false;
            AddVectorI(pdata->children,cdata->j); /* link parent → new child */
        }
    }

    /* Recompute widths bottom-up from old deepest level to root.
       Only nodes whose children changed (level old_depth-1) and their ancestors
       are affected; iterating all levels in that range is simplest and correct. */
    for(int i=old_depth-1;i>=0;i--){
        Vector *v=GetLevel(i);
        for(int j=0;j<v->tot;j++){
            AuxData *data=v->items[j];
            if(!data->children->tot){data->width=1;continue;}
            data->width=0;
            for(int k=0;k<data->children->tot;k++)
                data->width+=GetAuxData(i+1,data->children->items[k])->width;
        }
    }

    /* Recompute coordinates for all levels (widths changed, layout must be consistent). */
    ComputeAuxDataCoordinates(0,0,-1.0f,-1.0f,1.0f,1.0f);

    /* Compute red edges for the new level only (O(n×obs) vs O(R×n×obs) full rebuild). */
    {
        int i=new_level;
        int pn=GetLevel(i-1)->tot;
        int cap=pn*2+3;
        HistoryTree **hkeys=calloc(cap,sizeof(HistoryTree*));
        int *hvals=malloc(cap*sizeof(int));
        for(int k=0;k<pn;k++){
            HistoryTree *h=GetAuxData(i-1,k)->h;
            int idx=(int)((uintptr_t)h%(unsigned)cap);
            while(hkeys[idx]&&hkeys[idx]!=h){if(++idx==cap)idx=0;}
            hkeys[idx]=h; hvals[idx]=k;
        }
        for(int j=0;j<GetLevel(i)->tot;j++){
            AuxData *data=GetAuxData(i,j);
            for(int l=0;l<data->h->observations->tot;l++){
                Observation *obs=data->h->observations->items[l];
                int idx=(int)((uintptr_t)obs->history%(unsigned)cap);
                while(hkeys[idx]&&hkeys[idx]!=obs->history){if(++idx==cap)idx=0;}
                if(hkeys[idx]==obs->history){
                    AddVectorI(data->observations,hvals[idx]);
                    AddVectorI(data->multiplicities,obs->multiplicity);
                }
            }
        }
        free(hkeys); free(hvals);
    }

    /* Recompute anonymities: zero all first, then propagate from leaves. */
    for(int i=0;i<aux->tot;i++){
        Vector *v=GetLevel(i);
        for(int j=0;j<v->tot;j++)((AuxData*)v->items[j])->anonymity=0;
    }
    ComputeAuxDataAnonymities();

    /* Reset algorithm state for all nodes (same behaviour as full ComputeAuxData). */
    ResetAuxDataVariables();
}

/* Remove the deepest AuxData level without recomputing the layout of the remaining levels.
   Widths, coordinates and anonymities stay stale until the caller rebuilds or extends aux. */
void DropAuxDataLastLevel(void){
    if(!aux || aux->tot<=1)return;
    SetWindowContext(win1);
    int last=aux->tot-1;
    if(last>0){
        Vector *prev=GetLevel(last-1);
        for(int j=0;j<prev->tot;j++){
            AuxData *pdata=prev->items[j];
            while(pdata->children->tot)DeleteVectorI(pdata->children,pdata->children->tot-1);
        }
    }
    Vector *deepest=GetLevel(last);
    for(int j=0;j<deepest->tot;j++){
        AuxData *data=deepest->items[j];
        if(data->h)data->h->data=NULL;
        FreeVectorI(data->children);
        FreeVectorI(data->observations);
        FreeVectorI(data->multiplicities);
        free(data);
    }
    FreeVector(deepest);
    DeleteVector(aux,last);
}

/* Remove the deepest AuxData level (inverse of AppendAuxDataOneLevel) and lay out the rest. */
void TrimAuxDataOneLevel(void){
    if(!aux || aux->tot<=1)return;
    DropAuxDataLastLevel();
    for(int i=aux->tot-1;i>=0;i--){
        Vector *v=GetLevel(i);
        for(int j=0;j<v->tot;j++){
            AuxData *data=v->items[j];
            if(!data->children->tot){data->width=1;continue;}
            data->width=0;
            for(int k=0;k<data->children->tot;k++)
                data->width+=GetAuxData(i+1,data->children->items[k])->width;
        }
    }
    ComputeAuxDataCoordinates(0,0,-1.0f,-1.0f,1.0f,1.0f);
    for(int i=0;i<aux->tot;i++){
        Vector *v=GetLevel(i);
        for(int j=0;j<v->tot;j++)((AuxData*)v->items[j])->anonymity=0;
    }
    ComputeAuxDataAnonymities();
    ResetAuxDataVariables();
}

void FreeAuxData(void){
    if(!aux)return;
    SetWindowContext(win1);
    for(int i=0;i<aux->tot;i++){
        Vector *v=GetLevel(i);
        for(int j=0;j<v->tot;j++){
            AuxData *data=v->items[j];
            FreeVectorI(data->children);
            FreeVectorI(data->observations);
            FreeVectorI(data->multiplicities);
            free(data);
        }
        FreeVector(v);
    }
    FreeVector(aux);
    aux=NULL;
}

static void SelectNode(AuxData *data,bool select){
    data->visible=select;
}

static void SelectViewHelper(int si,int sj){
    for(int i=aux->tot-1;i>=0;i--){
        Vector *v1=GetLevel(i);
        for(int j=0;j<v1->tot;j++)SelectNode(v1->items[j],false);
        if(i==si)SelectNode(v1->items[sj],true);
        else if(i<si){
            Vector *v2=GetLevel(i+1);
            for(int j=0;j<v2->tot;j++){
                AuxData *data=v2->items[j];
                if(!data->visible)continue;
                SelectNode(v1->items[data->parent],true);
                for(int k=0;k<data->observations->tot;k++){
                    int obs=data->observations->items[k];
                    SelectNode(v1->items[obs],true);
                }
            }
        }
    }
}

void SelectView(void){
    if(selectedEntity!=-1){
        Entity *e=GetEntity(selectedEntity);
        HistoryTree *h=e->finalLeaf;
        for(int i=h->level+1;i>currentRound+2;i--)h=h->parent;
        selectedNode=h->data;
        SelectViewHelper(selectedNode->i,selectedNode->j);
    }
    else{
        selectedNode=selectedNodeI==-1?NULL:GetAuxData(selectedNodeI,selectedNodeJ);
        SelectViewHelper(selectedNodeI,selectedNodeJ);
    }
}

void SelectNodeXY(int x,int y,int *si,int *sj){
    float minDist=-1.0f;
    *si=-1; *sj=-1;
    if(!aux || !aux->tot)return;
    UpdateTreeView();
    float r=fmaxf(TreeNodeRadius()*1.2f,6.0f);
    for(int i=0;i<aux->tot;i++){
        Vector *v=GetLevel(i);
        float cy=TreeScreenY(((AuxData*)v->items[0])->y);
        if(cy+r<y)continue;
        if(cy-r>y)break;
        for(int j=0;j<v->tot;j++){
            float cx=TreeScreenX(((AuxData*)v->items[j])->x);
            float dist=(cx-x)*(cx-x)+(cy-y)*(cy-y);
            if(*si==-1 || dist<minDist){ minDist=dist; *si=i; *sj=j; }
        }
        break;
    }
    if(*si!=-1 && minDist<=r*r)return;
    *si=-1; *sj=-1;
}

bool CorrespondsToSelectedNode(Entity *e){
    if(selectedNodeI==-1 || selectedNodeJ==-1)return false;
    AuxData *data=GetAuxData(selectedNodeI,selectedNodeJ);
    HistoryTree *h=e->finalLeaf;
    for(int i=h->level+1;i>selectedNodeI;i--)h=h->parent;
    return h==data->h;
}

Entity *FirstEntityCorrespondingToSelectedNode(void){
    if(selectedNodeI==-1 || selectedNodeJ==-1)return NULL;
    for(int i=0;i<network->entities->tot;i++){
        Entity *e=GetEntity(i);
        if(CorrespondsToSelectedNode(e))return e;
    }
    return NULL;
}

void SelectNodeFromEntity(Entity *e){
    HistoryTree *h=e->finalLeaf;
    for(int i=h->level+1;i>selectedNodeI;i--)h=h->parent;
    AuxData *data=h->data;
    selectedNodeJ=data->j;
}

void IncrementSelectedNodeI(void){
    AuxData *data=GetAuxData(selectedNodeI,selectedNodeJ);
    if(data->children->tot>0){
        selectedNodeI++;
        selectedNodeJ=data->children->items[0];
    }
    else selectedNodeI=selectedNodeJ=-1;
}

void DecrementSelectedNodeI(void){
    AuxData *data=GetAuxData(selectedNodeI,selectedNodeJ);
    if(data->parent!=-1){
        selectedNodeI--;
        selectedNodeJ=data->parent;
    }
    else selectedNodeI=selectedNodeJ=-1;
}

bool IncrementSelectedNodeJ(void){
    if(selectedNodeJ==-1)return false;
    Vector *v=GetLevel(selectedNodeI);
    if(selectedNodeJ>=v->tot-1)return false;
    selectedNodeJ++;
    return true;
}

bool DecrementSelectedNodeJ(void){
    if(selectedNodeJ<=0)return false;
    selectedNodeJ--;
    return true;
}

#ifdef __EMSCRIPTEN__
EMSCRIPTEN_KEEPALIVE void TestSelectEntity(int agent){
    if(!network || agent<0 || agent>=network->entities->tot)return;
    selectedEntity=agent;
    selectedNodeI=selectedNodeJ=-1;
    SelectView();
    numSteps=-1;
    CountingAlgorithm();
    win1->invalid=true;
}

EMSCRIPTEN_KEEPALIVE void TestSelectHistoryNode(int j){
    if(!aux || !network || currentRound<0)return;
    int si=currentRound+2;
    if(si<0 || si>=aux->tot)return;
    Vector *v=GetLevel(si);
    if(j<0 || j>=v->tot)return;
    selectedEntity=-1;
    selectedNodeI=si;
    selectedNodeJ=j;
    selectedNode=GetAuxData(si,j);
    SelectViewHelper(si,j);
    numSteps=-1;
    CountingAlgorithm();
    win1->invalid=true;
}
#endif

/* ── Student mode explanations ─────────────────────────────────────────────
   Everything below is used only while studentExplain is set (Student mode on).
   The counting algorithms record why each guess was made and what the last step
   did; the renderer and the page read those records. With Student mode off the
   algorithms skip every recording call, and nothing here runs. */

bool studentExplain=false;

typedef struct{ int kind,i,j; }ExplainEvent;
static ExplainEvent *explainEvents=NULL;
static int explainEventTot=0,explainEventCap=0;
static int *explainCut=NULL; // pairs (i,j)
static int explainCutTot=0,explainCutCap=0;
static int explainCutResult=-1,explainCutDeepest=-1,explainCutCount=0,explainCutLevel=0;
static int hoverI=-1,hoverJ=-1;
static int *hoverEdges=NULL; // quadruples (i,j,oi,oj): red edge from node (i,j) to node (oi,oj)
static int hoverEdgeTot=0,hoverEdgeCap=0;
static int explainTermCount=0;
static int explainTerms[64]; // pairs (value, multiplicity) for the hovered node's formula

static bool ValidNode(int i,int j){
    return aux && i>=0 && i<aux->tot && j>=0 && j<GetLevel(i)->tot;
}

void ExplainBeginRun(void){
    ExplainClearEvents();
    explainCutTot=0;
    explainCutResult=-1; // not evaluated
}

static void ComputeHover(AuxData *node);

// After a run of the algorithm, refresh the hovered node's formula (its guess may have changed).
void ExplainEndRun(void){
    if(!ValidNode(hoverI,hoverJ))return;
    AuxData *node=GetAuxData(hoverI,hoverJ);
    if(!algorithm || !node->visible || node->guess==-1){
        hoverI=hoverJ=-1;
        hoverEdgeTot=0;
        explainTermCount=0;
        return;
    }
    ComputeHover(node);
}

void ExplainClearEvents(void){
    explainEventTot=0;
}

void ExplainAddEvent(int kind,AuxData *node){
    if(explainEventTot==explainEventCap){
        explainEventCap=explainEventCap?explainEventCap*2:32;
        explainEvents=realloc(explainEvents,sizeof(ExplainEvent)*explainEventCap);
    }
    explainEvents[explainEventTot++]=(ExplainEvent){kind,node->i,node->j};
}

void ExplainSetCut(int result,int deepest,int count,int level){
    explainCutResult=result;
    explainCutDeepest=deepest;
    explainCutCount=count;
    explainCutLevel=level;
}

void ExplainAddCutNode(AuxData *node){
    if(explainCutTot+2>explainCutCap){
        explainCutCap=explainCutCap?explainCutCap*2:64;
        explainCut=realloc(explainCut,sizeof(int)*explainCutCap);
    }
    explainCut[explainCutTot++]=node->i;
    explainCut[explainCutTot++]=node->j;
}

static void AddHoverEdge(AuxData *from,AuxData *to){
    if(hoverEdgeTot+4>hoverEdgeCap){
        hoverEdgeCap=hoverEdgeCap?hoverEdgeCap*2:32;
        hoverEdges=realloc(hoverEdges,sizeof(int)*hoverEdgeCap);
    }
    hoverEdges[hoverEdgeTot++]=from->i;
    hoverEdges[hoverEdgeTot++]=from->j;
    hoverEdges[hoverEdgeTot++]=to->i;
    hoverEdges[hoverEdgeTot++]=to->j;
}

int ExplainHoverEdgeCount(void){
    return hoverEdgeTot/4;
}

bool ExplainHoverEdge(int k,AuxData **from,AuxData **to){
    int *e=&hoverEdges[k*4];
    if(!ValidNode(e[0],e[1]) || !ValidNode(e[2],e[3]))return false;
    *from=GetAuxData(e[0],e[1]);
    *to=GetAuxData(e[2],e[3]);
    return true;
}

static void Mark(int i,int j,unsigned char bit){
    if(ValidNode(i,j))GetAuxData(i,j)->explainMark|=bit;
}

// Called by the renderer in Student mode only: rebuild the marks of every node.
void ExplainMarkNodes(void){
    for(int i=0;i<aux->tot;i++){
        Vector *v=GetLevel(i);
        for(int j=0;j<v->tot;j++)((AuxData*)v->items[j])->explainMark=0;
    }
    if(algorithm && numSteps>0)
        for(int k=0;k<explainEventTot;k++){
            ExplainEvent *e=&explainEvents[k];
            if(!ValidNode(e->i,e->j))continue;
            AuxData *node=GetAuxData(e->i,e->j);
            if(node->guess==-1)continue; // the guess was undone later in the same run
            if(e->kind==EXPLAIN_EVENT_GUESS)node->explainMark|=EXPLAIN_MARK_GUESS;
            else if(e->kind!=EXPLAIN_EVENT_LEADERS)node->explainMark|=EXPLAIN_MARK_COUNTED;
        }
    if(algorithm==2 && explainCutResult>=1)
        for(int k=0;k<explainCutTot;k+=2)Mark(explainCut[k],explainCut[k+1],EXPLAIN_MARK_CUT);
    if(ValidNode(hoverI,hoverJ)){
        Mark(hoverI,hoverJ,EXPLAIN_MARK_HOVER);
        for(int k=0;k<hoverEdgeTot;k+=4){
            Mark(hoverEdges[k+2],hoverEdges[k+3],EXPLAIN_MARK_SOURCE);
        }
    }
}

// Collect the terms of the hovered node's formula and the red edges they come from.
static void ComputeHover(AuxData *node){
    hoverEdgeTot=0;
    explainTermCount=0;
    if(node->guess==-1)return;
    if(node->why==EXPLAIN_RATIO && ValidNode(node->i,node->whyJ)){
        // v=node, u=source; edge u'->v carries m(v,u'), edge v'->u carries m(u,v')
        AuxData *u=GetAuxData(node->i,node->whyJ);
        for(int k=0;k<u->children->tot;k++){
            AuxData *c=GetAuxData(u->i+1,u->children->items[k]);
            if(!c->visible)continue;
            for(int l=0;l<c->observations->tot;l++)
                if(c->observations->items[l]==node->j)AddHoverEdge(c,node);
            break;
        }
        for(int k=0;k<node->children->tot;k++){
            AuxData *c=GetAuxData(node->i+1,node->children->items[k]);
            if(!c->visible)continue;
            for(int l=0;l<c->observations->tot;l++)
                if(c->observations->items[l]==u->j)AddHoverEdge(c,u);
            break;
        }
        return;
    }
    if(node->why==EXPLAIN_COPY && node->parent!=-1){
        AuxData *p=GetAuxData(node->i-1,node->parent);
        AddHoverEdge(node,p); // black edge drawn as a highlight too
        return;
    }
    if(node->why==EXPLAIN_SUM || node->why==EXPLAIN_ISLE || node->why==EXPLAIN_FINAL){
        for(int k=0;k<node->children->tot && explainTermCount<32;k++){
            AuxData *c=GetAuxData(node->i+1,node->children->items[k]);
            if(!c->visible || c->guess==-1)continue;
            explainTerms[explainTermCount*2]=c->guess;
            explainTerms[explainTermCount*2+1]=1;
            explainTermCount++;
            AddHoverEdge(c,node);
        }
        return;
    }
    if(node->why==EXPLAIN_GUESSER && ValidNode(node->i-1,node->whyJ) && node->parent!=-1){
        AuxData *guesser=GetAuxData(node->i-1,node->whyJ);
        AuxData *parent=GetAuxData(node->i-1,node->parent);
        AddHoverEdge(node,guesser);
        // same terms as CumulativeMultiplicities in terminating_algo.c
        for(int k=0;k<guesser->children->tot;k++){
            AuxData *c=GetAuxData(guesser->i+1,guesser->children->items[k]);
            if(!c->visible)continue;
            for(int l=0;l<c->observations->tot;l++){
                if(c->observations->items[l]!=parent->j)continue;
                if(explainTermCount<32){
                    explainTerms[explainTermCount*2]=c->guess; // the guesser's known anonymity, not the true one
                    explainTerms[explainTermCount*2+1]=c->multiplicities->items[l];
                    explainTermCount++;
                }
                AddHoverEdge(c,parent);
            }
        }
    }
}

#ifdef __EMSCRIPTEN__
EMSCRIPTEN_KEEPALIVE void SetStudentExplain(int on){
    bool next=on?true:false;
    if(next==studentExplain)return;
    studentExplain=next;
    hoverI=hoverJ=-1;
    hoverEdgeTot=0;
    ExplainBeginRun();
    if(next && network && aux)CountingAlgorithm(); // record the reasons of the current state
    if(win1)win1->invalid=true;
}

// Hover a tree node at canvas pixel (x,y); returns 1 if a node with an explanation is hovered.
EMSCRIPTEN_KEEPALIVE int ExplainNodeAt(float x,float y){
    if(!studentExplain || !aux || !aux->tot)return 0;
    int si=-1,sj=-1;
    if(x>=SeparatorX() && !TreeMinimapContains(x,y))SelectNodeXY((int)x,(int)y,&si,&sj);
    if(si!=-1){
        AuxData *node=GetAuxData(si,sj);
        if(!algorithm || !node->visible || node->guess==-1)si=sj=-1;
    }
    if(si!=hoverI || sj!=hoverJ){
        hoverI=si; hoverJ=sj;
        if(si!=-1)ComputeHover(GetAuxData(si,sj));
        else{ hoverEdgeTot=0; explainTermCount=0; }
        if(win1)win1->invalid=true;
    }
    return si!=-1;
}

// Fields of the hovered node's explanation.
EMSCRIPTEN_KEEPALIVE int GetExplainField(int k){
    if(!ValidNode(hoverI,hoverJ))return -1;
    AuxData *node=GetAuxData(hoverI,hoverJ);
    AuxData *src=NULL;
    if(node->why==EXPLAIN_RATIO && ValidNode(node->i,node->whyJ))src=GetAuxData(node->i,node->whyJ);
    if(node->why==EXPLAIN_GUESSER && ValidNode(node->i-1,node->whyJ))src=GetAuxData(node->i-1,node->whyJ);
    switch(k){
        case 0: return node->i-1; // level as shown to the user (input layer = level 0)
        case 1: return node->j;
        case 2: return node->why;
        case 3: return node->guess;
        case 4: return src?src->i-1:-1;
        case 5: return src?src->guess:-1;
        case 6: return node->whyA;
        case 7: return node->whyB;
        case 8: return node->countedWhy;
        case 9: return node->counted?1:0;
        case 10: return node->weight;
        case 11: return node->anonymity;
        case 12: return explainTermCount;
        case 13: return node->h->input==0?1:0;
        default: return -1;
    }
}

EMSCRIPTEN_KEEPALIVE int GetExplainTerm(int k,int which){
    if(k<0 || k>=explainTermCount)return -1;
    return explainTerms[k*2+(which?1:0)];
}

// Events of the last step.
EMSCRIPTEN_KEEPALIVE int GetExplainEventCount(void){
    return studentExplain?explainEventTot:0;
}

EMSCRIPTEN_KEEPALIVE int GetExplainEvent(int k,int field){
    if(k<0 || k>=explainEventTot)return -1;
    ExplainEvent *e=&explainEvents[k];
    if(!ValidNode(e->i,e->j))return -1;
    AuxData *node=GetAuxData(e->i,e->j);
    switch(field){
        case 0: return e->kind;
        case 1: return e->i-1;
        case 2: return node->guess;
        case 3: return node->why;
        case 4: return node->whyA;
        case 5: return node->whyB;
        case 6: return node->countedWhy;
        case 7: return node->why==EXPLAIN_RATIO && ValidNode(node->i,node->whyJ)?GetAuxData(node->i,node->whyJ)->guess:-1;
        default: return -1;
    }
}

// Counting cut of the terminating algorithm: -1 not evaluated, 0 no cut, 1 cut but too early, 2 halted.
EMSCRIPTEN_KEEPALIVE int GetExplainCut(int field){
    switch(field){
        case 0: return studentExplain?explainCutResult:-1;
        case 1: return explainCutDeepest<0?-1:explainCutDeepest; // level as shown to the user
        case 2: return explainCutCount;
        case 3: return explainCutLevel;
        case 4: return explainCutTot/2;
        default: return -1;
    }
}
#endif

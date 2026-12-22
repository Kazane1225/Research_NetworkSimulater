/* Headless benchmark and cross-build check on large, dense networks.

   Build it once against src/ of this branch and once, with -DORIGINAL, against src/ of main
   (see run_dense_network.sh), then:
     time  N P R REPS   edit times; P is the link probability in percent
     canon SEEDS        canonical digest of the tree of SEEDS small random networks
     big   N P R SEED   canonical digest of the tree of one large network
     count N P R        both counting algorithms, run from the leader's vista
     edits N P R EDITS  random edits, each compared with a rebuild from round 0 (not in Original)

   Every round of a (N,P) network is a bidirectional ring, so that the round is connected, plus
   a bidirectional link between each other pair of agents with probability P. Agent 0 leads.

   The canonical digest names a class by its smallest agent, so it depends neither on sibling
   order nor on addresses: equal output of the two builds means isomorphic history trees. */

#include "main.h"
#include <string.h>
#include <stdint.h>
#include <emscripten/heap.h>

static WindowData stubWindow;
WindowData *win1=&stubWindow;
float separator=0.5f;
bool quit=false;
void SetWindowContext(WindowData *win){ (void)win; }
void DisplayMessage(const char *format,...){ (void)format; }
void UndisplayMessage(void){}
void Exit(const char *m){ fprintf(stderr,"%s\n",m); exit(1); }

#ifndef ORIGINAL /* auxdata.c refers to the tree view; nothing is drawn here */
void UpdateTreeView(void){ }
float TreeNodeRadius(void){ return 0; }
float TreeScreenY(float y){ (void)y; return 0; }
float TreeScreenX(float x){ (void)x; return 0; }
float SeparatorX(void){ return 0; }
bool TreeMinimapContains(float sx,float sy){ (void)sx; (void)sy; return 0; }
#endif

#ifdef ORIGINAL
static void ExecuteNetworkFromRound(int r){ (void)r; ExecuteNetwork(); }
static void ReExecuteLastRound(void){ ExecuteNetwork(); }
#endif

static uint64_t rngState;
static uint32_t Rand(void){
    rngState=rngState*6364136223846793005ULL+1442695040888963407ULL;
    return (uint32_t)(rngState>>33);
}
static int RandInt(int lo,int hi){ return lo+(int)(Rand()%(uint32_t)(hi-lo+1)); }

static uint64_t digest;
static void Mix(uint64_t v){
    for(int i=0;i<8;i++){ digest^=(v>>(8*i))&0xff; digest*=1099511628211ULL; }
}
static int CmpU64(const void *a,const void *b){
    uint64_t x=*(const uint64_t*)a,y=*(const uint64_t*)b;
    return (x>y)-(x<y);
}

/* Nodes and red edges of the tree, and its canonical digest. */
static long nodes,redEdges;
static uint64_t Canonical(void){
    int n=network->entities->tot,L=aux->tot;
    digest=14695981039346656037ULL;
    nodes=redEdges=0;
    int **rep=malloc((size_t)L*sizeof(int*));
    for(int i=0;i<L;i++){
        int m=GetLevel(i)->tot;
        nodes+=m;
        rep[i]=malloc((size_t)m*sizeof(int));
        for(int j=0;j<m;j++)rep[i][j]=-1;
    }
    for(int e=0;e<n;e++)
        for(HistoryTree *h=GetEntity(e)->finalLeaf;h;h=h->parent){
            AuxData *d=h->data;
            if(rep[d->i][d->j]<0)rep[d->i][d->j]=e;
        }
    uint64_t *edges=malloc((size_t)n*sizeof(uint64_t));
    for(int i=0;i<L;i++){
        int m=GetLevel(i)->tot;
        int *at=malloc((size_t)n*sizeof(int));
        for(int e=0;e<n;e++)at[e]=-1;
        for(int j=0;j<m;j++){
            if(rep[i][j]<0){ printf("node without agent\n"); exit(1); }
            at[rep[i][j]]=j;
        }
        for(int e=0;e<n;e++){
            if(at[e]<0)continue;
            AuxData *d=GetAuxData(i,at[e]);
            HistoryTree *h=d->h;
            Mix((uint64_t)i); Mix((uint64_t)e); Mix((uint64_t)(h->input+7)); Mix((uint64_t)(h->outdegree+7));
            Mix((uint64_t)d->anonymity);
            if(h->parent){ AuxData *p=h->parent->data; Mix((uint64_t)rep[p->i][p->j]); }
            int k=h->observations->tot;
            redEdges+=k;
            for(int a=0;a<k;a++){
                Observation *o=h->observations->items[a];
                AuxData *t=o->history->data;
                edges[a]=((uint64_t)rep[t->i][t->j]<<32)|(uint32_t)o->multiplicity;
            }
            qsort(edges,(size_t)k,sizeof *edges,CmpU64);
            for(int a=0;a<k;a++)Mix(edges[a]);
        }
        free(at);
    }
    free(edges);
    for(int i=0;i<L;i++)free(rep[i]);
    free(rep);
    return digest;
}

static void NewEmptyNetwork(void){
    drawingEdge=draggingEntity=false;
    selectedEntity=selectedNodeI=selectedNodeJ=-1;
    selectedNode=NULL;
    DoneNetwork();
    network=malloc(sizeof(Network));
    network->entities=NewVector(8);
    network->rounds=NewVector(8);
}

/* AddInteraction scans the round for an existing link; here each pair is generated once. */
static long directedLinks;
static void PushLink(Vector *v,int a,int b){
    Interaction *x=malloc(sizeof(Interaction));
    x->e1=GetEntity(a); x->e2=GetEntity(b); x->multiplicity=1;
    AddVector(v,x);
    directedLinks++;
}
static void DenseRound(int r,int n,int p){
    Vector *v=network->rounds->items[r];
    for(int a=0;a<n;a++)
        for(int b=a+1;b<n;b++)
            if(b==a+1 || (a==0 && b==n-1) || RandInt(0,99)<p){ PushLink(v,a,b); PushLink(v,b,a); }
}
static void DenseNetwork(int n,int p,int R,int seed){
    NewEmptyNetwork();
    rngState=(uint64_t)seed*0x9e3779b97f4a7c15ULL;
    directedLinks=0;
    for(int i=0;i<n;i++)AddEntity(i?1:0,0.0f,0.0f);
    for(int r=0;r<R;r++){ InsertRound(r,false); DenseRound(r,n,p); }
    currentRound=0;
}

static void Time(int n,int p,int R,int reps){
    DenseNetwork(n,p,R,12345);
    double t=emscripten_get_now();
    ExecuteNetwork();
    double build=emscripten_get_now()-t;
    printf("n=%d p=%d R=%d links/round=%ld build=%.2f",n,p,R,directedLinks/(R*2),build);
    fflush(stdout);
    double mid=0,last=0;
    bool middleOnly=reps==0; /* for Original, whose every edit is the same full rebuild */
    if(middleOnly)reps=1;
    for(int k=-1;k<reps;k++){ /* the first repetition is a warm-up, except when only one is run */
        if(k<0 && reps==1)continue;
        InsertRound(1,true);
        t=emscripten_get_now(); ExecuteNetworkFromRound(1); double a=emscripten_get_now()-t;
        DeleteRound(1);
        t=emscripten_get_now(); ExecuteNetworkFromRound(1); a+=emscripten_get_now()-t;
        if(middleOnly){ mid=a/2; break; }
        AddInteraction(R-1,0,n/2,1);
        t=emscripten_get_now(); ReExecuteLastRound(); double b=emscripten_get_now()-t;
        AddInteraction(R-1,0,n/2,-1);
        t=emscripten_get_now(); ReExecuteLastRound(); b+=emscripten_get_now()-t;
        if(k>=0){ mid+=a/2; last+=b/2; }
    }
    uint64_t c=Canonical();
    printf(" middle=%.3f last=%.3f nodes=%ld red=%ld heapMB=%.0f %016llx\n",mid/reps,last/reps,nodes,redEdges,
           (double)emscripten_get_heap_size()/1048576.0,(unsigned long long)c);
}

static void SmallRandom(int seed){
    NewEmptyNetwork();
    rngState=(uint64_t)seed*0x9e3779b97f4a7c15ULL;
    outAware=(seed%2)==0;
    int n=RandInt(1,12),inputs=RandInt(1,3),R=RandInt(1,15);
    for(int i=0;i<n;i++)AddEntity(RandInt(0,inputs-1),0.0f,0.0f);
    for(int r=0;r<R;r++){
        InsertRound(r,false);
        int links=RandInt(0,2*n);
        for(int k=0;k<links;k++){
            int a=RandInt(0,n-1),b=RandInt(0,n-1),m=RandInt(1,3);
            if(RandInt(0,2))AddDoubleInteraction(r,a,b,m); else AddInteraction(r,a,b,m);
        }
    }
    currentRound=0;
    ExecuteNetwork();
}

static void Count(int n,int p,int R){
    DenseNetwork(n,p,R,12345);
    ExecuteNetwork();
    selectedEntity=0;
    numSteps=-1;
    for(algorithm=1;algorithm<=2;algorithm++){
        int first=-1,wrongAfter=-1,wrongHalt=0; double worst=0;
        for(currentRound=0;currentRound<R;currentRound++){
            double t=emscripten_get_now();
            CountingAlgorithm();
            t=emscripten_get_now()-t;
            if(t>worst)worst=t;
            AuxData *root=GetAuxData(0,0);
            bool ok=root->guess==n; /* the terminating algorithm sets the root only when it halts */
            if(algorithm==2 && root->guess!=-1 && !ok)wrongHalt++;
            if(ok && first<0)first=currentRound+1;
            if(!ok && first>=0)wrongAfter=currentRound+1;
        }
        printf("n=%d p=%d R=%d alg=%d first correct round=%d later wrong=%d wrong halts=%d slowest=%.2f ms\n",
               n,p,R,algorithm,first,wrongAfter,wrongHalt,worst);
    }
}

#ifndef ORIGINAL
/* Order-sensitive: sibling order, layout and agent leaves as well as the classes. */
static uint64_t FullState(void){
    uint64_t c=Canonical();
    for(int i=0;i<aux->tot;i++)
        for(int j=0;j<GetLevel(i)->tot;j++){
            AuxData *d=GetAuxData(i,j);
            uint32_t x,y;
            memcpy(&x,&d->x,4); memcpy(&y,&d->y,4);
            Mix((uint64_t)(d->parent+7)); Mix((uint64_t)d->width); Mix(x); Mix(y); Mix((uint64_t)d->anonymity);
            Mix((uint64_t)d->observations->tot);
            for(int k=0;k<d->children->tot;k++)Mix((uint64_t)d->children->items[k]);
            for(int k=0;k<d->observations->tot;k++){ /* aux mirrors the tree edge for edge */
                Observation *o=d->h->observations->items[k];
                if(GetAuxData(i-1,d->observations->items[k])->h!=o->history || d->multiplicities->items[k]!=o->multiplicity){
                    printf("FAIL aux red edge\n"); exit(1);
                }
            }
        }
    for(int e=0;e<network->entities->tot;e++)Mix((uint64_t)((AuxData*)GetEntity(e)->finalLeaf->data)->j);
    return digest^c;
}
static void Edits(int n,int p,int R,int edits,int seed){
    outAware=(seed%2)==0;
    DenseNetwork(n,p,R,seed);
    ExecuteNetwork();
    int bad=0;
    for(int k=0;k<edits;k++){
        int tot=network->rounds->tot,op=RandInt(0,3);
        currentRound=RandInt(0,2)?RandInt(0,tot-1):tot-1;
        bool last=currentRound==tot-1;
        if(op==0){
            InsertRound(++currentRound,true);
            if(last)AppendLastRound(); else ExecuteNetworkFromRound(currentRound);
        }
        else if(op==1 && tot>2){
            DeleteRound(currentRound);
            if(last)RollBackLastRound(); else ExecuteNetworkFromRound(currentRound);
        }
        else{
            int a=RandInt(0,n-1),b=RandInt(0,n-1);
            AddInteraction(currentRound,a,b,RandInt(0,1)?1:-1);
            if(last)ReExecuteLastRound(); else ExecuteNetworkFromRound(currentRound);
        }
        uint64_t inc=FullState();
        ExecuteNetwork();
        if(FullState()!=inc)bad++;
    }
    printf("n=%d p=%d R=%d seed=%d edits=%d mismatches=%d\n",n,p,R,seed,edits,bad);
}
#endif

int main(int c,char **v){
    outAware=false;
    if(c==6 && !strcmp(v[1],"time"))Time(atoi(v[2]),atoi(v[3]),atoi(v[4]),atoi(v[5]));
    else if(c==5 && !strcmp(v[1],"count"))Count(atoi(v[2]),atoi(v[3]),atoi(v[4]));
    else if(c==6 && !strcmp(v[1],"big")){
        int s=atoi(v[5]);
        outAware=(s%2)==0;
        DenseNetwork(atoi(v[2]),atoi(v[3]),atoi(v[4]),s);
        ExecuteNetwork();
        uint64_t d=Canonical();
        printf("n=%s p=%s R=%s seed=%d nodes=%ld red=%ld %016llx\n",v[2],v[3],v[4],s,nodes,redEdges,(unsigned long long)d);
    }
    else if(c==3 && !strcmp(v[1],"canon"))
        for(int s=1;s<=atoi(v[2]);s++){ SmallRandom(s); printf("%d %016llx\n",s,(unsigned long long)Canonical()); }
#ifndef ORIGINAL
    else if(c==7 && !strcmp(v[1],"edits"))Edits(atoi(v[2]),atoi(v[3]),atoi(v[4]),atoi(v[5]),atoi(v[6]));
#endif
    else{ fprintf(stderr,"bad arguments\n"); return 2; }
    return 0;
}

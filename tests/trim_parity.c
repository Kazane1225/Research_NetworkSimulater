/* Headless check of incremental history-tree edits.

   Usage (node, after building with tests/run_trim_parity.sh):
     node trim_parity.js inc  SEEDS    random edit sequences through the incremental paths
     node trim_parity.js full SEEDS    the same sequences, rebuilding from round 0 after every edit
     node trim_parity.js time N R REPS  timing of middle edits on a long execution

   inc and full print one line per edit: a digest of aux (which mirrors finalHistory node for
   node) and of every entity's leaf. The two outputs must be identical, and inc must not change
   between two builds that are meant to produce the same state.
   Use `dump inc|full SEED EDITS` to print the whole state when two digests differ. */

#include "../src/main.h"
#include <string.h>
#include <stdint.h>

static WindowData stubWindow;
WindowData *win1=&stubWindow;
float separator=0.5f;
bool quit=false;

void SetWindowContext(WindowData *win){ (void)win; }
void DisplayMessage(const char *format,...){ (void)format; }
void UndisplayMessage(void){}
void Exit(const char *m){ fprintf(stderr,"%s\n",m); exit(1); }

/* ── deterministic random numbers ─────────────────────────────────────────── */

static uint64_t rngState;
static uint32_t Rand(void){
    rngState=rngState*6364136223846793005ULL+1442695040888963407ULL;
    return (uint32_t)(rngState>>33);
}
static int RandInt(int lo,int hi){ return lo+(int)(Rand()%(uint32_t)(hi-lo+1)); }

/* ── state digest ─────────────────────────────────────────────────────────── */

static uint64_t digest;
static void Mix(uint64_t v){
    for(int i=0;i<8;i++){
        digest^=(v>>(8*i))&0xff;
        digest*=1099511628211ULL;
    }
}
static void MixFloat(float f){
    uint32_t u;
    memcpy(&u,&f,sizeof u);
    Mix(u);
}

static int failures=0;
static void Check(bool ok,const char *what,int step){
    if(ok)return;
    failures++;
    printf("INVARIANT %s at step %d\n",what,step);
}

static uint64_t StateDigest(int step){
    digest=14695981039346656037ULL;
    int n=network->entities->tot;
    int R=network->rounds->tot;
    Mix((uint64_t)n);
    Mix((uint64_t)R);
    Check(aux!=NULL,"aux exists",step);
    if(!aux)return digest;
    Check(aux->tot==R+2,"aux has R+2 levels",step);
    Mix((uint64_t)aux->tot);
    int totalAnonymity=0;
    for(int i=0;i<aux->tot;i++){
        Vector *v=GetLevel(i);
        Mix((uint64_t)v->tot);
        for(int j=0;j<v->tot;j++){
            AuxData *d=v->items[j];
            Check(d->i==i && d->j==j,"aux indices",step);
            Check(d->h && d->h->data==d,"history node points back to aux",step);
            Check(d->h->level==i-1,"history level matches aux level",step);
            if(i>0){
                AuxData *p=GetAuxData(i-1,d->parent);
                Check(p->h==d->h->parent,"aux parent matches history parent",step);
            }
            Check(d->children->tot==d->h->children->tot,"aux child count",step);
            for(int k=0;k<d->children->tot;k++)
                Check(GetAuxData(i+1,d->children->items[k])->h==d->h->children->items[k],"aux child matches history child",step);
            Check(d->observations->tot==d->h->observations->tot,"aux red-edge count",step);
            for(int k=0;k<d->observations->tot;k++){
                Observation *o=d->h->observations->items[k];
                Check(GetAuxData(i-1,d->observations->items[k])->h==o->history,"aux red edge matches history red edge",step);
                Check(d->multiplicities->items[k]==o->multiplicity,"aux multiplicity",step);
            }
            Mix((uint64_t)(d->h->input+7));
            Mix((uint64_t)(d->outdegree+7));
            Mix((uint64_t)(d->parent+7));
            Mix((uint64_t)d->width);
            MixFloat(d->x);
            MixFloat(d->y);
            Mix((uint64_t)d->anonymity);
            Mix((uint64_t)(d->guess+7));
            Mix((uint64_t)d->locked);
            Mix((uint64_t)d->counted);
            Mix((uint64_t)d->weight);
            Mix((uint64_t)d->cumulativeAnonymity);
            Mix((uint64_t)d->guesser);
            for(int k=0;k<d->children->tot;k++)Mix((uint64_t)d->children->items[k]);
            /* red edges are kept sorted by node address, which depends on allocation order,
               so they are compared as a multiset */
            int m=d->observations->tot;
            uint64_t *edges=malloc((size_t)(m>0?m:1)*sizeof(uint64_t));
            for(int k=0;k<m;k++)
                edges[k]=((uint64_t)d->observations->items[k]<<32)|(uint32_t)d->multiplicities->items[k];
            for(int a=1;a<m;a++)
                for(int b=a;b>0 && edges[b-1]>edges[b];b--){ uint64_t t=edges[b]; edges[b]=edges[b-1]; edges[b-1]=t; }
            for(int k=0;k<m;k++)Mix(edges[k]);
            free(edges);
            if(i==aux->tot-1)totalAnonymity+=d->anonymity;
        }
    }
    Check(totalAnonymity==n,"deepest level anonymities sum to n",step);
    Check(GetAuxData(0,0)->anonymity==n,"root anonymity is n",step);
    for(int e=0;e<n;e++){
        HistoryTree *leaf=GetEntity(e)->finalLeaf;
        Check(leaf && leaf->data,"entity leaf has aux",step);
        if(!leaf || !leaf->data)continue;
        AuxData *d=leaf->data;
        Check(d->i==aux->tot-1,"entity leaf is in the deepest level",step);
        Mix((uint64_t)d->i);
        Mix((uint64_t)d->j);
    }
    return digest;
}

/* ── networks ─────────────────────────────────────────────────────────────── */

static void NewEmptyNetwork(void){
    drawingEdge=draggingEntity=false;
    selectedEntity=selectedNodeI=selectedNodeJ=-1;
    selectedNode=NULL;
    DoneNetwork();
    network=malloc(sizeof(Network));
    network->entities=NewVector(8);
    network->rounds=NewVector(8);
}

static void RandomRound(int r,int n){
    int links=RandInt(0,2*n);
    for(int k=0;k<links;k++){
        int a=RandInt(0,n-1),b=RandInt(0,n-1);
        int m=RandInt(1,3);
        if(RandInt(0,2))AddDoubleInteraction(r,a,b,m);
        else AddInteraction(r,a,b,m);
    }
}

static void RandomNetwork(void){
    NewEmptyNetwork();
    int n=RandInt(1,9);
    int inputs=RandInt(1,3);
    for(int i=0;i<n;i++)AddEntity(RandInt(0,inputs-1),0.0f,0.0f);
    int R=RandInt(1,30);
    for(int r=0;r<R;r++){
        InsertRound(r,false);
        RandomRound(r,n);
    }
    currentRound=0;
    ExecuteNetwork();
}

/* ── edits, dispatched the way events.c dispatches them ───────────────────── */

static bool fullMode=false;

static void Rebuild(void (*incremental)(void),int fromRound){
    if(fullMode)ExecuteNetwork();
    else if(incremental)incremental();
    else ExecuteNetworkFromRound(fromRound);
}

static void PickCurrentRound(void){
    int R=network->rounds->tot;
    if(R==0){ currentRound=-1; return; }
    /* bias toward the last round and round 0, where the special cases are */
    int k=RandInt(0,3);
    if(k==0)currentRound=R-1;
    else if(k==1)currentRound=0;
    else currentRound=RandInt(0,R-1);
}

static const char *RandomEdit(void){
    int n=network->entities->tot;
    PickCurrentRound();
    int R=network->rounds->tot;
    int op=RandInt(0,9);
    if(R==0)op=0;
    if(op<=1){ /* + : insert a round after the current one */
        InsertRound(++currentRound,true);
        if(currentRound==network->rounds->tot-1)Rebuild(AppendLastRound,0);
        else Rebuild(NULL,currentRound);
        return "insert";
    }
    if(op<=3){ /* - : delete the current round */
        DeleteRound(currentRound);
        if(currentRound==network->rounds->tot){
            currentRound--;
            Rebuild(RollBackLastRound,0);
        }
        else Rebuild(NULL,currentRound);
        return "delete";
    }
    if(op==4){ /* Backspace : clear the current round */
        DeleteInteractions(currentRound);
        if(currentRound==network->rounds->tot-1)Rebuild(ReExecuteLastRound,0);
        else Rebuild(NULL,currentRound);
        return "clear";
    }
    int a=RandInt(0,n-1),b=RandInt(0,n-1);
    int mult=RandInt(0,2)?1:-1;
    bool bothWays=RandInt(0,1);
    bool allRounds=(op==9);
    if(allRounds)
        for(int r=0;r<R;r++){
            AddInteraction(r,a,b,mult);
            if(bothWays && a!=b)AddInteraction(r,b,a,mult);
        }
    else{
        AddInteraction(currentRound,a,b,mult);
        if(bothWays && a!=b)AddInteraction(currentRound,b,a,mult);
    }
    if(!allRounds && currentRound==R-1)Rebuild(ReExecuteLastRound,0);
    else Rebuild(NULL,allRounds?0:currentRound);
    return allRounds?"all-rounds link":"link";
}

static void RunParity(int seeds){
    int steps=0;
    for(int seed=1;seed<=seeds;seed++){
        rngState=(uint64_t)seed*0x9e3779b97f4a7c15ULL;
        outAware=(seed%2)==0;
        RandomNetwork();
        printf("seed %d n=%d R=%d outAware=%d %016llx\n",seed,network->entities->tot,network->rounds->tot,outAware,
               (unsigned long long)StateDigest(steps));
        int edits=RandInt(20,60);
        for(int k=0;k<edits;k++){
            const char *what=RandomEdit();
            steps++;
            printf("  %s R=%d %016llx\n",what,network->rounds->tot,(unsigned long long)StateDigest(steps));
        }
    }
    printf("steps %d invariant failures %d\n",steps,failures);
}

/* ── timing ───────────────────────────────────────────────────────────────── */

static void RingNetwork(int n,int R){
    NewEmptyNetwork();
    for(int i=0;i<n;i++)AddEntity(i?1:0,0.0f,0.0f);
    rngState=12345;
    for(int r=0;r<R;r++){
        InsertRound(r,false);
        for(int i=0;i<n;i++)AddDoubleInteraction(r,i,(i+1)%n,1);
        AddDoubleInteraction(r,RandInt(0,n-1),RandInt(0,n-1),1);
    }
    currentRound=0;
    ExecuteNetwork();
}

static void RunTiming(int n,int R,int reps){
    RingNetwork(n,R);
    int nodes=0;
    for(int i=0;i<aux->tot;i++)nodes+=GetLevel(i)->tot;
    printf("n=%d R=%d tree nodes=%d\n",n,R,nodes);
    double t0=emscripten_get_now();
    for(int k=0;k<reps;k++){
        InsertRound(1,true);
        ExecuteNetworkFromRound(1);
        DeleteRound(1);
        ExecuteNetworkFromRound(1);
    }
    double t1=emscripten_get_now();
    printf("middle insert+delete at round 1: %.2f ms per edit\n",(t1-t0)/(2.0*reps));
    t0=emscripten_get_now();
    for(int k=0;k<reps;k++){
        for(int r=0;r<R;r++)AddInteraction(r,0,n-1,1);
        ExecuteNetworkFromRound(0);
        for(int r=0;r<R;r++)AddInteraction(r,0,n-1,-1);
        ExecuteNetworkFromRound(0);
    }
    t1=emscripten_get_now();
    printf("all-rounds link edit: %.2f ms per edit\n",(t1-t0)/(2.0*reps));
    t0=emscripten_get_now();
    for(int k=0;k<reps;k++){
        AddInteraction(R-1,0,n-1,1);
        ReExecuteLastRound();
        AddInteraction(R-1,0,n-1,-1);
        ReExecuteLastRound();
    }
    t1=emscripten_get_now();
    printf("last-round link edit: %.2f ms per edit\n",(t1-t0)/(2.0*reps));
    printf("state %016llx\n",(unsigned long long)StateDigest(0));
}

static void DumpState(void){
    for(int i=0;i<aux->tot;i++){
        Vector *v=GetLevel(i);
        for(int j=0;j<v->tot;j++){
            AuxData *d=v->items[j];
            printf("(%d,%d) in=%d od=%d par=%d w=%d x=%a y=%a an=%d ch=[",i,j,d->h->input,d->outdegree,d->parent,d->width,d->x,d->y,d->anonymity);
            for(int k=0;k<d->children->tot;k++)printf("%d ",d->children->items[k]);
            printf("] obs=[");
            for(int k=0;k<d->observations->tot;k++)printf("%d*%d ",d->observations->items[k],d->multiplicities->items[k]);
            printf("]\n");
        }
    }
    for(int e=0;e<network->entities->tot;e++){
        AuxData *d=GetEntity(e)->finalLeaf->data;
        printf("entity %d -> (%d,%d)\n",e,d->i,d->j);
    }
}

static void RunDump(int seed,int edits){
    rngState=(uint64_t)seed*0x9e3779b97f4a7c15ULL;
    outAware=(seed%2)==0;
    RandomNetwork();
    RandInt(20,60);
    for(int k=0;k<edits;k++)printf("%s\n",RandomEdit());
    DumpState();
}

int main(int argc,char **argv){
    if(argc>=5 && !strcmp(argv[1],"dump")){
        fullMode=!strcmp(argv[2],"full");
        RunDump(atoi(argv[3]),atoi(argv[4]));
        return 0;
    }
    if(argc>=3 && (!strcmp(argv[1],"inc") || !strcmp(argv[1],"full"))){
        fullMode=!strcmp(argv[1],"full");
        RunParity(atoi(argv[2]));
        return failures?1:0;
    }
    if(argc>=5 && !strcmp(argv[1],"time")){
        RunTiming(atoi(argv[2]),atoi(argv[3]),atoi(argv[4]));
        return failures?1:0;
    }
    fprintf(stderr,"usage: inc|full SEEDS  or  time N R REPS\n");
    return 2;
}

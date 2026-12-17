/* Order-independent comparison of the history tree built by two source trees.

   Compiled once against Original's src/ and once against Current's src/, with the same
   inputs. Every line it prints is independent of sibling order and of entity order, so the
   two outputs must be identical when the two builds produce isomorphic trees.

   For each network it prints:
     tree   a canonical digest of every level of finalHistory
     leaf   for every agent (identified by its id, not its index), the canonical label of its leaf
     vista  for every agent and every round, the canonical labels of the nodes the page marks visible
     algo   for every agent and both counting algorithms run to the end, the guesses and counted
            flags on the visible nodes, by canonical label, and the root's guess

     wrongCounted  (only when nonzero) visible nodes the terminating algorithm marked counted
            whose guess differs from the true anonymity; must never appear on lseed networks
     counted  digest of the counted nodes only (label, guess) and how many there are

   Networks: every file given on the command line (outAware 0 and 1), then "seed" networks
   with no restriction (several or no leaders, one-way links, disconnected rounds), then
   "lseed" networks that meet the algorithms' assumptions: exactly one leader (input 0) and
   a connected network of two-way links in every round. The header line of each network
   reports n, R, outAware and the number of leaders.
   Environment: ISO_MAXN / ISO_MAXR bound the random sizes (default 9 / 30), ISO_SEED0
   offsets the seeds, ISO_DUMP="lseed 205" prints every node of that network after each run.

   The canonical label of a node is a hash of (label of its parent, input, outdegree,
   sorted multiset of (label of observed node, multiplicity)): exactly the data that defines
   a class, so it does not depend on where the node sits among its siblings. */

#include "main.h"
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
Uint64 SDL_GetPerformanceCounter(void){ return 0; }
Uint64 SDL_GetPerformanceFrequency(void){ return 1000000; }
Uint64 SDL_GetTicks(void){ return 0; }

static uint64_t rngState;
static uint32_t Rand(void){
    rngState=rngState*6364136223846793005ULL+1442695040888963407ULL;
    return (uint32_t)(rngState>>33);
}
static int RandInt(int lo,int hi){ return lo+(int)(Rand()%(uint32_t)(hi-lo+1)); }

static uint64_t H(uint64_t h,uint64_t v){
    for(int i=0;i<8;i++){ h^=(v>>(8*i))&0xff; h*=1099511628211ULL; }
    return h;
}
static int CmpU64(const void *a,const void *b){
    uint64_t x=*(const uint64_t*)a,y=*(const uint64_t*)b;
    return x<y?-1:x>y;
}

/* ── canonical labels, stored in HistoryTree.reference's slot via a side table ── */

typedef struct{ HistoryTree *h; uint64_t label; }Lab;
static Lab *labTab=NULL;
static int labTot=0,labCap=0;
static uint64_t LabelOf(HistoryTree *h){
    for(int i=labTot-1;i>=0;i--)if(labTab[i].h==h)return labTab[i].label; /* small trees: linear is fine */
    fprintf(stderr,"unlabelled node\n"); exit(3);
}
static void SetLabel(HistoryTree *h,uint64_t l){
    if(labTot==labCap){ labCap=labCap?labCap*2:256; labTab=realloc(labTab,sizeof(Lab)*labCap); }
    labTab[labTot++]=(Lab){h,l};
}

static int problems=0;

/* Label every node level by level and return the digest of the whole tree. */
static uint64_t LabelTree(HistoryTree *root){
    labTot=0;
    SetLabel(root,0x1234567ULL);
    Vector *level=NewVector(8);
    AddVector(level,root);
    uint64_t tree=14695981039346656037ULL;
    int depth=0;
    while(level->tot){
        Vector *next=NewVector(8);
        int cnt=0;
        for(int i=0;i<level->tot;i++){
            HistoryTree *p=level->items[i];
            for(int k=0;k<p->children->tot;k++){ AddVector(next,p->children->items[k]); cnt++; }
        }
        uint64_t *ls=malloc(sizeof(uint64_t)*(cnt?cnt:1));
        for(int i=0;i<next->tot;i++){
            HistoryTree *c=next->items[i];
            int m=c->observations->tot;
            uint64_t *obs=malloc(sizeof(uint64_t)*(m?m:1));
            for(int k=0;k<m;k++){
                Observation *o=c->observations->items[k];
                obs[k]=H(H(14695981039346656037ULL,LabelOf(o->history)),(uint64_t)o->multiplicity);
            }
            qsort(obs,m,sizeof(uint64_t),CmpU64);
            uint64_t l=H(14695981039346656037ULL,LabelOf(c->parent));
            l=H(l,(uint64_t)(c->input+1000));
            l=H(l,(uint64_t)(c->outdegree+1000));
            l=H(l,(uint64_t)m);
            for(int k=0;k<m;k++)l=H(l,obs[k]);
            free(obs);
            SetLabel(c,l);
            ls[i]=l;
        }
        qsort(ls,cnt,sizeof(uint64_t),CmpU64);
        for(int i=1;i<cnt;i++)if(ls[i]==ls[i-1]){ problems++; printf("PROBLEM duplicate class at depth %d\n",depth); }
        tree=H(tree,(uint64_t)cnt);
        for(int i=0;i<cnt;i++)tree=H(tree,ls[i]);
        free(ls);
        FreeVector(level);
        level=next;
        depth++;
    }
    FreeVector(level);
    return tree;
}

static int EntityIndexById(int id){
    for(int i=0;i<network->entities->tot;i++)if((int)GetEntity(i)->x==id)return i;
    fprintf(stderr,"missing entity %d\n",id); exit(4);
}

/* digest of (label, value...) records, sorted so that node order does not matter */
static uint64_t SortedDigest(uint64_t *rec,int tot){
    qsort(rec,tot,sizeof(uint64_t),CmpU64);
    uint64_t d=H(14695981039346656037ULL,(uint64_t)tot);
    for(int i=0;i<tot;i++)d=H(d,rec[i]);
    return d;
}

static uint64_t VisibleDigest(bool withGuesses){
    int tot=0;
    for(int i=0;i<aux->tot;i++)tot+=GetLevel(i)->tot;
    uint64_t *rec=malloc(sizeof(uint64_t)*(tot?tot:1));
    int k=0;
    for(int i=0;i<aux->tot;i++)
        for(int j=0;j<GetLevel(i)->tot;j++){
            AuxData *d=GetAuxData(i,j);
            if(!d->visible)continue;
            uint64_t r=H(14695981039346656037ULL,LabelOf(d->h));
            if(withGuesses){
                r=H(r,(uint64_t)(d->guess+7));
                r=H(r,(uint64_t)d->counted);
            }
            rec[k++]=r;
        }
    uint64_t dg=SortedDigest(rec,k);
    free(rec);
    return dg;
}

static void Report(const char *name){
    int n=network->entities->tot,R=network->rounds->tot;
    int leaders=0;
    for(int i=0;i<n;i++)if(GetEntity(i)->input==0)leaders++;
    printf("%s n=%d R=%d outAware=%d leaders=%d\n",name,n,R,outAware,leaders);
    if(!finalHistory || !aux){ printf("  no tree\n"); return; }
    printf("  tree %016llx\n",(unsigned long long)LabelTree(finalHistory));
    for(int id=0;id<n;id++){
        Entity *e=GetEntity(EntityIndexById(id));
        printf("  leaf %d %016llx\n",id,(unsigned long long)LabelOf(e->finalLeaf));
    }
    for(int id=0;id<n;id++){
        int idx=EntityIndexById(id);
        printf("  vista %d",id);
        for(int r=0;r<R;r++){
            selectedEntity=idx; selectedNodeI=selectedNodeJ=-1; selectedNode=NULL;
            currentRound=r; algorithm=0; numSteps=-1;
            CountingAlgorithm();
            printf(" %04llx",(unsigned long long)(VisibleDigest(false)&0xffff));
        }
        printf("\n");
    }
    for(int a=1;a<=2;a++)
        for(int id=0;id<n;id++){
            int idx=EntityIndexById(id);
            selectedEntity=idx; selectedNodeI=selectedNodeJ=-1; selectedNode=NULL;
            currentRound=R>0?R-1:-1; algorithm=a; numSteps=-1;
            CountingAlgorithm();
            printf("  algo%d %d %016llx root=%d\n",a,id,(unsigned long long)VisibleDigest(true),GetAuxData(0,0)->guess);
            int wrongCounted=0,wrongGuess=0;
            for(int i=0;i<aux->tot;i++)
                for(int j=0;j<GetLevel(i)->tot;j++){
                    AuxData *d=GetAuxData(i,j);
                    if(!d->visible)continue;
                    if(d->counted && d->guess!=d->anonymity)wrongCounted++;
                    if(d->guess!=-1 && d->guess!=d->anonymity)wrongGuess++;
                }
            if(wrongCounted)printf("  wrongCounted algo%d %d %d\n",a,id,wrongCounted);
            { /* digest of the counted nodes only (label, guess) */
                int tot=0;
                for(int i=0;i<aux->tot;i++)tot+=GetLevel(i)->tot;
                uint64_t *rec=malloc(sizeof(uint64_t)*(tot?tot:1));
                int k=0;
                for(int i=0;i<aux->tot;i++)
                    for(int j=0;j<GetLevel(i)->tot;j++){
                        AuxData *d=GetAuxData(i,j);
                        if(!d->visible || !d->counted)continue;
                        rec[k++]=H(H(14695981039346656037ULL,LabelOf(d->h)),(uint64_t)(d->guess+7));
                    }
                printf("  counted algo%d %d %016llx k=%d\n",a,id,(unsigned long long)SortedDigest(rec,k),k);
                free(rec);
            }
            const char *dump=getenv("ISO_DUMP");
            if(dump && !strcmp(dump,name) && id==0){
                for(int i=0;i<aux->tot;i++){
                    printf("    algo%d L%d:",a,i-1);
                    for(int j=0;j<GetLevel(i)->tot;j++){
                        AuxData *d=GetAuxData(i,j);
                        printf(" [%04x in%d %s g%d a%d%s]",(unsigned)(LabelOf(d->h)&0xffff),d->h->input,d->visible?"v":"-",d->guess,d->anonymity,d->counted?" C":"");
                    }
                    printf("\n");
                }
            }
        }
    algorithm=0;
}

/* ── networks ── */

static void Empty(void){
    drawingEdge=draggingEntity=false;
    selectedEntity=selectedNodeI=selectedNodeJ=-1;
    selectedNode=NULL;
    DoneNetwork();
    network=malloc(sizeof(Network));
    network->entities=NewVector(8);
    network->rounds=NewVector(8);
}

/* size of random networks; raise with ISO_MAXN / ISO_MAXR for heavy runs */
static int maxN=9,maxR=30,seedBase=0;

static void RandomNetwork(bool oneLeader){
    Empty();
    int n=RandInt(1,maxN),inputs=RandInt(1,3);
    if(oneLeader){ /* exactly one leader (input 0), placed at a random position */
        int lead=RandInt(0,n-1);
        for(int i=0;i<n;i++)AddEntity(i==lead?0:RandInt(1,inputs),(float)i,0.0f);
    }
    else for(int i=0;i<n;i++)AddEntity(RandInt(0,inputs-1),(float)i,0.0f);
    int R=RandInt(1,maxR);
    for(int r=0;r<R;r++){
        InsertRound(r,false);
        if(oneLeader) /* random spanning tree of two-way links: the network is connected in every round */
            for(int v=1;v<n;v++)AddDoubleInteraction(r,v,RandInt(0,v-1),RandInt(1,3));
        int links=RandInt(0,2*n);
        for(int k=0;k<links;k++){
            int a=RandInt(0,n-1),b=RandInt(0,n-1),m=RandInt(1,3);
            if(oneLeader || RandInt(0,2))AddDoubleInteraction(r,a,b,m);
            else AddInteraction(r,a,b,m);
        }
    }
    currentRound=0;
    ExecuteNetwork();
}

static bool LoadFile(const char *path){
    FILE *f=fopen(path,"r");
    if(!f)return false;
    Empty();
    char line[1024];
    int input,e1,e2,m,round=-1,n=0,r;
    float x,y;
    while(fgets(line,sizeof line,f)){
        if(sscanf(line,"entity (%d, %f, %f)",&input,&x,&y)==3){
            AddEntity(input<0?0:input,(float)n,0.0f); /* x holds the agent id */
            n++;
        }
        else if(sscanf(line,"round %d",&r)==1)InsertRound(++round,false);
        else if(sscanf(line,"inter (%d, %d, %d)",&e1,&e2,&m)==3){
            if(0<=round && 0<=e1 && e1<n && 0<=e2 && e2<n && m>0)AddInteraction(round,e1,e2,m);
        }
    }
    fclose(f);
    currentRound=network->rounds->tot?0:-1;
    ExecuteNetwork();
    return true;
}

int main(int argc,char **argv){
    int seeds=argc>1?atoi(argv[1]):500;
    if(getenv("ISO_MAXN"))maxN=atoi(getenv("ISO_MAXN"));
    if(getenv("ISO_MAXR"))maxR=atoi(getenv("ISO_MAXR"));
    if(getenv("ISO_SEED0"))seedBase=atoi(getenv("ISO_SEED0"));
    for(int k=2;k<argc;k++){
        for(int aware=0;aware<=1;aware++){
            outAware=aware;
            if(!LoadFile(argv[k])){ printf("cannot read %s\n",argv[k]); continue; }
            Report(argv[k]);
        }
    }
    for(int seed=1;seed<=seeds;seed++){
        rngState=(uint64_t)(seed+seedBase)*0x9e3779b97f4a7c15ULL;
        outAware=(seed%2)==0;
        RandomNetwork(false);
        char name[32];
        snprintf(name,sizeof name,"seed %d",seed);
        Report(name);
    }
    for(int seed=1;seed<=seeds;seed++){ /* networks that meet the algorithms' unique-leader assumption */
        rngState=(uint64_t)(seed+seedBase)*0xd1b54a32d192ed03ULL+1;
        outAware=(seed%2)==0;
        RandomNetwork(true);
        char name[32];
        snprintf(name,sizeof name,"lseed %d",seed);
        Report(name);
    }
    printf("problems %d\n",problems);
    return 0;
}

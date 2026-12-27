#include "netgen.h"
#include "rng.h"
#include <stdlib.h>

uint64_t rngState;

void EmptyNetwork(void){
    drawingEdge=draggingEntity=false;
    selectedEntity=selectedNodeI=selectedNodeJ=-1;
    selectedNode=NULL;
    DoneNetwork();
    network=malloc(sizeof(Network));
    network->entities=NewVector(8);
    network->rounds=NewVector(8);
}

void RandomNetwork(bool oneLeader,int maxN,int maxR,int fixedR){
    EmptyNetwork();
    int n=RandInt(1,maxN),inputs=RandInt(1,3);
    if(oneLeader){
        int lead=RandInt(0,n-1);
        for(int i=0;i<n;i++)AddEntity(i==lead?0:RandInt(1,inputs),(float)i,0.0f);
    }
    else for(int i=0;i<n;i++)AddEntity(RandInt(0,inputs-1),(float)i,0.0f);
    int R=fixedR>0?fixedR:RandInt(1,maxR);
    for(int r=0;r<R;r++){
        InsertRound(r,false);
        if(oneLeader)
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

bool LoadNetworkFile(const char *path){
    FILE *f=fopen(path,"r");
    if(!f)return false;
    EmptyNetwork();
    char line[1024];
    int input,e1,e2,m,round=-1,n=0,r;
    float x,y;
    while(fgets(line,sizeof line,f)){
        if(sscanf(line,"entity (%d, %f, %f)",&input,&x,&y)==3){ AddEntity(input<0?0:input,(float)n,0.0f); n++; }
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

Snapshot TakeSnapshot(void){
    Snapshot s={0};
    s.n=network->entities->tot; s.R=network->rounds->tot; s.aware=outAware;
    s.input=malloc(sizeof(int)*(s.n+1)); s.x=malloc(sizeof(float)*(s.n+1)); s.y=malloc(sizeof(float)*(s.n+1));
    for(int i=0;i<s.n;i++){ Entity *e=GetEntity(i); s.input[i]=e->input; s.x[i]=e->x; s.y[i]=e->y; }
    int tot=0;
    for(int r=0;r<s.R;r++)tot+=((Vector*)network->rounds->items[r])->tot;
    s.roundStart=malloc(sizeof(int)*(s.R+1));
    s.e1=malloc(sizeof(int)*(tot+1)); s.e2=malloc(sizeof(int)*(tot+1)); s.m=malloc(sizeof(int)*(tot+1));
    for(int r=0;r<s.R;r++){
        s.roundStart[r]=s.tot;
        Vector *v=network->rounds->items[r];
        for(int k=0;k<v->tot;k++){
            Interaction *it=v->items[k];
            s.e1[s.tot]=GetEntityIndex(it->e1); s.e2[s.tot]=GetEntityIndex(it->e2); s.m[s.tot]=it->multiplicity; s.tot++;
        }
    }
    s.roundStart[s.R]=s.tot;
    return s;
}

void RestoreSnapshot(const Snapshot *s){
    EmptyNetwork();
    outAware=s->aware;
    /* entities are added in the snapshot's order; it is leaders-first already, so the
       SortLeaders inside AddEntity does not move anything */
    for(int i=0;i<s->n;i++)AddEntity(s->input[i],s->x[i],s->y[i]);
    for(int i=0;i<s->n;i++)if(GetEntity(i)->x!=s->x[i]){ fprintf(stderr,"RestoreSnapshot: entity order changed\n"); exit(5); }
    for(int r=0;r<s->R;r++){
        InsertRound(r,false);
        for(int k=s->roundStart[r];k<s->roundStart[r+1];k++)AddInteraction(r,s->e1[k],s->e2[k],s->m[k]);
    }
    currentRound=s->R?0:-1;
    ExecuteNetwork();
}

void FreeSnapshot(Snapshot *s){
    free(s->input); free(s->x); free(s->y); free(s->roundStart); free(s->e1); free(s->e2); free(s->m);
}

int NextEntityId(void){
    int m=-1;
    for(int i=0;i<network->entities->tot;i++)if((int)GetEntity(i)->x>m)m=(int)GetEntity(i)->x;
    return m+1;
}

/* exactly one leader (input 0), and in every round the links are two-way (a->b with the same
   multiplicity as b->a) and connect all agents */
bool MeetsAssumptions(void){
    int n=network->entities->tot,leaders=0;
    for(int i=0;i<n;i++)if(GetEntity(i)->input==0)leaders++;
    if(leaders!=1)return false;
    int *comp=malloc(sizeof(int)*(n+1));
    bool ok=true;
    for(int r=0;r<network->rounds->tot && ok;r++){
        Vector *v=network->rounds->items[r];
        for(int i=0;i<n;i++)comp[i]=i;
        for(int k=0;k<v->tot && ok;k++){
            Interaction *it=v->items[k];
            int a=GetEntityIndex(it->e1),b=GetEntityIndex(it->e2);
            bool back=false;
            for(int q=0;q<v->tot;q++){ Interaction *jt=v->items[q]; if(jt->e1==it->e2 && jt->e2==it->e1 && jt->multiplicity==it->multiplicity)back=true; }
            if(!back){ ok=false; break; }
            while(comp[a]!=a)a=comp[a];
            while(comp[b]!=b)b=comp[b];
            comp[a]=b;
        }
        int root=-1;
        for(int i=0;i<n && ok;i++){ int c=i; while(comp[c]!=c)c=comp[c]; if(root==-1)root=c; else if(c!=root)ok=false; }
    }
    free(comp);
    return ok;
}

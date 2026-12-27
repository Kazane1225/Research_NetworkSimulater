/* Canonical labels: the label of a node is a hash of (label of its parent, input, outdegree,
   sorted multiset of (label of observed node, multiplicity)), exactly the data that defines an
   anonymity class, so it does not depend on where the node sits among its siblings. */
#include "canon.h"
#include <string.h>
#include <stdlib.h>

uint64_t H(uint64_t h,uint64_t v){
    for(int i=0;i<8;i++){ h^=(v>>(8*i))&0xff; h*=1099511628211ULL; }
    return h;
}
static int CmpInt(const void *a,const void *b){ return *(const int*)a-*(const int*)b; }
static int CmpU64(const void *a,const void *b){
    uint64_t x=*(const uint64_t*)a,y=*(const uint64_t*)b;
    return x<y?-1:x>y;
}

/* pointer -> label, open addressing; rebuilt by every LabelTree */
typedef struct{ HistoryTree *h; uint64_t label; }Lab;
static Lab *tab=NULL;
static size_t cap=0,used=0;
static size_t Slot(HistoryTree *h){ return (size_t)(((uintptr_t)h*0x9e3779b97f4a7c15ULL)>>7)&(cap-1); }
static void ClearLabels(size_t want){
    size_t c=1024; while(c<want*2)c*=2;
    if(c!=cap){ free(tab); tab=malloc(sizeof(Lab)*c); cap=c; }
    memset(tab,0,sizeof(Lab)*cap); used=0;
}
static void SetLabel(HistoryTree *h,uint64_t l){
    size_t s=Slot(h);
    while(tab[s].h && tab[s].h!=h)s=(s+1)&(cap-1);
    if(!tab[s].h)used++;
    tab[s]=(Lab){h,l};
}
uint64_t LabelOf(HistoryTree *h){
    size_t s=Slot(h);
    while(tab[s].h){ if(tab[s].h==h)return tab[s].label; s=(s+1)&(cap-1); }
    fprintf(stderr,"unlabelled node\n"); exit(3);
}

int canonProblems=0;

static int CountNodes(HistoryTree *root){
    int tot=0;
    Vector *level=NewVector(8); AddVector(level,root);
    while(level->tot){
        tot+=level->tot;
        Vector *next=NewVector(8);
        for(int i=0;i<level->tot;i++){ HistoryTree *p=level->items[i]; for(int k=0;k<p->children->tot;k++)AddVector(next,p->children->items[k]); }
        FreeVector(level); level=next;
    }
    FreeVector(level);
    return tot;
}

uint64_t LabelTree(HistoryTree *root){
    ClearLabels((size_t)CountNodes(root));
    SetLabel(root,0x1234567ULL);
    Vector *level=NewVector(8);
    AddVector(level,root);
    uint64_t tree=H0;
    int depth=0;
    while(level->tot){
        Vector *next=NewVector(8);
        for(int i=0;i<level->tot;i++){
            HistoryTree *p=level->items[i];
            for(int k=0;k<p->children->tot;k++)AddVector(next,p->children->items[k]);
        }
        int cnt=next->tot;
        uint64_t *ls=malloc(sizeof(uint64_t)*(cnt?cnt:1));
        for(int i=0;i<cnt;i++){
            HistoryTree *c=next->items[i];
            int m=c->observations->tot;
            uint64_t *obs=malloc(sizeof(uint64_t)*(m?m:1));
            for(int k=0;k<m;k++){
                Observation *o=c->observations->items[k];
                obs[k]=H(H(H0,LabelOf(o->history)),(uint64_t)o->multiplicity);
            }
            qsort(obs,m,sizeof(uint64_t),CmpU64);
            uint64_t l=H(H0,LabelOf(c->parent));
            l=H(l,(uint64_t)(c->input+1000));
            l=H(l,(uint64_t)(c->outdegree+1000));
            l=H(l,(uint64_t)m);
            for(int k=0;k<m;k++)l=H(l,obs[k]);
            free(obs);
            SetLabel(c,l);
            ls[i]=l;
        }
        qsort(ls,cnt,sizeof(uint64_t),CmpU64);
        for(int i=1;i<cnt;i++)if(ls[i]==ls[i-1]){ canonProblems++; printf("PROBLEM duplicate class at depth %d\n",depth); }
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

int EntityIndexById(int id){
    for(int i=0;i<network->entities->tot;i++)if((int)GetEntity(i)->x==id)return i;
    fprintf(stderr,"missing entity %d\n",id); exit(4);
}

uint64_t SortedDigest(uint64_t *rec,int tot){
    qsort(rec,tot,sizeof(uint64_t),CmpU64);
    uint64_t d=H(H0,(uint64_t)tot);
    for(int i=0;i<tot;i++)d=H(d,rec[i]);
    return d;
}

static int AuxTotal(void){ int tot=0; for(int i=0;i<aux->tot;i++)tot+=GetLevel(i)->tot; return tot; }

uint64_t VisibleDigest(bool withGuesses){
    uint64_t *rec=malloc(sizeof(uint64_t)*(AuxTotal()+1));
    int k=0;
    for(int i=0;i<aux->tot;i++)
        for(int j=0;j<GetLevel(i)->tot;j++){
            AuxData *d=GetAuxData(i,j);
            if(!d->visible)continue;
            uint64_t r=H(H0,LabelOf(d->h));
            if(withGuesses){ r=H(r,(uint64_t)(d->guess+7)); r=H(r,(uint64_t)d->counted); }
            rec[k++]=r;
        }
    uint64_t dg=SortedDigest(rec,k);
    free(rec);
    return dg;
}

void RunView(int entityIndex,int round,int algo){
    selectedEntity=entityIndex; selectedNodeI=selectedNodeJ=-1; selectedNode=NULL;
    currentRound=round; algorithm=algo; numSteps=-1;
    CountingAlgorithm();
}

int Report(FILE *out,const char *name,ReportOpts opt){
    int n=network->entities->tot,R=network->rounds->tot,checkLines=0;
    int leaders=0;
    for(int i=0;i<n;i++)if(GetEntity(i)->input==0)leaders++;
    fprintf(out,"%s n=%d R=%d outAware=%d leaders=%d\n",name,n,R,outAware,leaders);
    if(!finalHistory || !aux){ fprintf(out,"  no tree\n"); return 0; }
    fprintf(out,"  tree %016llx\n",(unsigned long long)LabelTree(finalHistory));
    /* agents in id order (ids need not be contiguous after deletions) */
    int *ids=malloc(sizeof(int)*(n+1));
    for(int i=0;i<n;i++)ids[i]=(int)GetEntity(i)->x;
    qsort(ids,n,sizeof(int),CmpInt);
    for(int q=0,id;q<n && (id=ids[q],1);q++)
        fprintf(out,"  leaf %d %016llx\n",id,(unsigned long long)LabelOf(GetEntity(EntityIndexById(id))->finalLeaf));
    if(opt.orderLines){
        uint64_t sib=H0,red=H0;
        for(int i=0;i<aux->tot;i++)
            for(int j=0;j<GetLevel(i)->tot;j++){
                AuxData *d=GetAuxData(i,j);
                sib=H(sib,LabelOf(d->h));
                for(int k=0;k<d->observations->tot;k++)red=H(red,LabelOf(GetAuxData(i-1,d->observations->items[k])->h));
            }
        fprintf(out,"  order siblings %016llx redEdges %016llx\n",(unsigned long long)sib,(unsigned long long)red);
    }
    int stride=opt.vistaStride>0?opt.vistaStride:1;
    for(int q=0;q<n;q++){
        int id=ids[q],idx=EntityIndexById(id);
        fprintf(out,"  vista %d",id);
        for(int r=0;r<R;r+=stride){
            RunView(idx,r,0);
            fprintf(out," %04llx",(unsigned long long)(VisibleDigest(false)&0xffff));
        }
        fprintf(out,"\n");
    }
    for(int a=1;a<=2;a++)
        for(int q=0;q<n;q++){
            int id=ids[q],idx=EntityIndexById(id);
            RunView(idx,R>0?R-1:-1,a);
            int root=GetAuxData(0,0)->guess;
            fprintf(out,"  algo%d %d %016llx root=%d\n",a,id,(unsigned long long)VisibleDigest(true),root);
            int wrongCounted=0,badGuess=0,k=0;
            uint64_t *rec=malloc(sizeof(uint64_t)*(AuxTotal()+1));
            for(int i=0;i<aux->tot;i++)
                for(int j=0;j<GetLevel(i)->tot;j++){
                    AuxData *d=GetAuxData(i,j);
                    if(!d->visible)continue;
                    if(d->counted && d->guess!=d->anonymity)wrongCounted++;
                    /* a guess is a positive count, or -1 for none; 0 only for an invisible-children sum */
                    if(d->guess<-1 || (d->guess==0 && i>0) )badGuess++;
                    if(d->counted)rec[k++]=H(H(H0,LabelOf(d->h)),(uint64_t)(d->guess+7));
                }
            fprintf(out,"  counted algo%d %d %016llx k=%d\n",a,id,(unsigned long long)SortedDigest(rec,k),k);
            free(rec);
            if(opt.checks){
                if(wrongCounted){ fprintf(out,"  wrongCounted algo%d %d %d\n",a,id,wrongCounted); checkLines++; }
                if(badGuess){ fprintf(out,"  badGuess algo%d %d %d\n",a,id,badGuess); checkLines++; }
                /* with one leader and connected two-way rounds, both algorithms have output n by round 3n */
                if(opt.checkConvergence && R>=3*n && root!=n){ fprintf(out,"  notConverged algo%d %d root=%d n=%d R=%d\n",a,id,root,n,R); checkLines++; }
            }
            if(opt.dumpName && !strcmp(opt.dumpName,name) && q==0)
                for(int i=0;i<aux->tot;i++){
                    fprintf(out,"    algo%d L%d:",a,i-1);
                    for(int j=0;j<GetLevel(i)->tot;j++){
                        AuxData *d=GetAuxData(i,j);
                        fprintf(out," [%04x in%d %s g%d a%d%s]",(unsigned)(LabelOf(d->h)&0xffff),d->h->input,d->visible?"v":"-",d->guess,d->anonymity,d->counted?" C":"");
                    }
                    fprintf(out,"\n");
                }
        }
    free(ids);
    algorithm=0;
    return checkLines;
}

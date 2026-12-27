/* Incremental-edit parity of Current (feature/improve_algorithm).

   Random edit sequences are applied through the same calls, in the same order, that
   src/events.c makes for each key or mouse action (the dispatch is mirrored below, function
   by function; keep it in step with events.c). Edits cover the middle of the history:
   insert/delete/clear rounds, add/remove one-way and two-way links in one round or all rounds,
   change inputs (of an agent or of the agents of a tree node), add/delete agents (one, or all
   agents of a tree node), toggle outdegree awareness, and selection changes in between
   (agent, tree node, Up/Down/Left/Right, Esc, Tab, Space) so that stale selection state is
   exercised as well.

     node edit_parity.js inc  SEEDS [big]   edits through the incremental paths
     node edit_parity.js full SEEDS [big]   the same edits, every rebuild replaced by ExecuteNetwork()
     node edit_parity.js inc|full SEEDS assume   one-leader networks and only edits that keep the
                                            algorithms' assumptions (two-way links, connected rounds)
   After every checked edit both print the canonical report of tests/lib/canon.c (tree, every
   agent's leaf, vistas, both algorithms for every agent): the two outputs must be identical.
   At the end of every sequence, inc also rebuilds the final network from scratch in a new
   Network (RestoreSnapshot) and prints RESTORE_DIFF if that report differs from the incremental one.
   "big" uses n up to 40 and R up to 100, checks every 4th edit and samples vistas. */

#include "main.h"
#include "canon.h"
#include "netgen.h"
#include "rng.h"
#include <string.h>

static bool fullMode=false;
static int nextId=0;
#define REBUILD(call) do{ if(fullMode)ExecuteNetwork(); else call; }while(0)

static void Recount(void){ numSteps=-1; CountingAlgorithm(); }

/* ── mirrors of events.c ───────────────────────────────────────────────────── */

static void UiDown(void){ /* IncrementCurrentRound */
    if(currentRound<network->rounds->tot-1){
        currentRound++;
        if(selectedNodeI!=-1)IncrementSelectedNodeI();
        Recount();
    }
}
static void UiUp(void){ /* DecrementCurrentRound */
    if(currentRound>=-1){
        currentRound--;
        if(selectedNodeI!=-1)DecrementSelectedNodeI();
    }
    else if(selectedNodeI>0)DecrementSelectedNodeI();
    Recount();
}
static void UiEsc(void){
    if(selectedEntity!=-1 || selectedNodeI!=-1){
        selectedEntity=-1; selectedNodeI=selectedNodeJ=-1; drawingEdge=false; Recount();
    }
}
static void UiLeftRight(bool right){
    int t1=selectedEntity,t2=selectedNodeI,t3=selectedNodeJ;
    if(selectedEntity>=0){
        selectedNodeI=currentRound+2;
        SelectNodeFromEntity(GetEntity(selectedEntity));
        selectedEntity=-1;
    }
    if(right?IncrementSelectedNodeJ():DecrementSelectedNodeJ())Recount();
    else{ selectedEntity=t1; selectedNodeI=t2; selectedNodeJ=t3; }
}
static void UiBackspace(void){
    if(currentRound>=0){
        Entity *en=FirstEntityCorrespondingToSelectedNode();
        DeleteInteractions(currentRound);
        if(currentRound==network->rounds->tot-1)REBUILD(ReExecuteLastRound());
        else REBUILD(ExecuteNetworkFromRound(currentRound));
        if(en)SelectNodeFromEntity(en);
        Recount();
    }
}
static void UiDelete(void){
    selectedNode=NULL;
    if(selectedEntity!=-1&&network->entities->tot>1){
        DeleteEntity(selectedEntity);
        selectedEntity=-1;
        drawingEdge=false;
        ExecuteNetwork();
    }
    if(selectedNodeI!=-1 && selectedNodeJ!=-1){
        bool changed=false;
        for(int i=network->entities->tot-1;i>=0&&network->entities->tot>1;i--){
            Entity *en=GetEntity(i);
            if(CorrespondsToSelectedNode(en)){ changed=true; DeleteEntity(i); }
        }
        if(changed){ selectedNodeI=selectedNodeJ=-1; ExecuteNetwork(); }
    }
}
static void UiPlus(void){
    if(currentRound>=-1){
        Entity *e=FirstEntityCorrespondingToSelectedNode();
        InsertRound(++currentRound,true);
        if(selectedNodeI!=-1)selectedNodeI++;
        if(currentRound==network->rounds->tot-1){ REBUILD(AppendLastRound()); if(e)SelectNodeFromEntity(e); }
        else{ REBUILD(ExecuteNetworkFromRound(currentRound)); if(e)SelectNodeFromEntity(e); }
        Recount();
    }
}
static void UiMinus(void){
    if(currentRound>=0){
        Entity *e=FirstEntityCorrespondingToSelectedNode();
        DeleteRound(currentRound);
        if(currentRound==network->rounds->tot){
            currentRound--;
            if(selectedNodeI!=-1)selectedNodeI--;
            REBUILD(RollBackLastRound());
            if(e)SelectNodeFromEntity(e);
        }
        else{ REBUILD(ExecuteNetworkFromRound(currentRound)); if(e)SelectNodeFromEntity(e); }
        Recount();
    }
}
static void UiDigit(int input){
    if(selectedEntity!=-1){
        if(currentRound<-1)return;
        Entity *en=GetEntity(selectedEntity);
        if(input!=en->input){ en->input=input; SortLeaders(); ExecuteNetwork(); Recount(); }
    }
    if(selectedNodeI!=-1 && selectedNodeJ!=-1){
        if(currentRound<-1)return;
        Entity *changed=NULL;
        for(int i=0;i<network->entities->tot;i++){
            Entity *en=GetEntity(i);
            if(CorrespondsToSelectedNode(en) && input!=en->input){ changed=en; en->input=input; }
        }
        if(changed){ SortLeaders(); ExecuteNetwork(); SelectNodeFromEntity(changed); Recount(); }
    }
}
static void UiTab(void){ algorithm++; if(algorithm>2)algorithm=0; Recount(); }
static void UiO(void){
    Entity *e=FirstEntityCorrespondingToSelectedNode();
    outAware=!outAware;
    ExecuteNetwork();
    if(e)SelectNodeFromEntity(e); else selectedNodeI=selectedNodeJ=-1;
    Recount();
}
static void UiSpace(void){ if(!algorithm || !selectedNode)return; numSteps++; CountingAlgorithm(); }
/* MouseReleased with drawingEdge: link from the selected agent to agent s */
static void UiLink(int s,int mult,bool allRounds,bool bothWays){
    if(selectedEntity==-1 || s==-1)return;
    if(currentRound<0)return;
    if(allRounds)
        for(int r=0;r<network->rounds->tot;r++){
            AddInteraction(r,selectedEntity,s,mult);
            if(bothWays && selectedEntity!=s)AddInteraction(r,s,selectedEntity,mult);
        }
    else{
        AddInteraction(currentRound,selectedEntity,s,mult);
        if(bothWays && selectedEntity!=s)AddInteraction(currentRound,s,selectedEntity,mult);
    }
    if(!allRounds && currentRound==network->rounds->tot-1)REBUILD(ReExecuteLastRound());
    else REBUILD(ExecuteNetworkFromRound(allRounds?0:currentRound));
    Recount();
}
/* MousePressed1 starts by clearing a tree-node selection */
static void UiLeftPanelPress(void){
    if(selectedNodeI!=-1 || selectedNodeJ!=-1){ selectedNodeI=selectedNodeJ=-1; Recount(); }
}
/* MousePressed1, right button on empty space */
static void UiAddAgent(void){
    UiLeftPanelPress();
    AddEntity(1,(float)nextId++,0.0f);
    selectedEntity=network->entities->tot-1;
    ExecuteNetwork();
    Recount();
}
static void UiSelectAgent(int s){ UiLeftPanelPress(); if(s!=selectedEntity){ selectedEntity=s; Recount(); } }
/* MousePressed2: click on a tree node */
static void UiClickNode(int si,int sj){
    if(selectedEntity!=-1){ selectedEntity=-1; Recount(); }
    if(si!=selectedNodeI || sj!=selectedNodeJ){
        selectedNodeI=si; selectedNodeJ=sj;
        Recount();
        if(selectedNodeI!=-1)currentRound=selectedNodeI-2;
    }
}

/* ── random edit sequences ─────────────────────────────────────────────────── */

static const char *RandomAction(void){
    int n=network->entities->tot,R=network->rounds->tot;
    int op=RandInt(0,99);
    if(op<14){ /* select something first, as a user would */
        int k=RandInt(0,2);
        if(k==0){ UiSelectAgent(RandInt(0,n-1)); return "selectAgent"; }
        if(k==1 && aux){ int si=RandInt(0,aux->tot-1); UiClickNode(si,RandInt(0,GetLevel(si)->tot-1)); return "clickNode"; }
        UiEsc(); return "esc";
    }
    if(op<20){ int k=RandInt(0,3); if(k==0)UiUp(); else if(k==1)UiDown(); else UiLeftRight(k==3); return "navigate"; }
    if(op<23){ UiTab(); return "tab"; }
    if(op<25){ UiSpace(); return "space"; }
    if(op<37){ UiPlus(); return "insertRound"; }
    if(op<47){ if(R>1 || RandInt(0,3)==0){ UiMinus(); return "deleteRound"; } UiPlus(); return "insertRound"; } /* sometimes down to R=0 */
    if(op<51){ UiBackspace(); return "clearRound"; }
    if(op<75){
        if(selectedEntity==-1)UiSelectAgent(RandInt(0,n-1));
        if(currentRound<0)UiDown();
        UiLink(RandInt(0,n-1),RandInt(0,3)?1:-1,RandInt(0,5)==0,RandInt(0,1));
        return "link";
    }
    if(op<83){ UiDigit(RandInt(0,3)); return "input"; }
    if(op<89){ if(n<45){ UiAddAgent(); return "addAgent"; } }
    if(op<95){ UiDelete(); return "delete"; }
    UiO(); return "outAware";
}

/* edits that keep the algorithms' assumptions (one leader, two-way connected rounds) */
static const char *AssumingAction(void){
    int n=network->entities->tot,R=network->rounds->tot;
    int op=RandInt(0,99);
    if(op<14){
        int k=RandInt(0,2);
        if(k==0){ UiSelectAgent(RandInt(0,n-1)); return "selectAgent"; }
        if(k==1 && aux){ int si=RandInt(0,aux->tot-1); UiClickNode(si,RandInt(0,GetLevel(si)->tot-1)); return "clickNode"; }
        UiEsc(); return "esc";
    }
    if(op<20){ int k=RandInt(0,3); if(k==0)UiUp(); else if(k==1)UiDown(); else UiLeftRight(k==3); return "navigate"; }
    if(op<24){ UiTab(); return "tab"; }
    if(op<38){ UiPlus(); return "insertRound"; }
    if(op<50){ if(R>1){ UiMinus(); return "deleteRound"; } UiPlus(); return "insertRound"; }
    if(op<78){
        UiSelectAgent(RandInt(0,n-1));
        if(currentRound<0)UiDown();
        UiLink(RandInt(0,n-1),1,RandInt(0,5)==0,true);
        return "link2";
    }
    if(op<86){ /* change the input of a non-leader */
        int i=RandInt(0,n-1);
        if(GetEntity(i)->input==0)return "noop";
        UiSelectAgent(i);
        UiDigit(RandInt(1,3));
        return "input";
    }
    if(op<92 && n<45){
        UiAddAgent();
        int a=selectedEntity,b=RandInt(0,n-1); /* connect it in every round */
        if(currentRound<0)UiDown();
        if(currentRound>=0){ UiSelectAgent(a); UiLink(b,1,true,true); }
        return "addAgent";
    }
    UiO(); return "outAware";
}

static char *ReportString(ReportOpts opt,const char *name){
    char *buf=NULL; size_t len=0;
    FILE *f=open_memstream(&buf,&len);
    int saveE=selectedEntity,saveI=selectedNodeI,saveJ=selectedNodeJ,saveR=currentRound,saveA=algorithm,saveS=numSteps;
    Report(f,name,opt);
    fclose(f);
    /* Report changes the selection; put the user's state back so edits continue from it */
    selectedEntity=saveE; selectedNodeI=saveI; selectedNodeJ=saveJ; currentRound=saveR; algorithm=saveA; numSteps=saveS;
    CountingAlgorithm();
    return buf;
}

/* the first words of the lines that differ between two reports, e.g. "algo2,counted" */
static const char *DiffKinds(const char *a,const char *b){
    static char kinds[256]; kinds[0]=0;
    while(*a && *b){
        const char *ea=strchr(a,'\n'),*eb=strchr(b,'\n');
        size_t la=ea?(size_t)(ea-a):strlen(a),lb=eb?(size_t)(eb-b):strlen(b);
        if(la!=lb || memcmp(a,b,la)){
            char w[32],w2[32]=""; sscanf(a,"%31s %31s",w,w2);
            if(!strcmp(w,"order")){ /* name which order differs */
                char sa[24]="",sb[24]=""; sscanf(a,"%*s %*s %23s",sa); sscanf(b,"%*s %*s %23s",sb);
                strcpy(w,strcmp(sa,sb)?"order-siblings":"order-redEdges");
            }
            if(!strstr(kinds,w) && strlen(kinds)+strlen(w)+2<sizeof kinds){ if(kinds[0])strcat(kinds,","); strcat(kinds,w); }
        }
        if(!ea || !eb)break;
        a=ea+1; b=eb+1;
    }
    if(*a || *b){ if(kinds[0])strcat(kinds,","); strcat(kinds,"length"); }
    return kinds;
}

int main(int argc,char **argv){
    if(argc<3){ fprintf(stderr,"usage: inc|full SEEDS [big]\n"); return 2; }
    fullMode=!strcmp(argv[1],"full");
    int seeds=atoi(argv[2]);
    bool big=argc>3 && !strcmp(argv[3],"big");
    bool assumeMode=argc>3 && !strcmp(argv[3],"assume"); /* one-leader networks, edits that keep the assumptions */
    int maxN=big?40:9,maxR=big?100:30,every=big?4:1;
    ReportOpts opt={false,big?9:1,true,NULL,true};
    long steps=0,checked=0,restoreDiffs=0;
    bool trace=getenv("EP_TRACE")!=NULL; /* EP_TRACE=1: print every action and the selection state to stderr */
    int only=getenv("EP_SEED")?atoi(getenv("EP_SEED")):0; /* EP_SEED=k: run seed k only */
    for(int seed=1;seed<=seeds;seed++){
        if(only && seed!=only)continue;
        SeedRng((uint64_t)seed*0x2545f4914f6cdd1dULL+(big?99:0));
        outAware=(seed%2)==0;
        RandomNetwork(assumeMode || RandInt(0,1),maxN,maxR,0);
        nextId=NextEntityId();
        selectedEntity=-1; selectedNodeI=selectedNodeJ=-1; currentRound=RandInt(-1,network->rounds->tot-1); algorithm=RandInt(0,2);
        Recount();
        int edits=RandInt(big?8:15,big?24:40);
        printf("seed %d n=%d R=%d\n",seed,network->entities->tot,network->rounds->tot);
        char *last=NULL;
        for(int k=0;k<edits;k++){
            if(trace)fprintf(stderr,"  before step %d: R=%d n=%d aux=%d currentRound=%d selEntity=%d selNode=(%d,%d)\n",k,network->rounds->tot,network->entities->tot,aux?aux->tot:-1,currentRound,selectedEntity,selectedNodeI,selectedNodeJ);
            const char *what=assumeMode?AssumingAction():RandomAction();
            if(trace)fprintf(stderr,"step %d %s\n",k,what);
            steps++;
            if(k%every && k!=edits-1)continue;
            char name[64]; snprintf(name,sizeof name,"step %d %s assume=%d",k,what,(int)MeetsAssumptions());
            opt.checkConvergence=MeetsAssumptions();
            free(last); last=ReportString(opt,name);
            fputs(last,stdout); checked++;
        }
        if(!fullMode && last){
            Snapshot s=TakeSnapshot();
            RestoreSnapshot(&s);
            FreeSnapshot(&s);
            const char *nl=strchr(last,'\n');
            char *fresh=ReportString(opt,"restored");
            const char *fl=strchr(fresh,'\n');
            if(strcmp(nl?nl:"",fl?fl:"")){ restoreDiffs++; printf("RESTORE_DIFF seed %d kinds %s\n",seed,DiffKinds(nl?nl:"",fl?fl:"")); }
            free(fresh);
        }
        free(last);
    }
    printf("steps %ld checked %ld restoreDiffs %ld problems %d\n",steps,checked,restoreDiffs,canonProblems);
    return 0;
}

/* Time one middle-round insert.

   Prev (no -DCURRENT) is the original simulator: the insert is followed by ExecuteNetwork,
   which replays every round into per-agent views and merges them.
   Current (-DCURRENT) is this branch: the same insert is followed by ExecuteNetworkFromRound,
   which keeps the prefix and replays the suffix.

   Build with -sNODERAWFS=1 so the network file path is a host path.
   node middle_compare.js FILE REPS
*/

#include "main.h"
#include <string.h>

static WindowData stubWindow;
WindowData *win1=&stubWindow;
float separator=0.5f;
bool quit=false;

void SetWindowContext(WindowData *win){ (void)win; }
void DisplayMessage(const char *format,...){ (void)format; }
void UndisplayMessage(void){}
void Exit(const char *m){ fprintf(stderr,"%s\n",m); exit(1); }

static int links;

static void LoadFile(const char *path){
    FILE *f=fopen(path,"r");
    if(!f)Exit("cannot open network file");
    InitNetwork(0,0);
    char line[1024];
    int round=-1;
    links=0;
    while(fgets(line,sizeof line,f)){
        int input,a,b,m,r;
        float x,y;
        if(sscanf(line,"entity (%d, %f, %f)",&input,&x,&y)==3){
            AddEntity(input,x,y);
            continue;
        }
        if(sscanf(line,"round %d",&r)==1){
            InsertRound(++round,false);
            continue;
        }
        if(sscanf(line,"inter (%d, %d, %d)",&a,&b,&m)==3){
            AddInteraction(round,a,b,m);
            links++;
        }
    }
    fclose(f);
    if(round<0)Exit("network has no rounds");
    ExecuteNetwork();
}

static double MiddleInsertMs(void){
    int R=network->rounds->tot;
    int mid=R/2;
    if(mid<1)mid=1;
    double t0=emscripten_get_now();
    InsertRound(mid,true);
#ifdef CURRENT
    ExecuteNetworkFromRound(mid);
#else
    ExecuteNetwork();
#endif
    double dt=emscripten_get_now()-t0;
    DeleteRound(mid);
#ifdef CURRENT
    ExecuteNetworkFromRound(mid);
#else
    ExecuteNetwork();
#endif
    return dt;
}

int main(int argc,char **argv){
    if(argc<3){
        fprintf(stderr,"usage: middle_compare.js FILE REPS\n");
        return 1;
    }
    int reps=atoi(argv[2]);
    if(reps<1)reps=1;
    outAware=false;
    LoadFile(argv[1]);
    int R=network->rounds->tot;
    int mid=R/2;
    if(mid<1)mid=1;
    (void)MiddleInsertMs();
    double sum=0,lo=1e300,hi=0;
    for(int i=0;i<reps;i++){
        double dt=MiddleInsertMs();
        sum+=dt;
        if(dt<lo)lo=dt;
        if(dt>hi)hi=dt;
    }
    const char *base=strrchr(argv[1],'/');
    base=base?base+1:argv[1];
    printf("%s agents=%d rounds=%d links=%d mid=%d reps=%d mean=%.2f min=%.2f max=%.2f\n",
           base,network->entities->tot,R,links,mid,reps,sum/reps,lo,hi);
    return 0;
}

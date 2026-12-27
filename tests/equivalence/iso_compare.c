/* Original vs Current: order-independent comparison of the history tree and the counting
   algorithms. Compiled once against Original's src/ and once against Current's src/ (see
   build.sh), run with the same arguments; every line it prints is independent of sibling order
   and entity order, so two builds with isomorphic trees print the same tree/leaf/vista lines.

   Batches (seeded, the same in both builds):
     files          each saved network given on the command line, with outAware 0 and 1
     seed k         random networks without restrictions (several or no leaders, one-way links,
                    disconnected rounds)
     lseed k        networks that meet the algorithms' assumptions: exactly one leader (input 0),
                    connected two-way links in every round
     cseed k        like lseed, with R in [3n, 4n], so both algorithms must have output n
   Per-build check lines (filtered out before the two outputs are lined up):
     wrongCounted   counted nodes whose value is not the true anonymity (never on lseed/cseed)
     badGuess       a visible node with guess 0 or below -1
     notConverged   lseed/cseed with R >= 3n whose root output is not n (stabilizing or terminating)
     boundMiss      cseed: an agent's output becomes n for good later than round 2n-2 (stabilizing)
                    or 3n-2 (terminating); boundWorst gives the latest such round per network
   Environment: ISO_MAXN / ISO_MAXR (default 9 / 30), ISO_SEED0 (seed offset),
   ISO_DUMP="lseed 205" prints every node of that network. */

#include "main.h"
#include "canon.h"
#include "netgen.h"
#include "rng.h"
#include <string.h>

/* cseed only: for every agent, the first round (1-based count of rounds) from which the root
   output is n at every later round; boundMiss when it is later than the stated bound
   (stabilizing 2n-2, terminating 3n-2; the page's algorithm banner and the thesis state these).
   Printed as check lines, so builds may differ in them without breaking the line-up. */
static void CheckBounds(void){
    int n=network->entities->tot,R=network->rounds->tot;
    if(n<2)return;
    for(int a=1;a<=2;a++){
        int limit=a==1?2*n-2:3*n-2,worst=0;
        for(int idx=0;idx<n;idx++){
            int first=R+1;
            for(int r=R-1;r>=0;r--){ RunView(idx,r,a); if(GetAuxData(0,0)->guess!=n)break; first=r+1; }
            if(first>worst)worst=first;
            if(first>limit)printf("  boundMiss algo%d %d first=%d limit=%d n=%d R=%d\n",a,(int)GetEntity(idx)->x,first,limit,n,R);
        }
        printf("  boundWorst algo%d %d limit=%d\n",a,worst,limit);
    }
    algorithm=0;
}

int main(int argc,char **argv){
    int seeds=argc>1?atoi(argv[1]):500;
    int maxN=getenv("ISO_MAXN")?atoi(getenv("ISO_MAXN")):9;
    int maxR=getenv("ISO_MAXR")?atoi(getenv("ISO_MAXR")):30;
    int seedBase=getenv("ISO_SEED0")?atoi(getenv("ISO_SEED0")):0;
    ReportOpts opt={false,1,true,getenv("ISO_DUMP"),false};
    for(int k=2;k<argc;k++)
        for(int aware=0;aware<=1;aware++){
            outAware=aware;
            if(!LoadNetworkFile(argv[k])){ printf("cannot read %s\n",argv[k]); continue; }
            Report(stdout,argv[k],opt);
        }
    char name[32];
    for(int seed=1;seed<=seeds;seed++){
        SeedRng((uint64_t)(seed+seedBase)*0x9e3779b97f4a7c15ULL);
        outAware=(seed%2)==0;
        RandomNetwork(false,maxN,maxR,0);
        snprintf(name,sizeof name,"seed %d",seed);
        Report(stdout,name,opt);
    }
    opt.checkConvergence=true;
    for(int seed=1;seed<=seeds;seed++){
        SeedRng((uint64_t)(seed+seedBase)*0xd1b54a32d192ed03ULL+1);
        outAware=(seed%2)==0;
        RandomNetwork(true,maxN,maxR,0);
        snprintf(name,sizeof name,"lseed %d",seed);
        Report(stdout,name,opt);
    }
    /* convergence batch: a quarter as many, R in [3n,4n] */
    for(int seed=1;seed<=(seeds+3)/4;seed++){
        SeedRng((uint64_t)(seed+seedBase)*0xa0761d6478bd642fULL+7);
        outAware=(seed%2)==0;
        int n=RandInt(1,maxN);
        SeedRng((uint64_t)(seed+seedBase)*0xe7037ed1a0b428dbULL+3);
        /* RandomNetwork draws its own n in [1,n], so R >= 3n holds for it too */
        RandomNetwork(true,n,0,3*n+RandInt(0,n));
        snprintf(name,sizeof name,"cseed %d",seed);
        Report(stdout,name,opt);
        CheckBounds();
    }
    printf("problems %d\n",canonProblems);
    return 0;
}

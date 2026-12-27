/* Deterministic PCG-style generator shared by the C suites: the same seed gives the same
   network in every build, so outputs of two builds can be compared line by line. */
#ifndef TEST_RNG_H
#define TEST_RNG_H
#include <stdint.h>
extern uint64_t rngState;
static inline uint32_t Rand(void){
    rngState=rngState*6364136223846793005ULL+1442695040888963407ULL;
    return (uint32_t)(rngState>>33);
}
static inline int RandInt(int lo,int hi){ return lo+(int)(Rand()%(uint32_t)(hi-lo+1)); }
static inline void SeedRng(uint64_t s){ rngState=s; }
#endif

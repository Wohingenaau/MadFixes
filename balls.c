#include <intrin.h>
#define __atomic_exchange_n(p,v,order) _InterlockedExchange((volatile long *)(p),(v))
#define InitializeASI InitBalls
#include "fix.c"
#pragma comment(lib,"advapi32.lib")

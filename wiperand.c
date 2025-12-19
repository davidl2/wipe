/* wiperand.c -- ranadom-number routines for the wiper 
 * (C) 1998 David Lee Lambert to the extent that this file is his own work
 * see the file COPYING for details */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "wiperand.h"

static init_done = 0;

#ifdef LINUX
static FILE * urf;
#endif

unsigned wipe_rand(void)
{
#ifdef LINUX
   return(getw(urf));
#else
   return(rand());
#endif
}

int wipe_rand_init(void)
{
#ifdef LINUX
   urf = fopen("/dev/urandom", "r");
   if (!urf) return -1;
#else
   srand(time(NULL));
#endif
   return 0;
}

unsigned dieroll(int max)
{
#ifdef LINUX
   return wipe_rand() % max;
#else
   return( ((float) max) * (wipe_rand()) / (RAND_MAX+1.0));
#endif
}






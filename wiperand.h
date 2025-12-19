#ifndef ___WIPERAND_H
#define ___WIPERAND_H

#ifdef _cplusplus
extern "C" {
#endif

unsigned wipe_rand(void);
int wipe_rand_init(void);
unsigned dieroll(int);

#ifdef _cplusplus
	   }
#endif

#endif /* ___WIPERAND_H */


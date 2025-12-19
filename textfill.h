#ifndef __TEXTFILL_H
#define __TEXTFILL_H

#include <stdlib.h>

#ifdef __cplusplus
extern "C" {
#endif

void textfill_init(long seed);
int textfill_fill(char * buf, size_t buflen);

/* these functions allocate a dynamic buffer,  which must be free()d */
char * get_verb(void);
char * get_noun(void);
char * get_adjective(void);
char * get_adverb(void);
char * get_beverb(void);
char * get_sentence(void);

/* external identifiers from words.c */

extern const char * verb_list[];
extern int verb_count;
extern const char * noun_list[];
extern int noun_count;
extern const char * adaj_list[];
extern int adaj_count;


#ifdef __cplusplus
	   }
#endif


#endif /* __TEXTFILL_H */


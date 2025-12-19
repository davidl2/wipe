/* textfill.c -- random text generation routines (C) David Lee Lambert */

/*
   see the file COPYING for info on the license.  If 
   you can't find it (if all you have is this file,  by
   itself),  please treat it as public-domain.
*/

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

#include "textfill.h"
#include "wiperand.h"

char *beverbs[16] = {
   "is", "isn't",
   "was", "wasn't",
   "will be", "won't be",
   "has been", "hasn't been",
   "had been", "hadn't been",
   "will have been",  "won't have been",
   "might be", "might not be",
   "seems to be", "seems not to be"
};
int beverbs_count = 16; 

/* word-getting functions */

char * get_verb(void)
{
   int n;
   n = dieroll(verb_count);
   return strdup(verb_list[n]);
}

char * get_noun(void)
{
   int n;
   n = dieroll(noun_count);
   return strdup(noun_list[n]);
}

char * get_adjective(void)
{
   int n;
   n = dieroll(adaj_count);
   return strdup(noun_list[n]);
}

char * get_adverb(void)
{
   int n;
   size_t l;
   char *s;
   n = dieroll(adaj_count);
   l = strlen(adaj_list[n]);
   s = malloc(l + 3);
   if (!s) return NULL;
   strcpy(s, adaj_list[n]);
   strcat(s, "ly");
   return s;
}

char * get_beverb(void)
{
   int n;
   n = dieroll(beverbs_count);
   return strdup(beverbs[n]);
}

/* sentence contruction */

char * get_sentence(void)
{
   char * words[4] = {0,0,0,0};
   int i, buflen, plural;
   char * buf;

   switch (dieroll(3)) {
   case 0:
      words[0] = get_noun();
      words[1] = get_beverb();
      words[2] = get_noun();
      words[3] = get_adverb();
	 
      buflen = 0;
      for (i=0;i<4;i++) buflen += strlen(words[i]);
      buflen += 10;

      buf = malloc(buflen);
      if (!buf) return buf;

      sprintf(buf, "%s %s %s %s%c  ", 
	      words[0], words[1], words[2], words[3],
	      "....!"[dieroll(5)]);
      break;
   case 1:
      words[0] = get_noun();
      words[1] = get_verb();
      words[2] = get_noun();
      words[3] = get_adverb();

      buflen = 0;
      for (i=0;i<4;i++) buflen += strlen(words[i]);
      buflen += 10;

      buf = malloc(buflen);
      if (!buf) return buf;

      plural = dieroll(2);
      sprintf(buf, "%s%s %s%s %s %s%c  ",
	      words[0], plural ? "s" : "", words[1], plural ? "" : "s",
	      words[2], words[3], "....!"[dieroll(5)]);
      break;
   case 2:
      words[0] = get_noun();
      words[1] = get_beverb();
      words[2] = get_adjective();

      buflen = 0;
      for (i=0;i<3;i++) buflen += strlen(words[i]);
      buflen += 10;
      
      buf = malloc(buflen);
      if (!buf) return buf;

      sprintf(buf, "%s %s %s.  ", words[0], words[1], words[2]);
      break;
   }

   for (i=0;i<4;i++) if (words[i]) free(words[i]);
   buf[0] = toupper(buf[0]);

   return buf;
}

/* now the actual 'textfill' code */

#define MAXCOL 72

int textfill_fill(char * buf, size_t buflen)
{
   int column;
   int bpos = 0;
   
   enum { normal, CRnext, LFnext } state = normal;

   char * sent;
   int spos;

   sent = get_sentence();
   if (!sent) return -1;

   spos = dieroll(strlen(sent));
   column = dieroll(MAXCOL);

   while (bpos < buflen) {
      if (state == CRnext) {
	 state = LFnext;
	 buf[bpos++] = '\r';
	 continue;
      } else if (state == LFnext) {
	 state = normal;
	 column = 0;
	 buf[bpos++] = '\n';
	 continue;
      } else if (sent[spos] == '\0') {
	 free(sent);
	 sent = get_sentence();
	 if (!sent) return -1;
	 spos = 0;
	 if (!(dieroll(5))) {
	    state = CRnext; 
	 }  
	 continue;
      } else if (sent[spos] == ' ' && column > MAXCOL) {
	 while (sent[spos] == ' ') spos++;
	 /* note:  we're passed only spaces in this string. */
	 state = CRnext;
	 continue;
      } else {
	 buf[bpos++] = sent[spos++];
	 column++;
	 continue;
      }
   }
   
   if (sent) free(sent);

   return 0;
}





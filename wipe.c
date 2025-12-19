/*  wipe for Linux and DOS -- Copr. 1998 David Lee Lambert -- GPL */

/* **************** Revision History ****************

   wiper v??   .cpp hack, DOS only,  done in 1995
   wipe  v0.1    alpha release, Linux, Aug 1998

   ************************************************* */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include <time.h>

#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>

#include "helptext.h"

#define DEBUG 1

#ifdef LINUX
#define have_strfry
#define have_memfrob
#endif

struct fnamelist {
   struct fnamelist * next;
   char * name;
};

struct opt {
   unsigned short b_pattern;
   unsigned short B_pattern;
   int binpasses :5 ;
   int randgen   :1 ;
   int randcat   :1 ;
   int prompt    :1 ;
   int opterr    :1 ;
   int showhelp  :1 ;
   int getkey    :1 ;
   int unlink_after : 1;
   enum { tex, c, norm } textmode;
   struct fnamelist * fnamelist;
} opt;

#define PAD_SIZE 11

struct rstate {
   int userseed;
   char pad[PAD_SIZE];
   char end[1];
} rstate;   
   

typedef int FHANDLE;

int wipe(FILE *);
int parse_opt(int, char *[]);
int user_read_yn(char *);
char * user_read_string();
int user_read_seed();
void report(int cmd, long now, long end); /* 0 = begin 
	 			             1 = partial
				             2 = done */


int main(int argc, char *argv[])
{
   FILE *file;
   struct fnamelist * fn;

   opt.fnamelist = NULL;
   opt.binpasses = 2;
   opt.b_pattern = 0xA55A;
   opt.B_pattern = 0x5AA5;
   /* all other variables shoud be 0 (static allocation) */

   parse_opt(argc, argv);

   if (opt.opterr) {
      fprintf(stderr, "Invalid arguments (%s -h for help)\n", 
	      (argv[0] && argv[0][0]) ? argv[0] : "wipe");
      return 1;
   }
   if (opt.showhelp) {
      int l;
      for (l = 0; HelpText[l]; l++) printf("%s", HelpText[l]);
      return 0;
   }
   if (opt.getkey) {
      rstate.userseed = user_read_seed();
   }
   if (!opt.fnamelist) {
      opt.fnamelist = malloc(sizeof(*opt.fnamelist));
      printf("Enter filename: ");
      opt.fnamelist->name = user_read_string(*opt.fnamelist);
      opt.fnamelist->next = NULL;
      if (!opt.fnamelist->name) return 2;
   }
   for (fn = opt.fnamelist; fn; fn = fn->next) {
      int n;
      if (strcmp(fn->name, "-") == 0) {
	 file = stdout;
      } else {
	 file = fopen(fn->name, "r+");
      }
      if (!file && fn->name) {
	 perror(fn->name);
	 return 3;
      }
      if (opt.prompt) {
	 char sbuf[50];
	 sprintf("Wipe '%40s'?", fn->name);
	 if (user_read_yn(sbuf)) n = wipe(file);
	 if (n) return n;
      } else {
	 printf("'%s':\n", fn->name);
	 n = wipe(file);
	 if (n) return n;
      }
#ifdef have_strfry
      strfry(fn->name);
#endif
      fclose(file);
   }
   memfrob(&opt, sizeof(opt));
   return 0;
}

#define PAGE_SIZE 1000

int wipe(FILE * f)
{
   int i;
   unsigned int word;
   long fsizew, pos, fsize;
   

   /* find file size */
   rewind(f);
   fseek(f, 0L, SEEK_END);
   fsize = ftell(f);
   fsizew = fsize / sizeof(int);
   rewind(f);

   /* pass 1 */
   if (opt.binpasses > 0) {
      word = 0;
      for (i = 0; i < (sizeof(int) / sizeof(short)); i++) {
	 word |= opt.b_pattern << (16 * i);
      }
      report(0, 1, fsize);
      for (pos = 0; pos <= fsizew; pos++) {
	 putw(word, f);
	 if (!pos%100) report(1, pos, fsizew);
      }
      fflush(f);
      if (ferror(f)) {
	 perror("pass 1");
	 return (11);
      }
      sync();
      report(2, 0, 0);
      rewind(f);
   }
   /* pass 2 */
   if (opt.binpasses > 1) {
      word = 0;
      for (i = 0; i < (sizeof(int) / sizeof(short)); i++) {
	 word |= opt.B_pattern << (16 * i);
      }
      report(0, 2, fsize);
      for (pos = 0; pos <= fsizew; pos++) {
	 putw(word, f);
	 if (!pos%100) report(1, pos, fsizew);
      }
      if (ferror(f)) {
	 perror("pass 2");
	 return (12);
      }
      fflush(f);
      sync();
      report(2, 0, 0);
      rewind(f);
   }
   /* random data,  internally generated */
   if (opt.randgen) {
      time((time_t *) rstate.pad);
      *((int *) rstate.pad) ^= rstate.userseed;
      srand(*(int *) rstate.pad);
      report(0, 3, fsize);
      for (pos = 0; pos <= fsizew; pos++) {
	 putw(rand(), f);
	 if (!pos%100) report(1, pos, fsizew);
      }
      if (ferror(f)) {
	 perror("rand_gen");
	 return (13);
      }
      fflush(f);
      sync();
      report(2, 0, 0);
      rewind(f);
   }
   /* cat /dev/urandom */
   if (opt.randcat) {
      FILE *urf;
      report(0, 4, fsize);
      urf = fopen("/dev/urandom", "r");
      if (!urf) {
	 perror("/dev/urandom");
	 return 19;
      }
      for (pos = 0; pos <= fsizew; pos++) {
	 putw(getw(urf), f);
	 if (!pos%100) report(1, pos, fsizew);
      }
      if (ferror(f)) {
	 perror("rand_cat");
	 return (12);
      }
      fflush(f);
      sync();
      report(2, 0, 0);
      rewind(f);      
   }
   return 0;
}
   
/* *** report() ***

This function provides a status indicator,  a percentage.

***************** */

void report(int cmd, long now, long end)  /* 0 = begin 
	 			             1 = partial
		 		             2 = done */
{
   static int last_percent;
   int percent;
   char *passes[] = { "0", "pass 1", "pass 2", "rand_gen", "rand_cat" }; 
   switch (cmd) {
   case 0:
      printf("%6ld bytes[%s]: ", end, passes[now]);
      last_percent = 0; now = 0; end = 0;
      printf("%02d%%", 0);
      break;
   case 1:
      percent = (100 * now) / end;
      printf("\b\b\b");
      while (last_percent < percent) {
	 printf(".");
	 last_percent += 2; /* 50 dots == 100 % */
      }
      printf("%02d%%", percent);
      break;
   case 2:
      printf("\b\b\b");
      percent = 100;
      while (last_percent < percent) {
	 printf(".");
	 last_percent += 2; /* see above */
      }
      printf("done\n");
      break;
   }
   fflush(stdout);
   return;
}
      
/* ***
****** user input functions */

int user_read_yn(char * prompt) {
   char buf[10];
   do {
      printf("%s [Y/N]?", prompt);
      fgets(buf, sizeof(buf), stdin);
   } while (buf[0] != 'y' && buf[0] != 'n');
   if (buf[0] == 'y') return 1;
   return 0;
}
      
char * user_read_string()
{
   char * s = NULL;
   int slen;

   if ((s = malloc(slen = 10)) == NULL) return NULL;
   s[0] = '\0';
   if (fgets(s, slen, stdin) == NULL) return NULL;
   while (!strchr(s, '\n')) {
      if ((s = realloc(s, slen += 15)) == NULL) return NULL;  
      if (fgets(s, slen, stdin) == NULL) break;
   };
   return s;
}

int user_read_seed()
{
   char * seeds;
   int seedi;
   printf("Enter a seed: ");
   
   seeds = user_read_string();
   sscanf(seeds, "0x%x", &seedi) || sscanf(seeds, "%d", &seedi);
   
   free (seeds);

   return seedi;
}


/* ****************************************************************
                      Option Parser
**************************************************************** */

int parse_opt(int argc, char *argv[])
{
   int real_argnum, i, j;
   struct fnamelist * fn;
   char * this_arg;
   char c;

   real_argnum = argc - 1;
   
   for (i = 0; i < real_argnum; i++) {
      this_arg = argv[i+1];
      
      if (!this_arg[0]) continue;
      if (this_arg[0] == '-' /* && ! (strcmp(this_arg, "-") == 0) */) {
	 for (j = 1; this_arg[j]; j++) {
	    c = this_arg[j];
	    if (0) {
	    } else if (c == 'b') {
	       opt.b_pattern = strtol(argv[(i++)+1], NULL, 0);
	    } else if (c == 'B') {
	       opt.B_pattern = strtol(argv[(i++)+1], NULL, 0);
	    } else if (c == 'd') {
	       opt.unlink_after = 1;
	    } else if (c == '?' || c == 'h') {
	       opt.showhelp = 1;
	    } else if (isdigit(c)) {
	       opt.binpasses = c - '0';
	    } else if (c == 'r') {
	       opt.randgen = 1;
	       opt.binpasses = 0;
	    } else if (c == 'R') {
	       opt.randcat = 1;
	       opt.binpasses = 0;
	    } else if (c == 'i') {
	       opt.prompt = 1;
	    } else {
	       opt.opterr = 1;
	    }
	 }
      } else {
	 if (opt.fnamelist == NULL) {
	    opt.fnamelist = malloc(sizeof(*opt.fnamelist));
	    fn = opt.fnamelist;
	    if (fn == NULL) return 99;
	 } else {
	    fn->next = malloc(sizeof(*opt.fnamelist));
	    fn = fn->next;
	    if (fn == NULL) return 99;
	 }
	 fn->next = NULL;
	 fn->name = strdup(this_arg);
      }
#ifdef have_strfry
      strfry(this_arg);
#endif
   }
   return 0;
}





/*  wipe for Linux and DOS -- Copr. 1998 David Lee Lambert -- v 0.42 */

/* **************** Revision History ****************

   David Lee Lambert --

   wiper v??   .cpp hack, DOS only,  done in 1995
   wipe  v0.2    internal version, Linux;          30 Jul 1998
   wipe  v0.3   minimalist, crossplatform version  31 Jul 1998
   wipe  v0.33  first release
   wipe  v0.34  fixed reporting (silly precedence mistake)
   wipe  v0.40   (3rd release)
   - added cluster-size and final-size options
   - added long options
   - added text-filling
   - random number routines in a seperate object file
   - possibly some minor bugfixes

   wipe  v0.41  fixed bug: wrong DOS interrupt call
   - thanks to zomboy <new.address@not.for.publication> for this fix
   - also added autodetect of linux environment
   - also fixed long-option parsing:  works with '--option=value'
   - changed reporting to avoid stdout

   wipe v0.42
   - tidied up the 0.41 stuff
   - this is still fundamentally a kludge in many ways,  but I don't
     know how to improve it.  Please help!

   wipe 0.60
   - new development, Aug 2001

   * See   ftp://ftp.sunet.se/pub/unix/security/secure_del.html
   * for more info on file-deletion and ram-erasure.
   * Current public-release site is http://web.egr.msu.edu/~lamber45/filez/

   see the file COPYING for info on the license.  If 
   you can't find it (if all you have is this file,  by
   itself),  please treat it as public-domain.

   ************************************************* */

char version[] = "v0.60";

#ifdef linux
#define LINUX 1
#define POSIX 1
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include <time.h>

#ifdef POSIX
#include <unistd.h>
#include <utime.h>
#endif

#ifdef DOS
#include <dos.h>
#include <io.h>
#endif

#include <io.h>

#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>

typedef int FHANDLE;

/* *** global variables *** */

struct opt {
   unsigned short pattern;
   unsigned randfill : 1;
   unsigned textfill : 1;
   unsigned cluster_align : 1;
   unsigned set_length : 1;
   unsigned delete : 1;
   unsigned single_pass : 1;
   unsigned no_limit : 1;

   long end_length;
} opt = {
   0xA55A,
   0,
   0,
   0,
   0,
   0,
   0,
   0,

   0
};

#ifdef DOS
int old_dos_verify_flag = 0;
#endif

/* function prototypes */

#include "textfill.h"
#include "wiperand.h"

int wipe(FHANDLE, char *);
void report(int cmd, long now, long end);

/* ------------------------------------------------------------
   function: main()
   purpose:  parse arguments; ask user for more input; set things up
   ------------------------------------------------------------ */
int main(int argc, const char *argv[])
{
   FHANDLE file;

   char **fnames = NULL;
   int fnamenum = 0;
   
   int i, ni, j, opt_err_flag = 0, help_wanted = 0;
   char *s;

   int wrv; /* wipe return value */

   /* -- parse options -- */
   for (i = 1, ni = 1; i < argc; i = ni) {
      ni = i + 1;
      if (argv[i][0] == '-' && argv[i][1] == '-') {
	 /* long option */
	 if (/* off for debugging? */ 0) {
	 } else if (strcmp(argv[i] +2, "help") == 0) {
	    help_wanted = 1;
	 } else if (strcmp(argv[i] +2, "random") == 0) {
	    opt.randfill = 1;
	 } else if (strcmp(argv[i] +2, "text") == 0) {
	    opt.textfill = 1;
	 } else if (strcmp(argv[i] +2, "pattern") == 0) {
	    if (*(s = strchr(argv[i] +2, '='))) {
	       opt.pattern = strtol(++s, NULL, 0);
	    } else { 
	       opt.pattern = strtol(argv[ni++], NULL, 0);
	    }
	 } else if (strcmp(argv[i] +2, "length") == 0) {
	    if (*(s = strchr(argv[i] +2, '='))) {
	       opt.end_length = strtol(++s, NULL, 0); 
	    } else {  
	       opt.end_length = strtol(argv[ni++], NULL, 0);
	    }
	    opt.set_length = 1;
	 } /* long boolean options: */ 
	 else if (strcmp(argv[i] +2, "cluster-align") == 0) {
	    opt.cluster_align = 1;
	 } else if (strcmp(argv[i] +2, "delete") == 0) {
	    opt.delete = 1;
	 } else if (strcmp(argv[i] +2, "single-pass") == 0) {
	    opt.single_pass = 1;
	 } else if (strcmp(argv[i] +2, "no-limit") == 0) {
	    opt.no_limit = 1;
	 } else {
	    opt_err_flag = 1;
	 }		    
      } else if (argv[i][0] == '-' && argv[i][1]) { /* short options: */
	 for (j = 1; argv[i][j]; j++) {
	    switch (argv[i][j]) {
	    case 'p':
	       opt.pattern = strtol(argv[ni++], NULL, 0);
	       break;
	    case 'l':
	       opt.end_length = strtol(argv[ni++], NULL, 0);
	       opt.set_length = 1;
	       break;
	    case 'r':
	       opt.randfill = 1;
	       break;
	    case 't':
	       opt.textfill = 1;
	       break;
	    case 'c':
	       opt.cluster_align = 1;
	       break;
	    case 'd':
	       opt.delete = 1;
	       break;
	    case '1':
	       opt.single_pass = 1;
	       break;
	    case 'h':
	    case '?':
	       help_wanted = 1;
	       break;
	    default:
	       opt_err_flag = 1;
	       break;
	    }
	 }
      } else {
	 if (!fnames) {
	    fnames = malloc(sizeof(*fnames));
	    fnamenum = 1;
	 } else fnames = realloc(fnames, sizeof(*fnames) * ++fnamenum);
	 fnames[fnamenum-1] = strdup(argv[i]);
	 if (fnames[fnamenum-1] == NULL) {
	    perror("?? malloc problem ??");
	    return 99;
	 }
      }
   }
   /* done parsing options */

   /* sanity check on options */
   if (opt.single_pass && opt.randfill && opt.textfill) opt_err_flag = 1;

   /* if an error,  print help message and die */
   if (opt_err_flag || fnamenum == 0) {
      fprintf(
	 help_wanted ? stdout : stderr,
	 "%s %s -- wipes files -- (C) DLL\n\n%s\n\n%s", "wipe", version,
	 "Wipe will completely erase the contents of a file with\n"
	 "a 16-bit data pattern,  first using its inverse.  This\n"
	 "is the first step of DoD standard erasure procedure.\n"
	 "Under POSIX-compliant systems,  wipe can finish the\n"
	 "job by XORing /dev/urandom with the file in a third\n"
	 "step,  and call fsync() to make sure that stuff is\n"
	 "indeed written out to disk.  The options:",
	 "  file [file...]     files to wipe\n"
	 "  -p pattern         number, such as 0xBEEF (def. 0xA55A)\n"
	 "  -r                 fill with random data\n"
	 "  -t                 fill with random text\n"
	 "  -c                 align to cluster boundary\n"
	 "  -l length          make file this length afterward\n"
	 "  -d                 trunctuate, rename and delete file after wiping\n"
	 "  -1                 do only one pass at this time (as specified)\n"
	 "\n"
	 "The following long options also work:\n"
	 "--help --random --text --pattern --cluster-align\n"
	 "--length --delete --single-pass --no-limit\n"
	 );
      return (help_wanted ? 0 : 1);
   }

   /* init random number generator */
   wipe_rand_init();

#ifdef DOS
   /* set the verify flag,  to ensure that we actually write to disk */
   old_dos_verify_flag = getverify();
   setverify(1);
#endif

   /* iterate over the files */	    
   for (i = 0; i<fnamenum; i++) {
      if (strcmp(fnames[i], "-") == 0) {
	 file = dup(1); /* stdout */
	 opt.no_limit = 1;
	 opt.single_pass = 1;
      } else file = open(fnames[i], O_RDWR);
      if (file == -1) {
	 char sbuf[50];
	 sprintf(sbuf, "opening '%.36s'%s", fnames[i], 
		 (strlen(fnames[i]) > 36) ? "~" : "");
	 perror(sbuf);
	 return 2;
      }
      fprintf(stderr, "%s:\n", fnames[i]);

      wrv = wipe(file, fnames[i]);
      if (wrv) return (10 + wrv);
   }

#ifdef DOS
   setverify(old_dos_verify_flag);
#endif

   /* I suppose I should free the memory strdup() and malloc() created,
      but I'm lazy,  and the library should take care of that -- right? */
      
   return 0;
}


/* ------------------------------------------------------------
   function: wipe()
   purpose:  overwrite the file with gasrbage-data
   ------------------------------------------------------------ */
int wipe(FHANDLE fh, char * fname)
{
   int i;
   int word;
   long fsizew, pos, fsize;
   long cluster_size = 0;
   FILE * f;

   /* get the underlying cluster size */
   if (opt.cluster_align) {
#ifdef DOS
      union REGS regs;
      char drive;

      if (fname[1] == ':') {
	 drive = toupper(fname[0]) - 'A' + 1;
      } else drive = 0;

      regs.h.ah = 0x36;
      regs.h.dl = drive;

      intdos(&regs, &regs);
      
      cluster_size = regs.x.cx * regs.x.ax;
#endif
#ifdef POSIX
      struct stat statbuf;

      if (fstat(fh, &statbuf) == -1) {
	 perror("wipe:wipe(),fstat()");
	 return 9;
      }
      fprintf(stderr, "Cluster size is %ld bytes\n", 
	      (long) statbuf.st_blksize);
      cluster_size = statbuf.st_blksize;
#endif
#ifndef POSIX 
# ifndef DOS 
      fprintf(stderr, 
	      "Warning: cannot get cluster size, assuming 1k blocks\n");
      cluster_size = 1024;
# endif
#endif /* ! (DOS || POSIX) */     
   }
   
   /* open the file for stdio */
   f = fdopen(fh, "r+");
   if (!f) {
      perror("Warning, could not fdopen fh for reading");
      f = fdopen(fh, "a");
      if (!f) {
	 perror("Warning, could not fdopen fh for writing either");
	 return(1);
      }
      rewind(f);
      if (ferror(f)) {
	 perror("internal error in wipe(),rewind()");
      }
   }
   if (opt.cluster_align) setvbuf(f, NULL, _IOFBF, cluster_size);

   /* find file size */
   fseek(f, 0L, SEEK_END);
   if (ferror(f)) {
      perror("internal error in wipe(),fseek(f,0,SEEK_END)");
   }
   fsize = ftell(f);
   if (ferror(f) || fsize == 0) {
#ifdef POSIX
      struct stat statbuf;
      
      if (fstat(fh, &statbuf) == -1) {
	 perror("wipe:wipe(), 2nd fstat()");
	 return 9;
      }
      fsize = statbuf.st_size;
      if (fsize == 0) {
	 fsize = statbuf.st_blocks * statbuf.st_blksize;
      }
      fprintf(stderr, "File/device size is %ld bytes\n",
	      (long) fsize);
#else
      perror("wipe:wipe()");
      fprintf(stderr, "Unable to get device size on this system");
#endif
   }

   /* make size calculations */

   if (opt.set_length && opt.end_length > fsize) fsize = opt.end_length;
   if (opt.cluster_align && (fsize % cluster_size)) {
      fsize = ((fsize / cluster_size) +1) * cluster_size; 
   }
   fsizew = fsize / sizeof(word);
   rewind(f);

   /* pass 1 */
   
   if (!opt.single_pass) {
      word = 0;
      for (i = 0; i < (sizeof(word) / sizeof(opt.pattern)); i++) {
	 word |= (~opt.pattern) << (16 * i);
      }
      report(0, 1, fsize);
      for (pos = 0; pos < fsizew; pos++) {
	 putw(word, f);
	 if (!(pos%100)) report(1, pos, fsizew);
      }
      for (pos *= sizeof(word); pos < fsize; pos++) {
	 putc('v', f);
      }
      fflush(f);
      if (ferror(f)) {
	 perror("pass 1");
	 return (4);
      }
#ifdef POSIX
      if (fsync(fh) == -1) {
	 perror("internal error in wipe(),pass 1,fsync()");
	 return (4);
      }
#endif
      report(2, 0, 0);
      rewind(f);
   }

   /* pass 2,  or default action in single-pass mode */
   if (!opt.single_pass || !opt.randfill && !opt.textfill) {
      word = 0;
      for (i = 0; i < (sizeof(word) / sizeof(opt.pattern)); i++) {
	 word |= opt.pattern << (16 * i);
      }
      report(0, 2, fsize);
      if (!opt.no_limit) {
	 for (pos = 0; pos < fsizew; pos++) {
	    putw(word, f);
	    if (!(pos%100)) report(1, pos, fsizew);
	 }
      } else while (!feof(f)) putw(word, f); 
      for (pos *= sizeof(word); pos < fsize; pos++) {
	 putc('3', f);
      }
      if (ferror(f)) {
	 perror("pass 2");
	 return (12);
      }
      fflush(f);
#ifdef POSIX
      if (fsync(fh) == -1) {
	 perror("internal error in wipe(),pass 2,fsync()");
	 return (4);
      }
#endif
      report(2, 0, 0);
      rewind(f);
   }

   /* cat /dev/urandom */
   if (opt.randfill) {
      report(0, 4, fsize);
      if (!opt.no_limit) {
	 for (pos = 0; pos < fsizew; pos++) {
	    putw(wipe_rand() ^ opt.pattern, f);
	    if (!(pos%100)) report(1, pos, fsizew);
	 }
      } else while (!feof(f)) putw(wipe_rand(), f);
      for (pos *= sizeof(word); pos < fsize; pos++) {
	 putc(wipe_rand(), f);
      }
      if (ferror(f)) {
	 perror("rand_cat");
	 return (12);
      }
      fflush(f);
#ifdef POSIX
      if (fsync(fh) == -1) {
	 perror("wipe:wipe(),fsync()");
	 return 4;
      }
#endif
      report(2, 0, 0);
   }

   /* random text */
   if (opt.textfill) {
      void * blockbuf;
      size_t blockbufsize, n_written;
      blockbufsize = opt.cluster_align ? cluster_size : 3000;
      blockbuf = malloc(blockbufsize);
      report(0, 6, fsize);
      pos = 0;
      do {
	 if (textfill_fill(blockbuf, blockbufsize) == -1) {
	    perror("wipe,wipe,textfill_fill");
	    exit(EXIT_FAILURE);
	 }
	 n_written = fwrite(blockbuf, 1, (pos + blockbufsize < fsize ) 
			    ? blockbufsize : (fsize - pos), f);
	 if (!opt.no_limit) {
	    pos += n_written;
	    report(1, (pos < fsize) ? pos : fsize - 1, fsize);
	 }
      } while ( (opt.no_limit && !feof(f)) ||
		n_written == blockbufsize && pos < fsize);
      if (ferror(f)) {
	 perror("wipe,wipe,writing text");
	 exit(EXIT_FAILURE);
      }
      fflush(f);
#ifdef POSIX
      if (fsync(fh) == -1) {
	 perror("wipe:wipe(),fsync()");
	 return 4;
      } 
#endif      
      report(2, 0, 0);
   }

   /* shrink size,  if needed */
   if (opt.set_length && opt.end_length < fsize) {
#ifdef DOS
      chsize(fh, opt.end_length);
#else
      fprintf(stderr, "Warning: no way to shrink file to %ld bytes "
	      "on this system!\n", opt.end_length);
#endif
   }

   /* delete what remains of the file */
   if (opt.delete) {
      fclose(f);
      close(fh);
      fh = open(fname, O_TRUNC);
      close(fh);
      rename(fname, "wiped.txt" );
#ifdef POSIX
      {
	 struct utimbuf utb;
	 utb.actime  = wipe_rand() % time(NULL);
	 utb.modtime = wipe_rand() % time(NULL);
	 utime("wiped.txt", &utb);
      }
#endif
      unlink("wiped.txt");
   } else {
      fclose(f);
      close(fh);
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

   const char *passes[] = { 
      "0", 
      "pass 1", 
      "pass 2", 
      "", 
      "rand_xor", 
      "",
      "text" };
 
   switch (cmd) {
   case 0:
      fprintf(stderr, "%6ld bytes[%8s]: ", end, passes[now]);
      last_percent = 0; now = 0; end = 0;
      fprintf(stderr, "%02d%%", 0);
      fflush(stderr);
      setvbuf(stderr, NULL, _IONBF, 0);
      break;
   case 1:
      percent = (100 * now) / end;
      fprintf(stderr, "\b\b\b");
      while (last_percent < percent) {
	 fprintf(stderr, ".");
	 last_percent += 2; /* 50 dots == 100 % */
      }
      fprintf(stderr, "%02d%%", percent % 100);
      break;
   case 2:
      fflush(stderr);
      setvbuf(stderr, NULL, _IOLBF, 180); 
      fprintf(stderr, "\b\b\b");
      percent = 100;
      while (last_percent < percent) {
	 fprintf(stderr, ".");
	 last_percent += 2; /* see above */
      }
      fprintf(stderr, "done\n");
      break;
   }
   fflush(stdout);
   return;
}

/* end of wipe.c */


#
#
CFLAGS = -g -O6 -DPOSIX -DLINUX -Wall -ansi
#
CC     = gcc
#
wipe: wipe.o words.o textfill.o wiperand.o
	$(CC) $(CFLAGS) -o wipe wipe.o words.o textfill.o wiperand.o
wipe.o: wipe.c textfill.h wiperand.h
	$(CC) $(CFLAGS) -c wipe.c
words.o: words.c textfill.h
	$(CC) -c words.c -o words.o
words.c: wordgrab
	wordgrab
wiperand.o: wiperand.c wiperand.h
	$(CC) $(CFLAGS) -c wiperand.c
textfill.o: textfill.c textfill.h wiperand.h
	$(CC) $(CFLAGS) -c textfill.c
install: wipe wipe.1
	install -s      wipe   /usr/bin/wipe
	install -m 0644 wipe.1 /usr/man/man1/wipe.1
clean:
	rm -f *~ *.o *.s gmon.out core *.bak dumb.file
#
#	
#

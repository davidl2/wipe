#
#
CFLAGS = -g -O2 -Wall -W -Wtraditional \
         -Wlarger-than-2000 -Wpointer-arith \
         -Wbad-function-cast -Wcast-qual -Wcast-align \
         -Wwrite-strings -Wconversion \
         -Wstrict-prototypes -Wmissing-prototypes \
         -Wmissing-declarations -Wnested-externs -Winline
#
CC     = gcc
#
wipe: wipe.o helptext.o txtgen.o
	$(CC) $(CFLAGS) -o wipe wipe.o helptext.o txtgen.o
wipe.o: wipe.c helptext.h txtgen.h
	$(CC) $(CFLAGS) -c wipe.c -DLINUX
wipe.s: wipe.c helptext.h txtgen.h
	$(CC) $(CFLAGS) -S wipe.c -DLINUX
helptext.o: helptext.c
	$(CC) $(CFLAGS) -c helptext.c  
helptext.c helptext.h: help.txt
	./makehelp.pl
txtgen.o: txtgen.c txtgen.h
	$(CC) $(CFLAGS) -c txtgen.c
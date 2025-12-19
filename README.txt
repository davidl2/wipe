
		wipe v0.42 -- wipes files securely

This program is for wiping data from disk,  so that a computer which
is currently physiclly secure and contains confidential data (such as
passwords,  or unpopular political tracts,  or the porn you don't want
your dad to see) can be cleaned out.  See the source to figure out all
the neat things it can do;  unfortunately,  it isn't smart enough to
wipe a raw partition.  I tried to support wiping to stdout so that I
might pipe it through 'dd',  but,  right now,  that's broken too.

Depending on the sensitivity of your data,  and whether your opponent has
an STM available,  you may have to physically detroy the media.  However,
a few wipes should beat oscilloscope-based snooping.  A better policy is
to regularly wipe all free areas.

I have included MS-DOS (16-bit) and x86 Linux (32-bit, x86) binaries.

This sort of thing is inherently platform-specific;  I was lucky to make
it as system-independent as possible.

To rebuild under Linux,  just type 'make';  the Makefile will probably
work under most POSIX-compliant systems.  Edit it if you want to change
compilation options.

To rebuild under DOS,  figure out which C compiler you have,  and what 
flags it needs.  I've only tested it with Borland's Turbo C++ 1.01, which
is a DOS program whose manual are (C) 1990.  The included binary will
run under DOSemu,  or on a PC-XT with DOS 3.3.



David Lee Lambert <lamber45@egr.msu.edu>

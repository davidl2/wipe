#!/usr/bin/perl

open TEXT,  '<help.txt' or die 'could not open help.txt';
open CFILE, '>helptext.c' or die 'could not open helptext.c';
open HFILE, '>helptext.h' or die 'could not open helptext.h';

$ID = 'HelpText';

print HFILE "extern const char * const $ID\[\];\n";

select CFILE;

print "const char * const $ID\[\] = {\n";

while (<TEXT>) {
  s/[ \t\n\r\v\f]*$//;
  s/\"/\\\"/g;
  print "   \"$_\\n\",\n";
}

print <<EOF
   0
};
EOF

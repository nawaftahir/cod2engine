#!/bin/sh
# gengrammar.sh: make yacc_source.txt.tab.c and lex.yy.c from yacc_source.txt and lex_source.txt.
# FLEX = flex 2.5.4a, BISON = bison 1.28, BISON_SIMPLE = its parser skeleton (bison.simple).
set -e
cd "$(dirname "$0")/src/asset_manager"
"$FLEX" -L -t lex_source.txt > lex.yy.c
"$BISON" -l yacc_source.txt

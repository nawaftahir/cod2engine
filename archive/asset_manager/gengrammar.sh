#!/bin/sh
# gengrammar.sh: rebuild grammar.c and grammar_lex.h from grammar.y and grammar.l.
# FLEX = flex 2.5.4a, BISON = bison 1.28, BISON_SIMPLE = its parser skeleton.
set -e
cd "$(dirname "$0")/src/asset_manager"
"$FLEX" -L -t grammar.l > grammar_lex.tmp
mv grammar_lex.tmp grammar_lex.h
"$BISON" -l -o grammar.tab.c grammar.y
mv grammar.tab.c grammar.c

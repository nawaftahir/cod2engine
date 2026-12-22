
/*  A Bison parser, made from grammar.y
    by GNU Bison version 1.28  */

#define YYBISON 1  /* Identify Bison output.  */

#define	TOKEN_EOL	257
#define	TOKEN_IDENTIFIER	258
#define	TOKEN_STRING	259
#define	TOKEN_LEFT_BRACES	260
#define	TOKEN_RIGHT_BRACES	261
#define	TOKEN_LEFT_BRACKET	262
#define	TOKEN_RIGHT_BRACKET	263
#define	TOKEN_LEFT_SQUARE_BRACKET	264
#define	TOKEN_RIGHT_SQUARE_BRACKET	265
#define	TOKEN_LOGICAL_OR	266
#define	TOKEN_LOGICAL_AND	267
#define	TOKEN_NOT	268
#define	TOKEN_INTEGER	269
#define	TOKEN_FLOAT	270
#define	TOKEN_HCONTAINER	271
#define	TOKEN_VCONTAINER	272
#define	TOKEN_SCROLLBOX	273
#define	TOKEN_SIMPLELISTBOX	274
#define	TOKEN_EDIT	275
#define	TOKEN_MULTIEDIT	276
#define	TOKEN_SPINEDIT	277
#define	TOKEN_FLOATEDIT	278
#define	TOKEN_FILEEDIT	279
#define	TOKEN_MULTIFILEEDIT	280
#define	TOKEN_ENUM	281
#define	TOKEN_INT_TYPE	282
#define	TOKEN_FLOAT_TYPE	283
#define	TOKEN_COLOR_TYPE	284
#define	TOKEN_STRUCT	285
#define	TOKEN_MAP	286
#define	TOKEN_LISTBOX	287
#define	TOKEN_BUTTON	288
#define	TOKEN_CHECKBOX	289
#define	TOKEN_COLORPICKER	290
#define	TOKEN_EVENT	291
#define	TOKEN_EXEC	292
#define	TOKEN_COMMA	293
#define	TOKEN_STRING_TYPE	294
#define	TOKEN_EQUALITY	295
#define	TOKEN_INEQUALITY	296
#define	TOKEN_NULL	297
#define	TOKEN_CONDITIONAL	298
#define	TOKEN_COLON	299
#define	TOKEN_REF	300
#define	TOKEN_DATA	301
#define	TOKEN_DATANAME	302
#define	TOKEN_DATAVIEW	303
#define	TOKEN_FILTER	304
#define	TOKEN__DEFINE	305
#define	TOKEN_KEYENUM	306


/* Grammar of the asset definition files. $$ starts as a copy of $1, the rules read it there. Build grammar.c with bison 1.28 and flex 2.5.4a, see gengrammar.sh. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "node.h"

typedef struct
{
    parseVal_t value;
    int        pos;
} stype_t;

#define YYSTYPE stype_t

static int yyerror( const char *msg );
int        yylex( void );

static parseVal_t s_parse_root;       /* 0x00465af8 */
parseVal_t        s_none;       /* 0x00465bf0 */
static int        s_braceDepth; /* 0x00465af4 */
#ifndef YYSTYPE
#define YYSTYPE int
#endif
#include <stdio.h>

#ifndef __cplusplus
#ifndef __STDC__
#define const
#endif
#endif



#define	YYFINAL		184
#define	YYFLAG		-32768
#define	YYNTBASE	53

#define YYTRANSLATE(x) ((unsigned)(x) <= 306 ? yytranslate[x] : 76)

static const char yytranslate[] = {     0,
     2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
     2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
     2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
     2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
     2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
     2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
     2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
     2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
     2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
     2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
     2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
     2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
     2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
     2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
     2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
     2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
     2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
     2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
     2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
     2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
     2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
     2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
     2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
     2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
     2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
     2,     2,     2,     2,     2,     1,     3,     4,     5,     6,
     7,     8,     9,    10,    11,    12,    13,    14,    15,    16,
    17,    18,    19,    20,    21,    22,    23,    24,    25,    26,
    27,    28,    29,    30,    31,    32,    33,    34,    35,    36,
    37,    38,    39,    40,    41,    42,    43,    44,    45,    46,
    47,    48,    49,    50,    51,    52
};

#if YYDEBUG != 0
static const short yyprhs[] = {     0,
     0,     3,     7,    10,    13,    14,    18,    21,    24,    29,
    34,    39,    44,    53,    62,    67,    72,    79,    86,    91,
    96,   101,   106,   109,   110,   114,   116,   120,   122,   124,
   125,   127,   129,   133,   135,   137,   138,   143,   146,   147,
   153,   158,   165,   168,   169,   174,   179,   184,   190,   195,
   198,   200,   203,   208,   210,   212,   217,   219,   221,   225,
   229,   231,   233,   235,   241,   245,   249,   253,   256,   262,
   267,   270,   271,   273
};

static const short yyrhs[] = {    51,
     5,     0,    51,     5,     5,     0,    51,    15,     0,    54,
    53,     0,     0,    54,    74,    57,     0,    17,    58,     0,
    18,    58,     0,    19,     8,    72,     9,     0,    20,     8,
    72,     9,     0,    21,     8,    72,     9,     0,    22,     8,
    72,     9,     0,    23,     8,    72,    39,    15,    39,    15,
     9,     0,    24,     8,    72,    39,    75,    39,    75,     9,
     0,    25,     8,    72,     9,     0,    26,     8,    72,     9,
     0,    33,     8,    72,    39,    72,     9,     0,    34,     8,
     5,    39,     5,     9,     0,    35,     8,    72,     9,     0,
    36,     8,    72,     9,     0,    49,     8,    72,     9,     0,
    56,    10,    69,    11,     0,    57,    56,     0,     0,    62,
    57,    63,     0,     5,     0,    60,    39,    59,     0,    59,
     0,    60,     0,     0,     6,     0,     7,     0,    64,    39,
    72,     0,    72,     0,    64,     0,     0,     4,     8,    65,
     9,     0,    67,    66,     0,     0,    37,     5,    62,    67,
    63,     0,    38,    62,    67,    63,     0,    50,     8,    72,
    39,    71,     9,     0,    69,    68,     0,     0,    27,    62,
    61,    63,     0,    28,    15,    15,    15,     0,    29,    75,
    75,    75,     0,    30,    75,    75,    75,    75,     0,    31,
    62,    74,    63,     0,    32,    70,     0,    40,     0,    40,
     5,     0,    46,     8,    70,     9,     0,    47,     0,    48,
     0,    52,     8,    65,     9,     0,     4,     0,    71,     0,
    72,    41,    72,     0,    72,    42,    72,     0,     5,     0,
    15,     0,    43,     0,    72,    44,    72,    45,    72,     0,
     8,    72,     9,     0,    72,    13,    72,     0,    72,    12,
    72,     0,    70,    71,     0,    70,    71,     8,    65,     9,
     0,    73,    10,    69,    11,     0,    74,    73,     0,     0,
    15,     0,    16,     0
};

#endif

#if YYDEBUG != 0
static const short yyrline[] = { 0,
    49,    51,    52,    55,    57,    60,    65,    68,    70,    72,
    74,    76,    78,    80,    82,    84,    86,    88,    90,    92,
    94,    96,   100,   103,   107,   112,   117,   120,   124,   126,
   130,   135,   140,   143,   147,   149,   153,   158,   161,   165,
   168,   170,   174,   177,   181,   184,   186,   188,   190,   192,
   194,   196,   198,   200,   202,   204,   208,   213,   215,   217,
   219,   221,   223,   225,   227,   229,   231,   235,   238,   240,
   244,   247,   251,   254
};
#endif


#if YYDEBUG != 0 || defined (YYERROR_VERBOSE)

static const char * const yytname[] = {   "$","error","$undefined.","TOKEN_EOL",
"TOKEN_IDENTIFIER","TOKEN_STRING","TOKEN_LEFT_BRACES","TOKEN_RIGHT_BRACES","TOKEN_LEFT_BRACKET",
"TOKEN_RIGHT_BRACKET","TOKEN_LEFT_SQUARE_BRACKET","TOKEN_RIGHT_SQUARE_BRACKET",
"TOKEN_LOGICAL_OR","TOKEN_LOGICAL_AND","TOKEN_NOT","TOKEN_INTEGER","TOKEN_FLOAT",
"TOKEN_HCONTAINER","TOKEN_VCONTAINER","TOKEN_SCROLLBOX","TOKEN_SIMPLELISTBOX",
"TOKEN_EDIT","TOKEN_MULTIEDIT","TOKEN_SPINEDIT","TOKEN_FLOATEDIT","TOKEN_FILEEDIT",
"TOKEN_MULTIFILEEDIT","TOKEN_ENUM","TOKEN_INT_TYPE","TOKEN_FLOAT_TYPE","TOKEN_COLOR_TYPE",
"TOKEN_STRUCT","TOKEN_MAP","TOKEN_LISTBOX","TOKEN_BUTTON","TOKEN_CHECKBOX","TOKEN_COLORPICKER",
"TOKEN_EVENT","TOKEN_EXEC","TOKEN_COMMA","TOKEN_STRING_TYPE","TOKEN_EQUALITY",
"TOKEN_INEQUALITY","TOKEN_NULL","TOKEN_CONDITIONAL","TOKEN_COLON","TOKEN_REF",
"TOKEN_DATA","TOKEN_DATANAME","TOKEN_DATAVIEW","TOKEN_FILTER","TOKEN__DEFINE",
"TOKEN_KEYENUM","define","defines","main","component","components","component_block",
"enum_item","enum_list","enum_items","left_brace","right_brace","expression_list",
"parameters","command","commands","event","events","type","simple_variable",
"expression","variable","variables","number", NULL
};
#endif

static const short yyr1[] = {     0,
    53,    53,    53,    54,    54,    55,    56,    56,    56,    56,
    56,    56,    56,    56,    56,    56,    56,    56,    56,    56,
    56,    56,    57,    57,    58,    59,    60,    60,    61,    61,
    62,    63,    64,    64,    65,    65,    66,    67,    67,    68,
    68,    68,    69,    69,    70,    70,    70,    70,    70,    70,
    70,    70,    70,    70,    70,    70,    71,    72,    72,    72,
    72,    72,    72,    72,    72,    72,    72,    73,    73,    73,
    74,    74,    75,    75
};

static const short yyr2[] = {     0,
     2,     3,     2,     2,     0,     3,     2,     2,     4,     4,
     4,     4,     8,     8,     4,     4,     6,     6,     4,     4,
     4,     4,     2,     0,     3,     1,     3,     1,     1,     0,
     1,     1,     3,     1,     1,     0,     4,     2,     0,     5,
     4,     6,     2,     0,     4,     4,     4,     5,     4,     2,
     1,     2,     4,     1,     1,     4,     1,     1,     3,     3,
     1,     1,     1,     5,     3,     3,     3,     2,     5,     4,
     2,     0,     1,     1
};

static const short yydefact[] = {     5,
    72,     0,     4,    24,     1,     3,     0,     0,     0,     0,
     0,     0,    51,     0,    54,    55,     0,     6,     0,    71,
     2,    31,    30,     0,    73,    74,     0,     0,    72,    50,
    52,     0,    36,     0,     0,     0,     0,     0,     0,     0,
     0,     0,     0,     0,     0,     0,     0,     0,    23,    57,
    68,    44,    26,    28,    29,     0,     0,     0,     0,     0,
     0,    61,     0,    62,    63,    35,     0,    58,    34,     7,
    24,     8,     0,     0,     0,     0,     0,     0,     0,     0,
     0,     0,     0,     0,     0,    44,    36,     0,     0,    32,
    45,    46,    47,     0,    49,    53,     0,     0,    56,     0,
     0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
    70,     0,     0,     0,    43,    27,    48,    65,    33,    67,
    66,    59,    60,     0,    25,     9,    10,    11,    12,     0,
     0,    15,    16,     0,     0,    19,    20,    21,    22,    69,
     0,    39,     0,     0,     0,     0,     0,     0,    39,     0,
     0,    64,     0,     0,    17,    18,     0,     0,    41,    38,
     0,     0,     0,    40,    36,     0,    13,    14,     0,    42,
    37,     0,     0,     0
};

static const short yydefgoto[] = {     3,
     1,   182,    49,    18,    70,    54,    55,    56,    71,    91,
    66,    67,   170,   160,   125,    88,    19,    68,    69,    20,
     4,    27
};

static const short yypact[] = {-32768,
   -44,     5,-32768,   292,     9,-32768,     3,     0,    -3,    -3,
     3,   292,    16,    14,-32768,-32768,    15,   224,    21,    25,
-32768,-32768,    40,    31,-32768,-32768,    -3,    -3,-32768,-32768,
-32768,   292,    77,     3,     3,    39,    55,    59,    60,    62,
    78,    90,    91,    92,    93,    94,    96,   103,    56,-32768,
   105,-32768,-32768,-32768,    23,   107,   100,    -3,    -3,    12,
   108,-32768,    77,-32768,-32768,    80,   112,-32768,   262,-32768,
-32768,-32768,    77,    77,    77,    77,    77,    77,    77,    77,
    77,   111,    77,    77,    77,-32768,    77,    58,    40,-32768,
-32768,-32768,-32768,    -3,-32768,-32768,   114,    77,-32768,    77,
    77,    77,    77,    77,    54,   120,   125,   130,   135,   239,
   243,   169,   174,   249,    85,   179,   184,   189,    72,   116,
-32768,   123,     3,   122,-32768,-32768,-32768,-32768,   262,   295,
    52,    98,-32768,   227,-32768,-32768,-32768,-32768,-32768,   121,
    -3,-32768,-32768,    77,   136,-32768,-32768,-32768,-32768,-32768,
     3,-32768,    77,    77,   106,   110,   194,   126,-32768,     4,
   253,   286,   137,    -3,-32768,-32768,     4,   142,-32768,-32768,
    21,   148,   150,-32768,    77,   151,-32768,-32768,   154,-32768,
-32768,   165,   168,-32768
};

static const short yypgoto[] = {-32768,
-32768,-32768,-32768,    99,   138,    86,-32768,-32768,    -5,   -55,
-32768,   -84,-32768,    26,-32768,    65,    -8,   -18,   -47,-32768,
   155,   -10
};


#define	YYLAST		344


static const short yytable[] = {    28,
    51,    23,   120,    30,    95,    29,     2,   168,    22,     5,
    90,    25,    26,    21,    24,    97,    58,    59,    90,     6,
    31,    32,    33,    61,    50,   106,   107,   108,   109,   110,
   111,   112,   113,   114,    52,   116,   117,   118,     7,     8,
     9,    10,    11,    12,    53,    57,    73,    93,    94,   135,
   129,    13,   130,   131,   132,   133,   134,    14,    15,    16,
    90,    89,    74,    17,   101,    86,    75,    76,   121,    77,
    34,    35,    36,    37,    38,    39,    40,    41,    42,    43,
    50,    62,   149,   127,    63,    78,    44,    45,    46,    47,
   179,    64,   102,   103,   122,   123,   157,    79,    80,    81,
    82,    83,    48,    84,   169,   161,   162,   124,   122,   123,
    85,   174,    87,    90,    92,   115,    96,   152,    98,    65,
    99,   124,   128,   145,   150,   100,   101,   151,   136,   153,
   156,   100,   101,   137,   166,   155,   100,   101,   138,   103,
   158,   100,   101,   139,   163,   159,   100,   101,   164,   175,
   119,   172,   176,   173,   102,   103,   177,   104,   178,   180,
   102,   103,   181,   104,   183,   102,   103,   184,   104,   105,
   102,   103,    72,   104,   126,   102,   103,   142,   104,     0,
   100,   101,   143,    60,   167,   100,   101,   146,     0,     0,
   100,   101,   147,     0,     0,   100,   101,   148,     0,     0,
   100,   101,   165,     0,     0,   100,   101,     0,     0,   102,
   103,     0,   104,     0,   102,   103,     0,   104,     0,   102,
   103,     0,   104,     0,   102,   103,     0,   104,     0,   102,
   103,     0,   104,     0,   102,   103,     0,   104,   100,   101,
    34,    35,    36,    37,    38,    39,    40,    41,    42,    43,
   100,   101,     0,     0,   100,   101,    44,    45,    46,    47,
   100,   101,     0,     0,   100,   101,     0,   102,   103,     0,
   104,   154,    48,   100,   101,     0,     0,   140,     0,   102,
   103,   141,   104,   102,   103,     0,   104,   144,     0,   102,
   103,   171,   104,   102,   103,     0,   104,   100,   101,     0,
     0,     0,   102,   103,     0,   104,   100,   101,     0,     0,
     0,     0,     0,     0,     0,     0,     0,     0,     7,     8,
     9,    10,    11,    12,     0,     0,   102,   103,     0,-32768,
     0,    13,     0,     0,     0,   102,   103,    14,    15,    16,
     0,     0,     0,    17
};

static const short yycheck[] = {    10,
    19,     7,    87,    12,    60,    11,    51,     4,     6,     5,
     7,    15,    16,     5,    15,    63,    27,    28,     7,    15,
     5,     8,     8,    32,     4,    73,    74,    75,    76,    77,
    78,    79,    80,    81,    10,    83,    84,    85,    27,    28,
    29,    30,    31,    32,     5,    15,     8,    58,    59,   105,
    98,    40,   100,   101,   102,   103,   104,    46,    47,    48,
     7,    39,     8,    52,    13,    10,     8,     8,    11,     8,
    17,    18,    19,    20,    21,    22,    23,    24,    25,    26,
     4,     5,    11,    94,     8,     8,    33,    34,    35,    36,
   175,    15,    41,    42,    37,    38,   144,     8,     8,     8,
     8,     8,    49,     8,   160,   153,   154,    50,    37,    38,
     8,   167,     8,     7,    15,     5,     9,   123,    39,    43,
     9,    50,     9,    39,     9,    12,    13,     5,     9,     8,
   141,    12,    13,     9,     9,    15,    12,    13,     9,    42,
     5,    12,    13,     9,    39,   151,    12,    13,    39,     8,
    86,    15,   171,   164,    41,    42,     9,    44,     9,     9,
    41,    42,     9,    44,     0,    41,    42,     0,    44,    71,
    41,    42,    35,    44,    89,    41,    42,     9,    44,    -1,
    12,    13,     9,    29,   159,    12,    13,     9,    -1,    -1,
    12,    13,     9,    -1,    -1,    12,    13,     9,    -1,    -1,
    12,    13,     9,    -1,    -1,    12,    13,    -1,    -1,    41,
    42,    -1,    44,    -1,    41,    42,    -1,    44,    -1,    41,
    42,    -1,    44,    -1,    41,    42,    -1,    44,    -1,    41,
    42,    -1,    44,    -1,    41,    42,    -1,    44,    12,    13,
    17,    18,    19,    20,    21,    22,    23,    24,    25,    26,
    12,    13,    -1,    -1,    12,    13,    33,    34,    35,    36,
    12,    13,    -1,    -1,    12,    13,    -1,    41,    42,    -1,
    44,    45,    49,    12,    13,    -1,    -1,    39,    -1,    41,
    42,    39,    44,    41,    42,    -1,    44,    39,    -1,    41,
    42,    39,    44,    41,    42,    -1,    44,    12,    13,    -1,
    -1,    -1,    41,    42,    -1,    44,    12,    13,    -1,    -1,
    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    27,    28,
    29,    30,    31,    32,    -1,    -1,    41,    42,    -1,    44,
    -1,    40,    -1,    -1,    -1,    41,    42,    46,    47,    48,
    -1,    -1,    -1,    52
};
/* -*-C-*-  Note some compilers choke on comments on `#line' lines.  */

/* This file comes from bison-1.28.  */

/* Skeleton output parser for bison,
   Copyright (C) 1984, 1989, 1990 Free Software Foundation, Inc.

   This program is free software; you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation; either version 2, or (at your option)
   any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program; if not, write to the Free Software
   Foundation, Inc., 59 Temple Place - Suite 330,
   Boston, MA 02111-1307, USA.  */

/* As a special exception, when this file is copied by Bison into a
   Bison output file, you may use that output file without restriction.
   This special exception was added by the Free Software Foundation
   in version 1.24 of Bison.  */

/* This is the parser code that is written into each bison parser
  when the %semantic_parser declaration is not specified in the grammar.
  It was written by Richard Stallman by simplifying the hairy parser
  used when %semantic_parser is specified.  */

#ifndef YYSTACK_USE_ALLOCA
#ifdef alloca
#define YYSTACK_USE_ALLOCA
#else /* alloca not defined */
#ifdef __GNUC__
#define YYSTACK_USE_ALLOCA
#define alloca __builtin_alloca
#else /* not GNU C.  */
#if (!defined (__STDC__) && defined (sparc)) || defined (__sparc__) || defined (__sparc) || defined (__sgi) || (defined (__sun) && defined (__i386))
#define YYSTACK_USE_ALLOCA
#include <alloca.h>
#else /* not sparc */
/* We think this test detects Watcom and Microsoft C.  */
/* This used to test MSDOS, but that is a bad idea
   since that symbol is in the user namespace.  */
#if (defined (_MSDOS) || defined (_MSDOS_)) && !defined (__TURBOC__)
#if 0 /* No need for malloc.h, which pollutes the namespace;
	 instead, just don't use alloca.  */
#include <malloc.h>
#endif
#else /* not MSDOS, or __TURBOC__ */
#if defined(_AIX)
/* I don't know what this was needed for, but it pollutes the namespace.
   So I turned it off.   rms, 2 May 1997.  */
/* #include <malloc.h>  */
 #pragma alloca
#define YYSTACK_USE_ALLOCA
#else /* not MSDOS, or __TURBOC__, or _AIX */
#if 0
#ifdef __hpux /* haible@ilog.fr says this works for HPUX 9.05 and up,
		 and on HPUX 10.  Eventually we can turn this on.  */
#define YYSTACK_USE_ALLOCA
#define alloca __builtin_alloca
#endif /* __hpux */
#endif
#endif /* not _AIX */
#endif /* not MSDOS, or __TURBOC__ */
#endif /* not sparc */
#endif /* not GNU C */
#endif /* alloca not defined */
#endif /* YYSTACK_USE_ALLOCA not defined */

#ifdef YYSTACK_USE_ALLOCA
#define YYSTACK_ALLOC alloca
#else
#define YYSTACK_ALLOC malloc
#endif

/* Note: there must be only one dollar sign in this file.
   It is replaced by the list of actions, each action
   as one case of the switch.  */

#define yyerrok		(yyerrstatus = 0)
#define yyclearin	(yychar = YYEMPTY)
#define YYEMPTY		-2
#define YYEOF		0
#define YYACCEPT	goto yyacceptlab
#define YYABORT 	goto yyabortlab
#define YYERROR		goto yyerrlab1
/* Like YYERROR except do call yyerror.
   This remains here temporarily to ease the
   transition to the new meaning of YYERROR, for GCC.
   Once GCC version 2 has supplanted version 1, this can go.  */
#define YYFAIL		goto yyerrlab
#define YYRECOVERING()  (!!yyerrstatus)
#define YYBACKUP(token, value) \
do								\
  if (yychar == YYEMPTY && yylen == 1)				\
    { yychar = (token), yylval = (value);			\
      yychar1 = YYTRANSLATE (yychar);				\
      YYPOPSTACK;						\
      goto yybackup;						\
    }								\
  else								\
    { yyerror ("syntax error: cannot back up"); YYERROR; }	\
while (0)

#define YYTERROR	1
#define YYERRCODE	256

#ifndef YYPURE
#define YYLEX		yylex()
#endif

#ifdef YYPURE
#ifdef YYLSP_NEEDED
#ifdef YYLEX_PARAM
#define YYLEX		yylex(&yylval, &yylloc, YYLEX_PARAM)
#else
#define YYLEX		yylex(&yylval, &yylloc)
#endif
#else /* not YYLSP_NEEDED */
#ifdef YYLEX_PARAM
#define YYLEX		yylex(&yylval, YYLEX_PARAM)
#else
#define YYLEX		yylex(&yylval)
#endif
#endif /* not YYLSP_NEEDED */
#endif

/* If nonreentrant, generate the variables here */

#ifndef YYPURE

int	yychar;			/*  the lookahead symbol		*/
YYSTYPE	yylval;			/*  the semantic value of the		*/
				/*  lookahead symbol			*/

#ifdef YYLSP_NEEDED
YYLTYPE yylloc;			/*  location data for the lookahead	*/
				/*  symbol				*/
#endif

int yynerrs;			/*  number of parse errors so far       */
#endif  /* not YYPURE */

#if YYDEBUG != 0
int yydebug;			/*  nonzero means print parse trace	*/
/* Since this is uninitialized, it does not stop multiple parsers
   from coexisting.  */
#endif

/*  YYINITDEPTH indicates the initial size of the parser's stacks	*/

#ifndef	YYINITDEPTH
#define YYINITDEPTH 200
#endif

/*  YYMAXDEPTH is the maximum size the stacks can grow to
    (effective only if the built-in stack extension method is used).  */

#if YYMAXDEPTH == 0
#undef YYMAXDEPTH
#endif

#ifndef YYMAXDEPTH
#define YYMAXDEPTH 10000
#endif

/* Define __yy_memcpy.  Note that the size argument
   should be passed with type unsigned int, because that is what the non-GCC
   definitions require.  With GCC, __builtin_memcpy takes an arg
   of type size_t, but it can handle unsigned int.  */

#if __GNUC__ > 1		/* GNU C and GNU C++ define this.  */
#define __yy_memcpy(TO,FROM,COUNT)	__builtin_memcpy(TO,FROM,COUNT)
#else				/* not GNU C or C++ */
#ifndef __cplusplus

/* This is the most reliable way to avoid incompatibilities
   in available built-in functions on various systems.  */
static void
__yy_memcpy (to, from, count)
     char *to;
     char *from;
     unsigned int count;
{
  register char *f = from;
  register char *t = to;
  register int i = count;

  while (i-- > 0)
    *t++ = *f++;
}

#else /* __cplusplus */

/* This is the most reliable way to avoid incompatibilities
   in available built-in functions on various systems.  */
static void
__yy_memcpy (char *to, char *from, unsigned int count)
{
  register char *t = to;
  register char *f = from;
  register int i = count;

  while (i-- > 0)
    *t++ = *f++;
}

#endif
#endif



/* The user can define YYPARSE_PARAM as the name of an argument to be passed
   into yyparse.  The argument should have type void *.
   It should actually point to an object.
   Grammar actions can access the variable by casting it
   to the proper pointer type.  */

#ifdef YYPARSE_PARAM
#ifdef __cplusplus
#define YYPARSE_PARAM_ARG void *YYPARSE_PARAM
#define YYPARSE_PARAM_DECL
#else /* not __cplusplus */
#define YYPARSE_PARAM_ARG YYPARSE_PARAM
#define YYPARSE_PARAM_DECL void *YYPARSE_PARAM;
#endif /* not __cplusplus */
#else /* not YYPARSE_PARAM */
#define YYPARSE_PARAM_ARG
#define YYPARSE_PARAM_DECL
#endif /* not YYPARSE_PARAM */

/* Prevent warning if -Wstrict-prototypes.  */
#ifdef __GNUC__
#ifdef YYPARSE_PARAM
int yyparse (void *);
#else
int yyparse (void);
#endif
#endif

int
yyparse(YYPARSE_PARAM_ARG)
     YYPARSE_PARAM_DECL
{
  register int yystate;
  register int yyn;
  register short *yyssp;
  register YYSTYPE *yyvsp;
  int yyerrstatus;	/*  number of tokens to shift before error messages enabled */
  int yychar1 = 0;		/*  lookahead token as an internal (translated) token number */

  short	yyssa[YYINITDEPTH];	/*  the state stack			*/
  YYSTYPE yyvsa[YYINITDEPTH];	/*  the semantic value stack		*/

  short *yyss = yyssa;		/*  refer to the stacks thru separate pointers */
  YYSTYPE *yyvs = yyvsa;	/*  to allow yyoverflow to reallocate them elsewhere */

#ifdef YYLSP_NEEDED
  YYLTYPE yylsa[YYINITDEPTH];	/*  the location stack			*/
  YYLTYPE *yyls = yylsa;
  YYLTYPE *yylsp;

#define YYPOPSTACK   (yyvsp--, yyssp--, yylsp--)
#else
#define YYPOPSTACK   (yyvsp--, yyssp--)
#endif

  int yystacksize = YYINITDEPTH;
  int yyfree_stacks = 0;

#ifdef YYPURE
  int yychar;
  YYSTYPE yylval;
  int yynerrs;
#ifdef YYLSP_NEEDED
  YYLTYPE yylloc;
#endif
#endif

  YYSTYPE yyval;		/*  the variable used to return		*/
				/*  semantic values from the action	*/
				/*  routines				*/

  int yylen;

#if YYDEBUG != 0
  if (yydebug)
    fprintf(stderr, "Starting parse\n");
#endif

  yystate = 0;
  yyerrstatus = 0;
  yynerrs = 0;
  yychar = YYEMPTY;		/* Cause a token to be read.  */

  /* Initialize stack pointers.
     Waste one element of value and location stack
     so that they stay on the same level as the state stack.
     The wasted elements are never initialized.  */

  yyssp = yyss - 1;
  yyvsp = yyvs;
#ifdef YYLSP_NEEDED
  yylsp = yyls;
#endif

/* Push a new state, which is found in  yystate  .  */
/* In all cases, when you get here, the value and location stacks
   have just been pushed. so pushing a state here evens the stacks.  */
yynewstate:

  *++yyssp = yystate;

  if (yyssp >= yyss + yystacksize - 1)
    {
      /* Give user a chance to reallocate the stack */
      /* Use copies of these so that the &'s don't force the real ones into memory. */
      YYSTYPE *yyvs1 = yyvs;
      short *yyss1 = yyss;
#ifdef YYLSP_NEEDED
      YYLTYPE *yyls1 = yyls;
#endif

      /* Get the current used size of the three stacks, in elements.  */
      int size = yyssp - yyss + 1;

#ifdef yyoverflow
      /* Each stack pointer address is followed by the size of
	 the data in use in that stack, in bytes.  */
#ifdef YYLSP_NEEDED
      /* This used to be a conditional around just the two extra args,
	 but that might be undefined if yyoverflow is a macro.  */
      yyoverflow("parser stack overflow",
		 &yyss1, size * sizeof (*yyssp),
		 &yyvs1, size * sizeof (*yyvsp),
		 &yyls1, size * sizeof (*yylsp),
		 &yystacksize);
#else
      yyoverflow("parser stack overflow",
		 &yyss1, size * sizeof (*yyssp),
		 &yyvs1, size * sizeof (*yyvsp),
		 &yystacksize);
#endif

      yyss = yyss1; yyvs = yyvs1;
#ifdef YYLSP_NEEDED
      yyls = yyls1;
#endif
#else /* no yyoverflow */
      /* Extend the stack our own way.  */
      if (yystacksize >= YYMAXDEPTH)
	{
	  yyerror("parser stack overflow");
	  if (yyfree_stacks)
	    {
	      free (yyss);
	      free (yyvs);
#ifdef YYLSP_NEEDED
	      free (yyls);
#endif
	    }
	  return 2;
	}
      yystacksize *= 2;
      if (yystacksize > YYMAXDEPTH)
	yystacksize = YYMAXDEPTH;
#ifndef YYSTACK_USE_ALLOCA
      yyfree_stacks = 1;
#endif
      yyss = (short *) YYSTACK_ALLOC (yystacksize * sizeof (*yyssp));
      __yy_memcpy ((char *)yyss, (char *)yyss1,
		   size * (unsigned int) sizeof (*yyssp));
      yyvs = (YYSTYPE *) YYSTACK_ALLOC (yystacksize * sizeof (*yyvsp));
      __yy_memcpy ((char *)yyvs, (char *)yyvs1,
		   size * (unsigned int) sizeof (*yyvsp));
#ifdef YYLSP_NEEDED
      yyls = (YYLTYPE *) YYSTACK_ALLOC (yystacksize * sizeof (*yylsp));
      __yy_memcpy ((char *)yyls, (char *)yyls1,
		   size * (unsigned int) sizeof (*yylsp));
#endif
#endif /* no yyoverflow */

      yyssp = yyss + size - 1;
      yyvsp = yyvs + size - 1;
#ifdef YYLSP_NEEDED
      yylsp = yyls + size - 1;
#endif

#if YYDEBUG != 0
      if (yydebug)
	fprintf(stderr, "Stack size increased to %d\n", yystacksize);
#endif

      if (yyssp >= yyss + yystacksize - 1)
	YYABORT;
    }

#if YYDEBUG != 0
  if (yydebug)
    fprintf(stderr, "Entering state %d\n", yystate);
#endif

  goto yybackup;
 yybackup:

/* Do appropriate processing given the current state.  */
/* Read a lookahead token if we need one and don't already have one.  */
/* yyresume: */

  /* First try to decide what to do without reference to lookahead token.  */

  yyn = yypact[yystate];
  if (yyn == YYFLAG)
    goto yydefault;

  /* Not known => get a lookahead token if don't already have one.  */

  /* yychar is either YYEMPTY or YYEOF
     or a valid token in external form.  */

  if (yychar == YYEMPTY)
    {
#if YYDEBUG != 0
      if (yydebug)
	fprintf(stderr, "Reading a token: ");
#endif
      yychar = YYLEX;
    }

  /* Convert token to internal form (in yychar1) for indexing tables with */

  if (yychar <= 0)		/* This means end of input. */
    {
      yychar1 = 0;
      yychar = YYEOF;		/* Don't call YYLEX any more */

#if YYDEBUG != 0
      if (yydebug)
	fprintf(stderr, "Now at end of input.\n");
#endif
    }
  else
    {
      yychar1 = YYTRANSLATE(yychar);

#if YYDEBUG != 0
      if (yydebug)
	{
	  fprintf (stderr, "Next token is %d (%s", yychar, yytname[yychar1]);
	  /* Give the individual parser a way to print the precise meaning
	     of a token, for further debugging info.  */
#ifdef YYPRINT
	  YYPRINT (stderr, yychar, yylval);
#endif
	  fprintf (stderr, ")\n");
	}
#endif
    }

  yyn += yychar1;
  if (yyn < 0 || yyn > YYLAST || yycheck[yyn] != yychar1)
    goto yydefault;

  yyn = yytable[yyn];

  /* yyn is what to do for this token type in this state.
     Negative => reduce, -yyn is rule number.
     Positive => shift, yyn is new state.
       New state is final state => don't bother to shift,
       just return success.
     0, or most negative number => error.  */

  if (yyn < 0)
    {
      if (yyn == YYFLAG)
	goto yyerrlab;
      yyn = -yyn;
      goto yyreduce;
    }
  else if (yyn == 0)
    goto yyerrlab;

  if (yyn == YYFINAL)
    YYACCEPT;

  /* Shift the lookahead token.  */

#if YYDEBUG != 0
  if (yydebug)
    fprintf(stderr, "Shifting token %d (%s), ", yychar, yytname[yychar1]);
#endif

  /* Discard the token being shifted unless it is eof.  */
  if (yychar != YYEOF)
    yychar = YYEMPTY;

  *++yyvsp = yylval;
#ifdef YYLSP_NEEDED
  *++yylsp = yylloc;
#endif

  /* count tokens shifted since error; after three, turn off error status.  */
  if (yyerrstatus) yyerrstatus--;

  yystate = yyn;
  goto yynewstate;

/* Do the default action for the current state.  */
yydefault:

  yyn = yydefact[yystate];
  if (yyn == 0)
    goto yyerrlab;

/* Do a reduction.  yyn is the number of a rule to reduce with.  */
yyreduce:
  yylen = yyr2[yyn];
  if (yylen > 0)
    yyval = yyvsp[1-yylen]; /* implement default value of the action */

#if YYDEBUG != 0
  if (yydebug)
    {
      int i;

      fprintf (stderr, "Reducing via rule %d (line %d), ",
	       yyn, yyrline[yyn]);

      /* Print the symbols being reduced, and their result.  */
      for (i = yyprhs[yyn]; yyrhs[i] > 0; i++)
	fprintf (stderr, "%s ", yytname[yyrhs[i]]);
      fprintf (stderr, " -> %s\n", yytname[yyr1[yyn]]);
    }
#endif


  switch (yyn) {

case 6:
{ s_parse_root = node2( ENUM_main, yyvsp[-1].value, yyvsp[0].value ); ;
    break;}
case 7:
{ yyval.value = node2( ENUM_hcontainer, yyvsp[0].value, node_pos( yyval.pos ) ); ;
    break;}
case 8:
{ yyval.value = node2( ENUM_vcontainer, yyvsp[0].value, node_pos( yyval.pos ) ); ;
    break;}
case 9:
{ yyval.value = node2( ENUM_scrollbox, yyvsp[-1].value, node_pos( yyval.pos ) ); ;
    break;}
case 10:
{ yyval.value = node2( ENUM_simplelistbox, yyvsp[-1].value, node_pos( yyval.pos ) ); ;
    break;}
case 11:
{ yyval.value = node2( ENUM_edit, yyvsp[-1].value, node_pos( yyval.pos ) ); ;
    break;}
case 12:
{ yyval.value = node2( ENUM_multiedit, yyvsp[-1].value, node_pos( yyval.pos ) ); ;
    break;}
case 13:
{ yyval.value = node4( ENUM_spinedit, yyvsp[-5].value, yyvsp[-3].value, yyvsp[-1].value, node_pos( yyval.pos ) ); ;
    break;}
case 14:
{ yyval.value = node4( ENUM_floatedit, yyvsp[-5].value, yyvsp[-3].value, yyvsp[-1].value, node_pos( yyval.pos ) ); ;
    break;}
case 15:
{ yyval.value = node2( ENUM_fileedit, yyvsp[-1].value, node_pos( yyval.pos ) ); ;
    break;}
case 16:
{ yyval.value = node2( ENUM_multifileedit, yyvsp[-1].value, node_pos( yyval.pos ) ); ;
    break;}
case 17:
{ yyval.value = node3( ENUM_listbox, yyvsp[-3].value, yyvsp[-1].value, node_pos( yyval.pos ) ); ;
    break;}
case 18:
{ yyval.value = node3( ENUM_button, yyvsp[-3].value, yyvsp[-1].value, node_pos( yyval.pos ) ); ;
    break;}
case 19:
{ yyval.value = node2( ENUM_checkbox, yyvsp[-1].value, node_pos( yyval.pos ) ); ;
    break;}
case 20:
{ yyval.value = node2( ENUM_colorpicker, yyvsp[-1].value, node_pos( yyval.pos ) ); ;
    break;}
case 21:
{ yyval.value = node2( ENUM_dataview, yyvsp[-1].value, node_pos( yyval.pos ) ); ;
    break;}
case 22:
{ yyval.value = node2( ENUM_variable_exec, yyval.value, yyvsp[-1].value ); ;
    break;}
case 23:
{ yyval.value = append_node( yyval.value, yyvsp[0].value ); ;
    break;}
case 24:
{ yyval.value = linked_list_end( node0( 0 ) ); ;
    break;}
case 25:
{ yyval.value = yyvsp[-1].value; ;
    break;}
case 26:
{ yyval.value = node2( 16, yyval.value, node_pos( yyval.pos ) ); ;
    break;}
case 27:
{ yyval.value = append_node( yyval.value, yyvsp[0].value ); ;
    break;}
case 28:
{ yyval.value = append_node( linked_list_end( node0( 0 ) ), yyval.value ); ;
    break;}
case 30:
{ yyval.value = linked_list_end( node0( 0 ) ); ;
    break;}
case 31:
{ s_braceDepth++; ;
    break;}
case 32:
{ s_braceDepth--; ;
    break;}
case 33:
{ yyval.value = append_node( yyval.value, yyvsp[0].value ); ;
    break;}
case 34:
{ yyval.value = append_node( linked_list_end( node0( 0 ) ), yyval.value ); ;
    break;}
case 36:
{ yyval.value = linked_list_end( node0( 0 ) ); ;
    break;}
case 37:
{ yyval.value = node2( ENUM_command, yyval.value, yyvsp[-1].value ); ;
    break;}
case 38:
{ yyval.value = append_node( yyval.value, yyvsp[0].value ); ;
    break;}
case 39:
{ yyval.value = linked_list_end( node0( 0 ) ); ;
    break;}
case 40:
{ yyval.value = node2( ENUM_event, yyvsp[-3].value, yyvsp[-1].value ); ;
    break;}
case 41:
{ yyval.value = node1( ENUM_exec, yyvsp[-1].value ); ;
    break;}
case 42:
{ yyval.value = node3( ENUM_data_view, yyvsp[-3].value, yyvsp[-1].value, node_pos( yyval.pos ) ); ;
    break;}
case 43:
{ yyval.value = append_node( yyval.value, yyvsp[0].value ); ;
    break;}
case 44:
{ yyval.value = linked_list_end( node0( 0 ) ); ;
    break;}
case 45:
{ yyval.value = node2( ENUM_enum, yyvsp[-1].value, node_pos( yyval.pos ) ); ;
    break;}
case 46:
{ yyval.value = node4( ENUM_int, yyvsp[-2].value, yyvsp[-1].value, yyvsp[0].value, node_pos( yyval.pos ) ); ;
    break;}
case 47:
{ yyval.value = node4( ENUM_float, yyvsp[-2].value, yyvsp[-1].value, yyvsp[0].value, node_pos( yyval.pos ) ); ;
    break;}
case 48:
{ yyval.value = node5( ENUM_color, yyvsp[-3].value, yyvsp[-2].value, yyvsp[-1].value, yyvsp[0].value, node_pos( yyval.pos ) ); ;
    break;}
case 49:
{ yyval.value = node2( ENUM_struct, yyvsp[-1].value, node_pos( yyval.pos ) ); ;
    break;}
case 50:
{ yyval.value = node2( ENUM_map, yyvsp[0].value, node_pos( yyval.pos ) ); ;
    break;}
case 51:
{ yyval.value = node0( ENUM_string ); ;
    break;}
case 52:
{ yyval.value = node1( ENUM_string_default, yyvsp[0].value ); ;
    break;}
case 53:
{ yyval.value = node2( ENUM_ref, yyvsp[-1].value, node_pos( yyval.pos ) ); ;
    break;}
case 54:
{ yyval.value = node1( ENUM_data, node_pos( yyval.pos ) ); ;
    break;}
case 55:
{ yyval.value = node1( ENUM_dataname, node_pos( yyval.pos ) ); ;
    break;}
case 56:
{ yyval.value = node2( ENUM_keyenum, yyvsp[-1].value, node_pos( yyval.pos ) ); ;
    break;}
case 57:
{ yyval.value = node2( ENUM_simple_variable, yyval.value, node_pos( yyval.pos ) ); ;
    break;}
case 59:
{ yyval.value = node3( ENUM_equality, yyval.value, yyvsp[0].value, node_pos( yyvsp[-1].pos ) ); ;
    break;}
case 60:
{ yyval.value = node3( ENUM_inequality, yyval.value, yyvsp[0].value, node_pos( yyvsp[-1].pos ) ); ;
    break;}
case 61:
{ yyval.value = node2( ENUM_string_value, yyval.value, node_pos( yyval.pos ) ); ;
    break;}
case 62:
{ yyval.value = node2( ENUM_int_constant, yyval.value, node_pos( yyval.pos ) ); ;
    break;}
case 63:
{ yyval.value = node1( ENUM_null, node_pos( yyval.pos ) ); ;
    break;}
case 64:
{ yyval.value = node4( ENUM_conditional, yyval.value, yyvsp[-2].value, yyvsp[0].value, node_pos( yyvsp[-3].pos ) ); ;
    break;}
case 65:
{ yyval = yyvsp[-1]; ;
    break;}
case 66:
{ yyval.value = node3( ENUM_logical_and, yyval.value, yyvsp[0].value, node_pos( yyvsp[-1].pos ) ); ;
    break;}
case 67:
{ yyval.value = node3( ENUM_logical_or, yyval.value, yyvsp[0].value, node_pos( yyvsp[-1].pos ) ); ;
    break;}
case 68:
{ yyval.value = node6( ENUM_variable, yyval.value, yyvsp[0].value, node_pos( yyval.pos ), s_none, s_none, s_none ); ;
    break;}
case 69:
{ yyval.value = node7( ENUM_variable_param, yyval.value, yyvsp[-3].value, yyvsp[-1].value, node_pos( yyval.pos ), s_none, s_none, s_none ); ;
    break;}
case 70:
{ yyval.value = node2( ENUM_variable_exec, yyval.value, yyvsp[-1].value ); ;
    break;}
case 71:
{ yyval.value = append_node( yyval.value, yyvsp[0].value ); ;
    break;}
case 72:
{ yyval.value = linked_list_end( node0( 0 ) ); ;
    break;}
case 73:
{ yyval.value = node2( ENUM_int_value, yyval.value, node_pos( yyval.pos ) ); ;
    break;}
case 74:
{ yyval.value = node2( ENUM_float_value, yyval.value, node_pos( yyval.pos ) ); ;
    break;}
}
   /* the action file gets copied in in place of this dollarsign */


  yyvsp -= yylen;
  yyssp -= yylen;
#ifdef YYLSP_NEEDED
  yylsp -= yylen;
#endif

#if YYDEBUG != 0
  if (yydebug)
    {
      short *ssp1 = yyss - 1;
      fprintf (stderr, "state stack now");
      while (ssp1 != yyssp)
	fprintf (stderr, " %d", *++ssp1);
      fprintf (stderr, "\n");
    }
#endif

  *++yyvsp = yyval;

#ifdef YYLSP_NEEDED
  yylsp++;
  if (yylen == 0)
    {
      yylsp->first_line = yylloc.first_line;
      yylsp->first_column = yylloc.first_column;
      yylsp->last_line = (yylsp-1)->last_line;
      yylsp->last_column = (yylsp-1)->last_column;
      yylsp->text = 0;
    }
  else
    {
      yylsp->last_line = (yylsp+yylen-1)->last_line;
      yylsp->last_column = (yylsp+yylen-1)->last_column;
    }
#endif

  /* Now "shift" the result of the reduction.
     Determine what state that goes to,
     based on the state we popped back to
     and the rule number reduced by.  */

  yyn = yyr1[yyn];

  yystate = yypgoto[yyn - YYNTBASE] + *yyssp;
  if (yystate >= 0 && yystate <= YYLAST && yycheck[yystate] == *yyssp)
    yystate = yytable[yystate];
  else
    yystate = yydefgoto[yyn - YYNTBASE];

  goto yynewstate;

yyerrlab:   /* here on detecting error */

  if (! yyerrstatus)
    /* If not already recovering from an error, report this error.  */
    {
      ++yynerrs;

#ifdef YYERROR_VERBOSE
      yyn = yypact[yystate];

      if (yyn > YYFLAG && yyn < YYLAST)
	{
	  int size = 0;
	  char *msg;
	  int x, count;

	  count = 0;
	  /* Start X at -yyn if nec to avoid negative indexes in yycheck.  */
	  for (x = (yyn < 0 ? -yyn : 0);
	       x < (sizeof(yytname) / sizeof(char *)); x++)
	    if (yycheck[x + yyn] == x)
	      size += strlen(yytname[x]) + 15, count++;
	  msg = (char *) malloc(size + 15);
	  if (msg != 0)
	    {
	      strcpy(msg, "parse error");

	      if (count < 5)
		{
		  count = 0;
		  for (x = (yyn < 0 ? -yyn : 0);
		       x < (sizeof(yytname) / sizeof(char *)); x++)
		    if (yycheck[x + yyn] == x)
		      {
			strcat(msg, count == 0 ? ", expecting `" : " or `");
			strcat(msg, yytname[x]);
			strcat(msg, "'");
			count++;
		      }
		}
	      yyerror(msg);
	      free(msg);
	    }
	  else
	    yyerror ("parse error; also virtual memory exceeded");
	}
      else
#endif /* YYERROR_VERBOSE */
	yyerror("parse error");
    }

  goto yyerrlab1;
yyerrlab1:   /* here on error raised explicitly by an action */

  if (yyerrstatus == 3)
    {
      /* if just tried and failed to reuse lookahead token after an error, discard it.  */

      /* return failure if at end of input */
      if (yychar == YYEOF)
	YYABORT;

#if YYDEBUG != 0
      if (yydebug)
	fprintf(stderr, "Discarding token %d (%s).\n", yychar, yytname[yychar1]);
#endif

      yychar = YYEMPTY;
    }

  /* Else will try to reuse lookahead token
     after shifting the error token.  */

  yyerrstatus = 3;		/* Each real token shifted decrements this */

  goto yyerrhandle;

yyerrdefault:  /* current state does not do anything special for the error token. */

#if 0
  /* This is wrong; only states that explicitly want error tokens
     should shift them.  */
  yyn = yydefact[yystate];  /* If its default is to accept any token, ok.  Otherwise pop it.*/
  if (yyn) goto yydefault;
#endif

yyerrpop:   /* pop the current state because it cannot handle the error token */

  if (yyssp == yyss) YYABORT;
  yyvsp--;
  yystate = *--yyssp;
#ifdef YYLSP_NEEDED
  yylsp--;
#endif

#if YYDEBUG != 0
  if (yydebug)
    {
      short *ssp1 = yyss - 1;
      fprintf (stderr, "Error: state stack now");
      while (ssp1 != yyssp)
	fprintf (stderr, " %d", *++ssp1);
      fprintf (stderr, "\n");
    }
#endif

yyerrhandle:

  yyn = yypact[yystate];
  if (yyn == YYFLAG)
    goto yyerrdefault;

  yyn += YYTERROR;
  if (yyn < 0 || yyn > YYLAST || yycheck[yyn] != YYTERROR)
    goto yyerrdefault;

  yyn = yytable[yyn];
  if (yyn < 0)
    {
      if (yyn == YYFLAG)
	goto yyerrpop;
      yyn = -yyn;
      goto yyreduce;
    }
  else if (yyn == 0)
    goto yyerrpop;

  if (yyn == YYFINAL)
    YYACCEPT;

#if YYDEBUG != 0
  if (yydebug)
    fprintf(stderr, "Shifting error token, ");
#endif

  *++yyvsp = yylval;
#ifdef YYLSP_NEEDED
  *++yylsp = yylloc;
#endif

  yystate = yyn;
  goto yynewstate;

 yyacceptlab:
  /* YYACCEPT comes here.  */
  if (yyfree_stacks)
    {
      free (yyss);
      free (yyvs);
#ifdef YYLSP_NEEDED
      free (yyls);
#endif
    }
  return 0;

 yyabortlab:
  /* YYABORT comes here.  */
  if (yyfree_stacks)
    {
      free (yyss);
      free (yyvs);
#ifdef YYLSP_NEEDED
      free (yyls);
#endif
    }
  return 1;
}


#include "grammar_lex.h"


/* 0x0042fbd0 */
static int yyerror( const char *msg )
{
    s_failed = 1;

    if ( !yychar )
    {
        if ( s_braceDepth )
        {
            Grammar_Error( s_parse_tokPos, "unmatching {} pair" );
        }

        Grammar_Error( s_parse_tokPos, "unexpected end of file found" );
        return 0;
    }

    Grammar_Error( s_parse_tokPos, "bad token:\n%s:\n%s\n", s_tokenNames[s_cur_last_token - TOKEN_EOL], yytext );
    return 0;
}


/* 0x0042fc50 */
int yywrap( void )
{
    return 1;
}


/* 0x00431e60 */
int Grammar_ParseText( char *text, void ( *callback )( const char *name, const char *text ), parseVal_t *root )
{
    s_failed = 0;
    s_buffer       = text;
    s_cur_last_token  = TOKEN_EOL;
    s_tokenFunc   = callback;
    s_position        = 0;
    s_parse_tokPos   = 0;
    BEGIN( IN_CODE );
    s_braceDepth = 0;
    g_lineCount = 0;

    if ( !yyparse() && !s_failed )
    {
        *root = s_parse_root;
        return 1;
    }

    return 0;
}

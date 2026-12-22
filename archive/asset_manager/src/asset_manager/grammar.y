%{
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
%}

%token TOKEN_EOL TOKEN_IDENTIFIER TOKEN_STRING
%token TOKEN_LEFT_BRACES TOKEN_RIGHT_BRACES TOKEN_LEFT_BRACKET TOKEN_RIGHT_BRACKET
%token TOKEN_LEFT_SQUARE_BRACKET TOKEN_RIGHT_SQUARE_BRACKET
%token TOKEN_LOGICAL_OR TOKEN_LOGICAL_AND TOKEN_NOT
%token TOKEN_INTEGER TOKEN_FLOAT
%token TOKEN_HCONTAINER TOKEN_VCONTAINER TOKEN_SCROLLBOX TOKEN_SIMPLELISTBOX
%token TOKEN_EDIT TOKEN_MULTIEDIT TOKEN_SPINEDIT TOKEN_FLOATEDIT TOKEN_FILEEDIT TOKEN_MULTIFILEEDIT
%token TOKEN_ENUM TOKEN_INT_TYPE TOKEN_FLOAT_TYPE TOKEN_COLOR_TYPE TOKEN_STRUCT TOKEN_MAP
%token TOKEN_LISTBOX TOKEN_BUTTON TOKEN_CHECKBOX TOKEN_COLORPICKER
%token TOKEN_EVENT TOKEN_EXEC TOKEN_COMMA TOKEN_STRING_TYPE
%token TOKEN_EQUALITY TOKEN_INEQUALITY TOKEN_NULL TOKEN_CONDITIONAL TOKEN_COLON
%token TOKEN_REF TOKEN_DATA TOKEN_DATANAME TOKEN_DATAVIEW TOKEN_FILTER TOKEN__DEFINE TOKEN_KEYENUM

%nonassoc TOKEN_CONDITIONAL TOKEN_COLON
%right TOKEN_LOGICAL_OR
%right TOKEN_LOGICAL_AND
%left TOKEN_EQUALITY
%left TOKEN_INEQUALITY

%start main

%%

define:
      TOKEN__DEFINE TOKEN_STRING
    | TOKEN__DEFINE TOKEN_STRING TOKEN_STRING
    | TOKEN__DEFINE TOKEN_INTEGER
    ;

defines:
      defines define
    |
    ;

main:
      defines variables components
        { s_parse_root = node2( ENUM_main, $2.value, $3.value ); }
    ;

component:
      TOKEN_HCONTAINER component_block
        { $$.value = node2( ENUM_hcontainer, $2.value, node_pos( $$.pos ) ); }
    | TOKEN_VCONTAINER component_block
        { $$.value = node2( ENUM_vcontainer, $2.value, node_pos( $$.pos ) ); }
    | TOKEN_SCROLLBOX TOKEN_LEFT_BRACKET expression TOKEN_RIGHT_BRACKET
        { $$.value = node2( ENUM_scrollbox, $3.value, node_pos( $$.pos ) ); }
    | TOKEN_SIMPLELISTBOX TOKEN_LEFT_BRACKET expression TOKEN_RIGHT_BRACKET
        { $$.value = node2( ENUM_simplelistbox, $3.value, node_pos( $$.pos ) ); }
    | TOKEN_EDIT TOKEN_LEFT_BRACKET expression TOKEN_RIGHT_BRACKET
        { $$.value = node2( ENUM_edit, $3.value, node_pos( $$.pos ) ); }
    | TOKEN_MULTIEDIT TOKEN_LEFT_BRACKET expression TOKEN_RIGHT_BRACKET
        { $$.value = node2( ENUM_multiedit, $3.value, node_pos( $$.pos ) ); }
    | TOKEN_SPINEDIT TOKEN_LEFT_BRACKET expression TOKEN_COMMA TOKEN_INTEGER TOKEN_COMMA TOKEN_INTEGER TOKEN_RIGHT_BRACKET
        { $$.value = node4( ENUM_spinedit, $3.value, $5.value, $7.value, node_pos( $$.pos ) ); }
    | TOKEN_FLOATEDIT TOKEN_LEFT_BRACKET expression TOKEN_COMMA number TOKEN_COMMA number TOKEN_RIGHT_BRACKET
        { $$.value = node4( ENUM_floatedit, $3.value, $5.value, $7.value, node_pos( $$.pos ) ); }
    | TOKEN_FILEEDIT TOKEN_LEFT_BRACKET expression TOKEN_RIGHT_BRACKET
        { $$.value = node2( ENUM_fileedit, $3.value, node_pos( $$.pos ) ); }
    | TOKEN_MULTIFILEEDIT TOKEN_LEFT_BRACKET expression TOKEN_RIGHT_BRACKET
        { $$.value = node2( ENUM_multifileedit, $3.value, node_pos( $$.pos ) ); }
    | TOKEN_LISTBOX TOKEN_LEFT_BRACKET expression TOKEN_COMMA expression TOKEN_RIGHT_BRACKET
        { $$.value = node3( ENUM_listbox, $3.value, $5.value, node_pos( $$.pos ) ); }
    | TOKEN_BUTTON TOKEN_LEFT_BRACKET TOKEN_STRING TOKEN_COMMA TOKEN_STRING TOKEN_RIGHT_BRACKET
        { $$.value = node3( ENUM_button, $3.value, $5.value, node_pos( $$.pos ) ); }
    | TOKEN_CHECKBOX TOKEN_LEFT_BRACKET expression TOKEN_RIGHT_BRACKET
        { $$.value = node2( ENUM_checkbox, $3.value, node_pos( $$.pos ) ); }
    | TOKEN_COLORPICKER TOKEN_LEFT_BRACKET expression TOKEN_RIGHT_BRACKET
        { $$.value = node2( ENUM_colorpicker, $3.value, node_pos( $$.pos ) ); }
    | TOKEN_DATAVIEW TOKEN_LEFT_BRACKET expression TOKEN_RIGHT_BRACKET
        { $$.value = node2( ENUM_dataview, $3.value, node_pos( $$.pos ) ); }
    | component TOKEN_LEFT_SQUARE_BRACKET events TOKEN_RIGHT_SQUARE_BRACKET
        { $$.value = node2( ENUM_variable_exec, $$.value, $3.value ); }
    ;

components:
      components component
        { $$.value = append_node( $$.value, $2.value ); }
    |
        { $$.value = linked_list_end( node0( 0 ) ); }
    ;

component_block:
      left_brace components right_brace
        { $$.value = $2.value; }
    ;

enum_item:
      TOKEN_STRING
        { $$.value = node2( 16, $$.value, node_pos( $$.pos ) ); }
    ;

enum_list:
      enum_list TOKEN_COMMA enum_item
        { $$.value = append_node( $$.value, $3.value ); }
    | enum_item
        { $$.value = append_node( linked_list_end( node0( 0 ) ), $$.value ); }
    ;

enum_items:
      enum_list
    |
        { $$.value = linked_list_end( node0( 0 ) ); }
    ;

left_brace:
      TOKEN_LEFT_BRACES
        { s_braceDepth++; }
    ;

right_brace:
      TOKEN_RIGHT_BRACES
        { s_braceDepth--; }
    ;

expression_list:
      expression_list TOKEN_COMMA expression
        { $$.value = append_node( $$.value, $3.value ); }
    | expression
        { $$.value = append_node( linked_list_end( node0( 0 ) ), $$.value ); }
    ;

parameters:
      expression_list
    |
        { $$.value = linked_list_end( node0( 0 ) ); }
    ;

command:
      TOKEN_IDENTIFIER TOKEN_LEFT_BRACKET parameters TOKEN_RIGHT_BRACKET
        { $$.value = node2( ENUM_command, $$.value, $3.value ); }
    ;

commands:
      commands command
        { $$.value = append_node( $$.value, $2.value ); }
    |
        { $$.value = linked_list_end( node0( 0 ) ); }
    ;

event:
      TOKEN_EVENT TOKEN_STRING left_brace commands right_brace
        { $$.value = node2( ENUM_event, $2.value, $4.value ); }
    | TOKEN_EXEC left_brace commands right_brace
        { $$.value = node1( ENUM_exec, $3.value ); }
    | TOKEN_FILTER TOKEN_LEFT_BRACKET expression TOKEN_COMMA simple_variable TOKEN_RIGHT_BRACKET
        { $$.value = node3( ENUM_data_view, $3.value, $5.value, node_pos( $$.pos ) ); }
    ;

events:
      events event
        { $$.value = append_node( $$.value, $2.value ); }
    |
        { $$.value = linked_list_end( node0( 0 ) ); }
    ;

type:
      TOKEN_ENUM left_brace enum_items right_brace
        { $$.value = node2( ENUM_enum, $3.value, node_pos( $$.pos ) ); }
    | TOKEN_INT_TYPE TOKEN_INTEGER TOKEN_INTEGER TOKEN_INTEGER
        { $$.value = node4( ENUM_int, $2.value, $3.value, $4.value, node_pos( $$.pos ) ); }
    | TOKEN_FLOAT_TYPE number number number
        { $$.value = node4( ENUM_float, $2.value, $3.value, $4.value, node_pos( $$.pos ) ); }
    | TOKEN_COLOR_TYPE number number number number
        { $$.value = node5( ENUM_color, $2.value, $3.value, $4.value, $5.value, node_pos( $$.pos ) ); }
    | TOKEN_STRUCT left_brace variables right_brace
        { $$.value = node2( ENUM_struct, $3.value, node_pos( $$.pos ) ); }
    | TOKEN_MAP type
        { $$.value = node2( ENUM_map, $2.value, node_pos( $$.pos ) ); }
    | TOKEN_STRING_TYPE
        { $$.value = node0( ENUM_string ); }
    | TOKEN_STRING_TYPE TOKEN_STRING
        { $$.value = node1( ENUM_string_default, $2.value ); }
    | TOKEN_REF TOKEN_LEFT_BRACKET type TOKEN_RIGHT_BRACKET
        { $$.value = node2( ENUM_ref, $3.value, node_pos( $$.pos ) ); }
    | TOKEN_DATA
        { $$.value = node1( ENUM_data, node_pos( $$.pos ) ); }
    | TOKEN_DATANAME
        { $$.value = node1( ENUM_dataname, node_pos( $$.pos ) ); }
    | TOKEN_KEYENUM TOKEN_LEFT_BRACKET parameters TOKEN_RIGHT_BRACKET
        { $$.value = node2( ENUM_keyenum, $3.value, node_pos( $$.pos ) ); }
    ;

simple_variable:
      TOKEN_IDENTIFIER
        { $$.value = node2( ENUM_simple_variable, $$.value, node_pos( $$.pos ) ); }
    ;

expression:
      simple_variable
    | expression TOKEN_EQUALITY expression
        { $$.value = node3( ENUM_equality, $$.value, $3.value, node_pos( $2.pos ) ); }
    | expression TOKEN_INEQUALITY expression
        { $$.value = node3( ENUM_inequality, $$.value, $3.value, node_pos( $2.pos ) ); }
    | TOKEN_STRING
        { $$.value = node2( ENUM_string_value, $$.value, node_pos( $$.pos ) ); }
    | TOKEN_INTEGER
        { $$.value = node2( ENUM_int_constant, $$.value, node_pos( $$.pos ) ); }
    | TOKEN_NULL
        { $$.value = node1( ENUM_null, node_pos( $$.pos ) ); }
    | expression TOKEN_CONDITIONAL expression TOKEN_COLON expression
        { $$.value = node4( ENUM_conditional, $$.value, $3.value, $5.value, node_pos( $2.pos ) ); }
    | TOKEN_LEFT_BRACKET expression TOKEN_RIGHT_BRACKET
        { $$ = $2; }
    | expression TOKEN_LOGICAL_AND expression
        { $$.value = node3( ENUM_logical_and, $$.value, $3.value, node_pos( $2.pos ) ); }
    | expression TOKEN_LOGICAL_OR expression
        { $$.value = node3( ENUM_logical_or, $$.value, $3.value, node_pos( $2.pos ) ); }
    ;

variable:
      type simple_variable
        { $$.value = node6( ENUM_variable, $$.value, $2.value, node_pos( $$.pos ), s_none, s_none, s_none ); }
    | type simple_variable TOKEN_LEFT_BRACKET parameters TOKEN_RIGHT_BRACKET
        { $$.value = node7( ENUM_variable_param, $$.value, $2.value, $4.value, node_pos( $$.pos ), s_none, s_none, s_none ); }
    | variable TOKEN_LEFT_SQUARE_BRACKET events TOKEN_RIGHT_SQUARE_BRACKET
        { $$.value = node2( ENUM_variable_exec, $$.value, $3.value ); }
    ;

variables:
      variables variable
        { $$.value = append_node( $$.value, $2.value ); }
    |
        { $$.value = linked_list_end( node0( 0 ) ); }
    ;

number:
      TOKEN_INTEGER
        { $$.value = node2( ENUM_int_value, $$.value, node_pos( $$.pos ) ); }
    | TOKEN_FLOAT
        { $$.value = node2( ENUM_float_value, $$.value, node_pos( $$.pos ) ); }
    ;

%%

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

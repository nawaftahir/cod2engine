/* The parse tree. Shared by the C grammar and the C++ code. */

#ifndef NODE_H
#define NODE_H

#ifdef __cplusplus
class Type;
#else
typedef struct Type Type;
#endif

typedef union parseVal_u parseVal_t;
typedef struct parseListItem_s parseListItem_t;
typedef struct parseList_s parseList_t;

union parseVal_u
{
    int          type;
    int          integer;
    float        number;
    char        *string;
    parseVal_t  *node;
    parseList_t *list;
    Type        *typeDef;
};

/* Node types from the grammar. Only the names in the asserts are original. */
enum
{
    ENUM_main                = 1,
    ENUM_hcontainer          = 2,
    ENUM_vcontainer          = 3,
    ENUM_scrollbox           = 4,
    ENUM_simplelistbox       = 5,
    ENUM_edit                = 6,
    ENUM_multiedit           = 7,
    ENUM_colorpicker         = 8,
    ENUM_checkbox            = 9,
    ENUM_spinedit            = 10,
    ENUM_floatedit           = 11,
    ENUM_fileedit            = 12,
    ENUM_multifileedit       = 13,
    ENUM_logical_and         = 14,
    ENUM_logical_or          = 15,
    ENUM_enum                = 18,
    ENUM_int                 = 19,
    ENUM_float               = 20,
    ENUM_color               = 21,
    ENUM_float_value         = 22,
    ENUM_int_value           = 23,
    ENUM_struct              = 24,
    ENUM_map                 = 25,
    ENUM_simple_variable     = 26,
    ENUM_listbox             = 27,
    ENUM_button              = 28,
    ENUM_variable_exec       = 29,
    ENUM_event               = 30,
    ENUM_exec                = 31,
    ENUM_variable            = 32,
    ENUM_command             = 33,
    ENUM_string              = 34,
    ENUM_string_default      = 35,
    ENUM_equality            = 36,
    ENUM_inequality          = 37,
    ENUM_string_value        = 38,
    ENUM_int_constant        = 39,
    ENUM_null                = 40,
    ENUM_conditional         = 41,
    ENUM_ref                 = 42,
    ENUM_variable_param      = 43,
    ENUM_data                = 44,
    ENUM_dataname            = 45,
    ENUM_dataview            = 46,
    ENUM_data_view           = 47,
    ENUM_keyenum             = 48
};

struct parseListItem_s
{
    parseVal_t       value;
    parseListItem_t *next;
};

struct parseList_s
{
    parseListItem_t *head;
    parseListItem_t *tail;
};


#ifdef __cplusplus
extern "C" {
#endif

/* Nodes of the parse tree. Names from the script compiler of the game, which has the same functions. */
parseVal_t node_pos( int pos );
parseVal_t node_string( char *string );
parseVal_t node0( int type );
parseVal_t node1( int type, parseVal_t val1 );
parseVal_t node2( int type, parseVal_t val1, parseVal_t val2 );
parseVal_t node3( int type, parseVal_t val1, parseVal_t val2, parseVal_t val3 );
parseVal_t node3_( parseVal_t val1, parseVal_t val2, parseVal_t val3 );
parseVal_t node4( int type, parseVal_t val1, parseVal_t val2, parseVal_t val3, parseVal_t val4 );
parseVal_t node5( int type, parseVal_t val1, parseVal_t val2, parseVal_t val3, parseVal_t val4, parseVal_t val5 );
parseVal_t node6( int type, parseVal_t val1, parseVal_t val2, parseVal_t val3, parseVal_t val4, parseVal_t val5,
                  parseVal_t val6 );
parseVal_t node7( int type, parseVal_t val1, parseVal_t val2, parseVal_t val3, parseVal_t val4, parseVal_t val5,
                  parseVal_t val6, parseVal_t val7 );
parseVal_t linked_list_end( parseVal_t val );
parseVal_t prepend_node( parseVal_t val, parseVal_t list );
parseVal_t append_node( parseVal_t list, parseVal_t val );
parseVal_t join_lists( parseVal_t list1, parseVal_t list2 );

void Grammar_Error( int pos, const char *fmt, ... );
int  Grammar_ParseText( char *text, void ( *callback )( const char *name, const char *text ), parseVal_t *root );

#ifdef __cplusplus
}
#endif

#endif

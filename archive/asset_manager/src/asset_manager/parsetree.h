/* The parse tree. The C grammar and the C++ code share it. */

#ifndef PARSETREE_H
#define PARSETREE_H

#ifdef __cplusplus
class Type;
#else
typedef struct Type Type;
#endif

typedef union sval_u sval_u;

/* A list is two nodes, its first and its last item. An item is two nodes too, the value and the next item. */
union sval_u
{
    int           type;
    char         *stringValue;
    int           intValue;
    float         floatValue;
    sval_u       *node;
    unsigned int  sourcePosValue;
    Type         *typeDef;
};

/* What a grammar rule returns. */
typedef struct
{
    sval_u       val;
    unsigned int pos;
} stype_t;

/* Node types. */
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
    ENUM_enum_item           = 16,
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
    ENUM_events              = 29,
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
    ENUM_filter              = 47,
    ENUM_keyenum             = 48
};


#ifdef __cplusplus
extern "C" {
#endif

sval_u node1_( int val1 );
sval_u node_pos( unsigned int sourcePos );
sval_u node_string( char *string );
sval_u node0( int type );
sval_u node1( int type, sval_u val1 );
sval_u node2( int type, sval_u val1, sval_u val2 );
sval_u node3( int type, sval_u val1, sval_u val2, sval_u val3 );
sval_u node3_( sval_u val1, sval_u val2, sval_u val3 );
sval_u node4( int type, sval_u val1, sval_u val2, sval_u val3, sval_u val4 );
sval_u node5( int type, sval_u val1, sval_u val2, sval_u val3, sval_u val4, sval_u val5 );
sval_u node6( int type, sval_u val1, sval_u val2, sval_u val3, sval_u val4, sval_u val5, sval_u val6 );
sval_u node7( int type, sval_u val1, sval_u val2, sval_u val3, sval_u val4, sval_u val5, sval_u val6, sval_u val7 );
sval_u linked_list_end( sval_u val1 );
sval_u prepend_node( sval_u val1, sval_u list );
sval_u append_node( sval_u list, sval_u val1 );
sval_u append_lists( sval_u list1, sval_u list2 );
void  *Parser_Alloc( int size );

void Error( int pos, const char *fmt, ... );
int  Parse( char *text, void ( *callback )( const char *name, const char *text ), sval_u *root );

#ifdef __cplusplus
}
#endif

#endif

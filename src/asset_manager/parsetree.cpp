#include <stdlib.h>

#include "parsetree.h"


sval_u node1_( int val1 )
{
    sval_u result;

    result.intValue = val1;

    return result;
}


sval_u node_pos( unsigned int pos )
{
    sval_u result;

    result.sourcePosValue = pos;

    return result;
}


sval_u node_string( char *string )
{
    sval_u result;

    result.stringValue = string;

    return result;
}


sval_u node0( int type )
{
    sval_u result;

    result.node = (sval_u *)malloc( 1 * sizeof( sval_u ) );

    result.node[0].type = type;

    return result;
}


sval_u node1( int type, sval_u val1 )
{
    sval_u result;

    result.node = (sval_u *)malloc( 2 * sizeof( sval_u ) );

    result.node[0].type = type;
    result.node[1] = val1;

    return result;
}


sval_u node2( int type, sval_u val1, sval_u val2 )
{
    sval_u result;

    result.node = (sval_u *)malloc( 3 * sizeof( sval_u ) );

    result.node[0].type = type;
    result.node[1] = val1;
    result.node[2] = val2;

    return result;
}


sval_u node3( int type, sval_u val1, sval_u val2, sval_u val3 )
{
    sval_u result;

    result.node = (sval_u *)malloc( 4 * sizeof( sval_u ) );

    result.node[0].type = type;
    result.node[1] = val1;
    result.node[2] = val2;
    result.node[3] = val3;

    return result;
}


sval_u node3_( sval_u val1, sval_u val2, sval_u val3 ) // original name unknown
{
    sval_u result;

    result.node = (sval_u *)malloc( 3 * sizeof( sval_u ) );

    result.node[0] = val1;
    result.node[1] = val2;
    result.node[2] = val3;

    return result;
}


sval_u node4( int type, sval_u val1, sval_u val2, sval_u val3, sval_u val4 )
{
    sval_u result;

    result.node = (sval_u *)malloc( 5 * sizeof( sval_u ) );

    result.node[0].type = type;
    result.node[1] = val1;
    result.node[2] = val2;
    result.node[3] = val3;
    result.node[4] = val4;

    return result;
}


sval_u node5( int type, sval_u val1, sval_u val2, sval_u val3, sval_u val4, sval_u val5 )
{
    sval_u result;

    result.node = (sval_u *)malloc( 6 * sizeof( sval_u ) );

    result.node[0].type = type;
    result.node[1] = val1;
    result.node[2] = val2;
    result.node[3] = val3;
    result.node[4] = val4;
    result.node[5] = val5;

    return result;
}


sval_u node6( int type, sval_u val1, sval_u val2, sval_u val3, sval_u val4, sval_u val5, sval_u val6 )
{
    sval_u result;

    result.node = (sval_u *)malloc( 7 * sizeof( sval_u ) );

    result.node[0].type = type;
    result.node[1] = val1;
    result.node[2] = val2;
    result.node[3] = val3;
    result.node[4] = val4;
    result.node[5] = val5;
    result.node[6] = val6;

    return result;
}


sval_u node7( int type, sval_u val1, sval_u val2, sval_u val3, sval_u val4, sval_u val5, sval_u val6, sval_u val7 )
{
    sval_u result;

    result.node = (sval_u *)malloc( 8 * sizeof( sval_u ) );

    result.node[0].type = type;
    result.node[1] = val1;
    result.node[2] = val2;
    result.node[3] = val3;
    result.node[4] = val4;
    result.node[5] = val5;
    result.node[6] = val6;
    result.node[7] = val7;

    return result;
}


sval_u linked_list_end( sval_u val )
{
    sval_u  list;
    sval_u *node;

    node = (sval_u *)malloc( 2 * sizeof( sval_u ) );

    node[0] = val;
    node[1].node = NULL;

    list.node = (sval_u *)malloc( 2 * sizeof( sval_u ) );

    list.node[0].node = node;
    list.node[1].node = node;

    return list;
}


sval_u prepend_node( sval_u val1, sval_u list )
{
    sval_u *node;

    node = (sval_u *)malloc( 2 * sizeof( sval_u ) );

    node[0] = val1;
    node[1].node = list.node[0].node;
    list.node[0].node = node;

    return list;
}


sval_u append_node( sval_u list, sval_u val1 )
{
    sval_u *node;

    node = (sval_u *)malloc( 2 * sizeof( sval_u ) );

    node[0] = val1;
    node[1].node = NULL;
    list.node[1].node[1].node = node;
    list.node[1].node = node;

    return list;
}


sval_u append_lists( sval_u list1, sval_u list2 )
{
    list1.node[1].node[1].node = list2.node[0].node;
    list1.node[1].node = list2.node[1].node;

    return list1;
}


void *Parser_Alloc( int size )
{
    return malloc( size );
}

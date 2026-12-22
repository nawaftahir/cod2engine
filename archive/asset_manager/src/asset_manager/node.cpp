#include <stdlib.h>

#include "node.h"


/* 0x0041c5f0, original name unknown. Nothing calls it. */
parseVal_t node1_( int value )
{
    parseVal_t val;

    val.integer = value;

    return val;
}


/* 0x0041c600 */
parseVal_t node_pos( int pos )
{
    parseVal_t val;

    val.integer = pos;

    return val;
}


/* 0x0041c610, original name unknown */
parseVal_t node_string( char *string )
{
    parseVal_t val;

    val.string = string;

    return val;
}


/* 0x0041c620 */
parseVal_t node0( int type )
{
    parseVal_t val;

    val.node = (parseVal_t *)malloc( 1 * sizeof( parseVal_t ) );

    val.node[0].type = type;

    return val;
}


/* 0x0041c640 */
parseVal_t node1( int type, parseVal_t val1 )
{
    parseVal_t val;

    val.node = (parseVal_t *)malloc( 2 * sizeof( parseVal_t ) );

    val.node[0].type = type;
    val.node[1]      = val1;

    return val;
}


/* 0x0041c660 */
parseVal_t node2( int type, parseVal_t val1, parseVal_t val2 )
{
    parseVal_t val;

    val.node = (parseVal_t *)malloc( 3 * sizeof( parseVal_t ) );

    val.node[0].type = type;
    val.node[1]      = val1;
    val.node[2]      = val2;

    return val;
}


/* 0x0041c680 */
parseVal_t node3( int type, parseVal_t val1, parseVal_t val2, parseVal_t val3 )
{
    parseVal_t val;

    val.node = (parseVal_t *)malloc( 4 * sizeof( parseVal_t ) );

    val.node[0].type = type;
    val.node[1]      = val1;
    val.node[2]      = val2;
    val.node[3]      = val3;

    return val;
}


/* 0x0041c6b0, original name unknown */
parseVal_t node3_( parseVal_t val1, parseVal_t val2, parseVal_t val3 )
{
    parseVal_t val;

    val.node = (parseVal_t *)malloc( 3 * sizeof( parseVal_t ) );

    val.node[0] = val1;
    val.node[1] = val2;
    val.node[2] = val3;

    return val;
}


/* 0x0041c6d0 */
parseVal_t node4( int type, parseVal_t val1, parseVal_t val2, parseVal_t val3, parseVal_t val4 )
{
    parseVal_t val;

    val.node = (parseVal_t *)malloc( 5 * sizeof( parseVal_t ) );

    val.node[0].type = type;
    val.node[1]      = val1;
    val.node[2]      = val2;
    val.node[3]      = val3;
    val.node[4]      = val4;

    return val;
}


/* 0x0041c700 */
parseVal_t node5( int type, parseVal_t val1, parseVal_t val2, parseVal_t val3, parseVal_t val4, parseVal_t val5 )
{
    parseVal_t val;

    val.node = (parseVal_t *)malloc( 6 * sizeof( parseVal_t ) );

    val.node[0].type = type;
    val.node[1]      = val1;
    val.node[2]      = val2;
    val.node[3]      = val3;
    val.node[4]      = val4;
    val.node[5]      = val5;

    return val;
}


/* 0x0041c740 */
parseVal_t node6( int type, parseVal_t val1, parseVal_t val2, parseVal_t val3, parseVal_t val4, parseVal_t val5,
                  parseVal_t val6 )
{
    parseVal_t val;

    val.node = (parseVal_t *)malloc( 7 * sizeof( parseVal_t ) );

    val.node[0].type = type;
    val.node[1]      = val1;
    val.node[2]      = val2;
    val.node[3]      = val3;
    val.node[4]      = val4;
    val.node[5]      = val5;
    val.node[6]      = val6;

    return val;
}


/* 0x0041c780 */
parseVal_t node7( int type, parseVal_t val1, parseVal_t val2, parseVal_t val3, parseVal_t val4, parseVal_t val5,
                  parseVal_t val6, parseVal_t val7 )
{
    parseVal_t val;

    val.node = (parseVal_t *)malloc( 8 * sizeof( parseVal_t ) );

    val.node[0].type = type;
    val.node[1]      = val1;
    val.node[2]      = val2;
    val.node[3]      = val3;
    val.node[4]      = val4;
    val.node[5]      = val5;
    val.node[6]      = val6;
    val.node[7]      = val7;

    return val;
}


/* 0x0041c7d0 */
parseVal_t linked_list_end( parseVal_t val )
{
    parseVal_t       list;
    parseListItem_t *item;

    item        = (parseListItem_t *)malloc( sizeof( parseListItem_t ) );
    item->value = val;
    item->next  = NULL;

    list.list       = (parseList_t *)malloc( sizeof( parseList_t ) );
    list.list->head = item;
    list.list->tail = item;

    return list;
}


/* 0x0041c800 */
parseVal_t prepend_node( parseVal_t val, parseVal_t list )
{
    parseListItem_t *item;

    item             = (parseListItem_t *)malloc( sizeof( parseListItem_t ) );
    item->value      = val;
    item->next       = list.list->head;
    list.list->head = item;

    return list;
}


/* 0x0041c820 */
parseVal_t append_node( parseVal_t list, parseVal_t val )
{
    parseListItem_t *item;

    item                  = (parseListItem_t *)malloc( sizeof( parseListItem_t ) );
    item->value           = val;
    item->next            = NULL;
    list.list->tail->next = item;
    list.list->tail       = item;

    return list;
}


/* 0x0041c850, original name unknown */
parseVal_t join_lists( parseVal_t list1, parseVal_t list2 )
{
    list1.list->tail->next = list2.list->head;
    list1.list->tail       = list2.list->tail;

    return list1;
}

/* Original: e:\trees\asset_manager\asset_manager\TypeMap.cpp */

#include "parser.h"
#include "assertive.h"


/* 0x00423a90 */
TypeMap::TypeMap()
{
    m_type = 0;
}


/* 0x00423ab0 */
TypeMap::TypeMap( Type *valueType )
{
    m_type = valueType;
}


/* 0x00423ad0 */
Value *TypeMap::CreateDefaultValue( Variable *variable )
{
#line 17
    assert( m_type );

    return new ValueMap( variable, m_type );
}


/* 0x00423b80 */
TypeMap *TypeMap::CastTypeMap( void )
{
    return this;
}

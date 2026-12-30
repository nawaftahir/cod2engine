#include "TypeMap.h"
#include "ValueMap.h"
#include "assertive.h"


TypeMap::TypeMap()
{
    m_type = 0;
}


TypeMap::TypeMap( Type *valueType )
{
    m_type = valueType;
}


Value *TypeMap::CreateDefaultValue( Variable *variable )
{
#line 17
    assert( m_type );

    return new ValueMap( variable, m_type );
}


TypeMap *TypeMap::CastTypeMap( void )
{
    return this;
}

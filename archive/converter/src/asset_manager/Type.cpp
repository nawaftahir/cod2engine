#include "Type.h"
#include "Variable.h"


Type::Type()
{
    m_hasValue = true;
    m_param    = 0;
}


Type::~Type()
{
}


Variable *Type::CreateVariable( void )
{
    Variable *variable;

    variable = new Variable;

    variable->m_type = this;
    variable->CreateDefaultValue();

    return variable;
}


TypeVoid *Type::CastTypeVoid( void )
{
    return 0;
}


TypeColor *Type::CastTypeColor( void )
{
    return 0;
}


TypeData *Type::CastTypeData( void )
{
    return 0;
}


TypeEnum *Type::CastTypeEnum( void )
{
    return 0;
}


TypeFloat *Type::CastTypeFloat( void )
{
    return 0;
}


TypeInteger *Type::CastTypeInteger( void )
{
    return 0;
}


TypeMap *Type::CastTypeMap( void )
{
    return 0;
}


TypeString *Type::CastTypeString( void )
{
    return 0;
}


TypeStruct *Type::CastTypeStruct( void )
{
    return 0;
}

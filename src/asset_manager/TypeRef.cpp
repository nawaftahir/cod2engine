#include <vector>

#include "TypeRef.h"
#include "TypeString.h"
#include "VariableDataname.h"
#include "VariableRef.h"
#include "parser.h"
#include "assertive.h"


TypeIndirect::TypeIndirect()
{
    m_type = 0;
}


TypeVoid *TypeIndirect::CastTypeVoid( void )
{
#line 12
    assert( m_type );

    return m_type->CastTypeVoid();
}


TypeColor *TypeIndirect::CastTypeColor( void )
{
#line 18
    assert( m_type );

    return m_type->CastTypeColor();
}


TypeData *TypeIndirect::CastTypeData( void )
{
#line 24
    assert( m_type );

    return m_type->CastTypeData();
}


TypeEnum *TypeIndirect::CastTypeEnum( void )
{
#line 30
    assert( m_type );

    return m_type->CastTypeEnum();
}


TypeFloat *TypeIndirect::CastTypeFloat( void )
{
#line 36
    assert( m_type );

    return m_type->CastTypeFloat();
}


TypeInteger *TypeIndirect::CastTypeInteger( void )
{
#line 42
    assert( m_type );

    return m_type->CastTypeInteger();
}


TypeMap *TypeIndirect::CastTypeMap( void )
{
#line 48
    assert( m_type );

    return m_type->CastTypeMap();
}


TypeString *TypeIndirect::CastTypeString( void )
{
#line 54
    assert( m_type );

    return m_type->CastTypeString();
}


TypeStruct *TypeIndirect::CastTypeStruct( void )
{
#line 60
    assert( m_type );

    return m_type->CastTypeStruct();
}


Value *TypeIndirect::CreateDefaultValue( Variable *variable )
{
#line 66
    assertmsg( false, "TypeIndirect::CreateDefaultValue called" );

    return 0;
}


TypeRef::TypeRef( Type *type ) // original name unknown
{
    m_type     = type;
    m_hasValue = false;
}


Variable *TypeRef::CreateVariable( void ) // original name unknown
{
    std::vector< Variable * >  variables;
    Variable                  *variable;

#line 83
    assert( m_param );

    EmitParameterList( &variables, m_param->m_val, m_param->m_scope );

    variable         = new VariableRef( variables[0], variables[1] );
    variable->m_type = this;

    return variable;
}


TypeDataname::TypeDataname() // original name unknown
{
    m_type     = new TypeString( "" );
    m_hasValue = false;
}


Variable *TypeDataname::CreateVariable( void ) // original name unknown
{
    std::vector< Variable * >  variables;
    Variable                  *variable;

#line 101
    assert( m_param );

    EmitParameterList( &variables, m_param->m_val, m_param->m_scope );

    variable         = new VariableDataname( variables[0] );
    variable->m_type = this;

    return variable;
}

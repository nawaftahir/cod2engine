/* Original: e:\trees\asset_manager\asset_manager\TypeRef.cpp */

#include "parser.h"
#include "assertive.h"


/* 0x00423bb0 */
TypeIndirect::TypeIndirect()
{
    m_type = 0;
}


/* 0x00423be0, original name unknown */
TypeVoid *TypeIndirect::CastTypeVoid( void )
{
#line 12
    assert( m_type );

    return m_type->CastTypeVoid();
}


/* 0x00423c30 */
TypeColor *TypeIndirect::CastTypeColor( void )
{
#line 18
    assert( m_type );

    return m_type->CastTypeColor();
}


/* 0x00423c80 */
TypeData *TypeIndirect::CastTypeData( void )
{
#line 24
    assert( m_type );

    return m_type->CastTypeData();
}


/* 0x00423cd0 */
TypeEnum *TypeIndirect::CastTypeEnum( void )
{
#line 30
    assert( m_type );

    return m_type->CastTypeEnum();
}


/* 0x00423d20 */
TypeFloat *TypeIndirect::CastTypeFloat( void )
{
#line 36
    assert( m_type );

    return m_type->CastTypeFloat();
}


/* 0x00423d70 */
TypeInt *TypeIndirect::CastTypeInteger( void )
{
#line 42
    assert( m_type );

    return m_type->CastTypeInteger();
}


/* 0x00423dc0 */
TypeMap *TypeIndirect::CastTypeMap( void )
{
#line 48
    assert( m_type );

    return m_type->CastTypeMap();
}


/* 0x00423e10 */
TypeString *TypeIndirect::CastTypeString( void )
{
#line 54
    assert( m_type );

    return m_type->CastTypeString();
}


/* 0x00423e60 */
TypeStruct *TypeIndirect::CastTypeStruct( void )
{
#line 60
    assert( m_type );

    return m_type->CastTypeStruct();
}


/* 0x00423eb0 */
Value *TypeIndirect::CreateDefaultValue( Variable *variable )
{
#line 66
    assertmsg( false, "TypeIndirect::CreateDefaultValue called" );

    return 0;
}


/* 0x00423ef0 */
TypeRef::TypeRef( Type *type )
{
    m_type     = type;
    m_hasValue = false;
}


/* 0x00424020 */
Variable *TypeRef::CreateVariable( void )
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


/* 0x00423f10 */
TypeDataname::TypeDataname()
{
    m_type     = new TypeString( "" );
    m_hasValue = false;
}


/* 0x004240f0 */
Variable *TypeDataname::CreateVariable( void )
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

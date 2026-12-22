/* Original: e:\trees\asset_manager\asset_manager\Type.cpp */

#include "parser.h"
#include "assertive.h"


/* 0x00423200 */
Type::Type()
{
    m_hasValue = true;
    m_param    = 0;
}


/* 0x00423220 */
Type::~Type()
{
}


/* 0x00423230 */
Variable *Type::CreateVariable( void )
{
    Variable *variable;

    variable = new Variable;

    variable->m_type = this;
    variable->CreateDefaultValue();

    return variable;
}


/* 0x00423290, original name unknown */
TypeVoid *Type::CastTypeVoid( void )
{
    return 0;
}


/* 0x004232a0 */
TypeColor *Type::CastTypeColor( void )
{
    return 0;
}


/* 0x004232b0 */
TypeData *Type::CastTypeData( void )
{
    return 0;
}


/* 0x004232c0 */
TypeEnum *Type::CastTypeEnum( void )
{
    return 0;
}


/* 0x004232d0 */
TypeFloat *Type::CastTypeFloat( void )
{
    return 0;
}


/* 0x004232e0 */
TypeInt *Type::CastTypeInteger( void )
{
    return 0;
}


/* 0x004232f0 */
TypeMap *Type::CastTypeMap( void )
{
    return 0;
}


/* 0x00423300 */
TypeString *Type::CastTypeString( void )
{
    return 0;
}


/* 0x00423310 */
TypeStruct *Type::CastTypeStruct( void )
{
    return 0;
}

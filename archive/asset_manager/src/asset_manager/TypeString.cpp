/* Original: e:\trees\asset_manager\asset_manager\TypeString.cpp */

#include "parser.h"
#include "assertive.h"


/* 0x00424280 */
TypeString::TypeString( std::string defaultValue )
{
    m_default = defaultValue;
}


/* 0x00424300 */
Value *TypeString::CreateDefaultValue( Variable *variable )
{
    return new ValueString( variable );
}


/* 0x00424360 */
TypeString *TypeString::CastTypeString( void )
{
    return this;
}

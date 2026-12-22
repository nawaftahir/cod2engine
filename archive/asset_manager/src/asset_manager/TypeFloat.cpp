/* Original: e:\trees\asset_manager\asset_manager\TypeFloat.cpp */

#include "parser.h"
#include "assertive.h"


/* 0x00423840 */
TypeFloat::TypeFloat( float defaultValue, float minValue, float maxValue )
{
    if ( defaultValue < minValue || defaultValue > maxValue )
    {
        throw "default value out of range";
    }

    m_default = defaultValue;
    m_min     = minValue;
    m_max     = maxValue;
}


/* 0x004238d0 */
Value *TypeFloat::CreateDefaultValue( Variable *variable )
{
    return new ValueFloat( variable );
}


/* 0x00423930 */
TypeFloat *TypeFloat::CastTypeFloat( void )
{
    return this;
}

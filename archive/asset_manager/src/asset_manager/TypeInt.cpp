/* Original: e:\trees\asset_manager\asset_manager\TypeInt.cpp */

#include "parser.h"
#include "assertive.h"


/* 0x00423970 */
TypeInt::TypeInt( int defaultValue, int minValue, int maxValue )
{
    if ( defaultValue < minValue || defaultValue > maxValue )
    {
        throw "default value out of range";
    }

    m_max     = maxValue;
    m_default = defaultValue;
    m_min     = minValue;
}


/* 0x004239f0 */
Value *TypeInt::CreateDefaultValue( Variable *variable )
{
    return new ValueInt( variable );
}


/* 0x00423a50 */
TypeInt *TypeInt::CastTypeInteger( void )
{
    return this;
}

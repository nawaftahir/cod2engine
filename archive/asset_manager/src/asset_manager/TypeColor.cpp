/* Original: e:\trees\asset_manager\asset_manager\TypeColor.cpp */

#include "parser.h"
#include "assertive.h"


/* 0x00423340 */
TypeColor::TypeColor( float red, float green, float blue, float alpha )
{
    if ( 0.0f > red || 1.0f < red )
    {
        throw "red value must be in the range 0 to 1";
    }

    if ( 0.0f > green || 1.0f < green )
    {
        throw "green value must be in the range 0 to 1";
    }

    if ( 0.0f > blue || 1.0f < blue )
    {
        throw "blue value must be in the range 0 to 1";
    }

    if ( 0.0f > alpha || 1.0f < alpha )
    {
        throw "alpha value must be in the range 0 to 1";
    }

    m_default[0] = red;
    m_default[1] = green;
    m_default[2] = blue;
    m_default[3] = alpha;
}


/* 0x004234a0 */
Value *TypeColor::CreateDefaultValue( Variable *variable )
{
    return new ValueColor( variable );
}


/* 0x00423500 */
TypeColor *TypeColor::CastTypeColor( void )
{
    return this;
}

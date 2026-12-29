#include "TypeInteger.h"
#include "ValueInteger.h"


TypeInteger::TypeInteger( int defaultValue, int minValue, int maxValue )
{
    if ( defaultValue < minValue || defaultValue > maxValue )
    {
        throw "default value out of range";
    }

    m_default = defaultValue;
    m_min     = minValue;
    m_max     = maxValue;
}


Value *TypeInteger::CreateDefaultValue( Variable *variable )
{
    return new ValueInteger( variable );
}


TypeInteger *TypeInteger::CastTypeInteger( void )
{
    return this;
}

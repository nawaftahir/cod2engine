#include "TypeFloat.h"
#include "ValueFloat.h"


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


Value *TypeFloat::CreateDefaultValue( Variable *variable )
{
    return new ValueFloat( variable );
}


TypeFloat *TypeFloat::CastTypeFloat( void )
{
    return this;
}

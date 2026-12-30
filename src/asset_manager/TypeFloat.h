#ifndef TYPEFLOAT_H
#define TYPEFLOAT_H

#include "Type.h"


class TypeFloat : public Type
{
public:
    TypeFloat( float defaultValue, float minValue, float maxValue );
    virtual Value      *CreateDefaultValue( Variable *variable );
    virtual TypeFloat  *CastTypeFloat( void );

    float GetMin( void ) { return m_min; }
    float GetMax( void ) { return m_max; }

    float m_min;
    float m_max;
    float m_default;
};

#endif

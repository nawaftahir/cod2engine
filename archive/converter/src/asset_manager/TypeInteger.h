#ifndef TYPEINTEGER_H
#define TYPEINTEGER_H

#include "Type.h"


class TypeInteger : public Type
{
public:
    TypeInteger( int defaultValue, int minValue, int maxValue );
    virtual Value        *CreateDefaultValue( Variable *variable );
    virtual TypeInteger  *CastTypeInteger( void );

    int GetMin( void ) { return m_min; }
    int GetMax( void ) { return m_max; }

    int m_min;
    int m_max;
    int m_default;
};

#endif

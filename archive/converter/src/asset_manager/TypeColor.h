#ifndef TYPECOLOR_H
#define TYPECOLOR_H

#include "Type.h"


class TypeColor : public Type
{
public:
    TypeColor( float red, float green, float blue, float alpha );
    virtual Value      *CreateDefaultValue( Variable *variable );
    virtual TypeColor  *CastTypeColor( void );

    float m_default[4];
};

#endif

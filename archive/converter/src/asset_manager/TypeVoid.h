#ifndef TYPEVOID_H
#define TYPEVOID_H

#include "Type.h"


class TypeVoid : public Type
{
public:
    TypeVoid();
    virtual Value     *CreateDefaultValue( Variable *variable );
    virtual TypeVoid  *CastTypeVoid( void );
};

#endif

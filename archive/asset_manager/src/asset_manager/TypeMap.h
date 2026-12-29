#ifndef TYPEMAP_H
#define TYPEMAP_H

#include "Type.h"


class TypeMap : public Type
{
public:
    TypeMap();
    TypeMap( Type *valueType );
    virtual Value    *CreateDefaultValue( Variable *variable );
    virtual TypeMap  *CastTypeMap( void );

    Type *m_type;
};

#endif

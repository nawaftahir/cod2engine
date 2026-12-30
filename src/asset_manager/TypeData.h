#ifndef TYPEDATA_H
#define TYPEDATA_H

#include "Type.h"


class TypeData : public Type
{
public:
    TypeData();
    virtual Value     *CreateDefaultValue( Variable *variable );
    virtual TypeData  *CastTypeData( void );
};

#endif

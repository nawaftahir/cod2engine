#ifndef TYPEENUM_H
#define TYPEENUM_H

#include <string>

#include "Type.h"


class TypeEnum : public Type
{
public:
    TypeEnum( const char **valueNames, int numValues );
    virtual ~TypeEnum();
    virtual Value     *CreateDefaultValue( Variable *variable );
    virtual TypeEnum  *CastTypeEnum( void );

    std::string  *m_values;
    int           m_count;
};

#endif

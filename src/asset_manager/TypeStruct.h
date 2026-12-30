#ifndef TYPESTRUCT_H
#define TYPESTRUCT_H

#include <string>
#include <map>

#include "Type.h"


class TypeStruct : public Type
{
public:
    TypeStruct();
    virtual Value       *CreateDefaultValue( Variable *variable );
    virtual TypeStruct  *CastTypeStruct( void );

    std::map< std::string, Type * > m_members;
};

#endif

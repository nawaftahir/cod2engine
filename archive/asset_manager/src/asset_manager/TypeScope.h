#ifndef TYPESCOPE_H
#define TYPESCOPE_H

#include "Type.h"

class VariableList;


class TypeScope : public Type
{
public:
    TypeScope( VariableList *scope );
    virtual Value *CreateDefaultValue( Variable *variable );

    VariableList *m_scope;
};

#endif

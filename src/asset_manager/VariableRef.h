#ifndef VARIABLEREF_H
#define VARIABLEREF_H

#include "Variable.h"

class VariableRef : public VariableIndirect
{
public:
    VariableRef( Variable *mapVar, Variable *selVar );
    virtual ~VariableRef();
    virtual void Updated( void );
    virtual void ValueUpdated( Variable *value );
    virtual void ValueDestroyed( Variable *value );

    Variable *m_mapVar;
    Variable *m_selVar;
};

#endif

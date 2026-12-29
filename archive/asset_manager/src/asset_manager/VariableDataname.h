#ifndef VARIABLEDATANAME_H
#define VARIABLEDATANAME_H

#include "Variable.h"


/* Holds the type name of a data variable. */
class VariableDataname : public VariableIndirect
{
public:
    VariableDataname( Variable *dataVar );
    virtual ~VariableDataname();
    virtual void Updated( void );
    virtual void ValueUpdated( Variable *value );
    virtual void ValueDestroyed( Variable *value );

    Variable *m_dataVar;
};

#endif

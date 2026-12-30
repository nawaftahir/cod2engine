#ifndef OPEQUALITY_H
#define OPEQUALITY_H

#include "Variable.h"


class OpEquality : public TempVariable
{
public:
    OpEquality( Variable *var1, Variable *var2 );
    virtual ~OpEquality();
    virtual void Updated( void );
    virtual void ValueUpdated( Variable *value );

    Variable *m_var1;
    Variable *m_var2;
};

#endif

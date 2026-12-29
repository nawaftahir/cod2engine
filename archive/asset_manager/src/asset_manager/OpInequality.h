#ifndef OPINEQUALITY_H
#define OPINEQUALITY_H

#include "Variable.h"


class OpInequality : public TempVariable
{
public:
    OpInequality( Variable *var1, Variable *var2 );
    virtual ~OpInequality();
    virtual void Updated( void );
    virtual void ValueUpdated( Variable *value );

    Variable *m_var1;
    Variable *m_var2;
};

#endif

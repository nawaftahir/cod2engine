#ifndef OPLOGICALOR_H
#define OPLOGICALOR_H

#include "Variable.h"


class OpLogicalOr : public TempVariable
{
public:
    OpLogicalOr( Variable *var1, Variable *var2 );
    virtual ~OpLogicalOr();
    virtual void Updated( void );
    virtual void ValueUpdated( Variable *value );

    Variable *m_var1;
    Variable *m_var2;
    Value    *m_result;
};

#endif

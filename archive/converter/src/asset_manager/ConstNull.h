#ifndef CONSTNULL_H
#define CONSTNULL_H

#include "Variable.h"


/* The NULL of an expression. */
class ConstNull : public Variable
{
public:
    ConstNull();
    virtual void ValueUpdated( Variable *variable );
    virtual void Updated( void );
};

#endif

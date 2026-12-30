#ifndef VALUESTRUCT_H
#define VALUESTRUCT_H

#include "Value.h"
#include "Variable.h"


class ValueStruct : public Value
{
public:
    ValueStruct( Variable *variable );
    virtual std::string        toScript( int indent );
    virtual bool               fromScript( char **text );
    virtual void               fromString( std::string value );
    virtual void               InitValues( Variable *variable );
    virtual VariableListBase  *GetList( void );

    void CopyFrom( ValueStruct *value );

    VariableList m_list;
};

#endif

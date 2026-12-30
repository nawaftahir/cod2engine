#ifndef VALUE_H
#define VALUE_H

#include <string>

#include "assertive.h"

class Command;
class Variable;
class VariableListBase;


class Value
{
public:
    Value( Variable *variable );
    virtual ~Value();
    virtual std::string        toScript( int indent ) = 0;
    virtual bool               fromScript( char **text ) = 0;
    virtual void               fromString( std::string value ) = 0;
    virtual void               ProcessEvent( Command *command, Variable *variable );
    virtual std::string        CastString( void );
    virtual void               InitValues( Variable *variable );
    virtual void               Updated( void );
    virtual VariableListBase  *GetList( void )
    {
#line 31
        assertmsg( false, "bad type" );
        return 0;
    }

#ifndef CONVERTER
    void SetScopeModified( void );

#endif
    Variable *m_parent;
};

#endif

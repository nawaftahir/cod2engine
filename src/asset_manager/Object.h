#ifndef OBJECT_H
#define OBJECT_H

#include <string>
#include <vector>
#ifndef CONVERTER
#include <map>
#endif

class Variable;

class Command
{
public:
    std::string                name;
    std::vector< Variable * >  params;
};


#ifndef CONVERTER
class ObjectInfo;

typedef std::map< std::string, std::vector< ObjectInfo * > * > eventTable_t;


#endif
class Object
{
public:
    virtual void ProcessEvent( Command *command ) = 0;
#ifndef CONVERTER

    ObjectInfo *AddEvent( eventTable_t *eventTable, std::string name );
#endif
};

class ObjectInfo
{
public:
    ObjectInfo( Object *object );
    void Process( void );

    Object                    *m_object;
    std::vector< Command * >   m_commands;
};
#ifndef CONVERTER

void FireEvent( eventTable_t *eventTable, std::string name );
#endif

#endif

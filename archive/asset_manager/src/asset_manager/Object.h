#ifndef OBJECT_H
#define OBJECT_H

#include <string>
#include <vector>
#include <map>

class Variable;


/* A command from a def file and its parameters. */
class Command
{
public:
    std::string                name;
    std::vector< Variable * >  params;
};


class ObjectInfo;

/* The commands of a def file by the name of the event that sends them. */
typedef std::map< std::string, std::vector< ObjectInfo * > * > eventTable_t;


/* Anything that a def file can send commands to. */
class Object
{
public:
    virtual void ProcessEvent( Command *command ) = 0;

    ObjectInfo *AddEvent( eventTable_t *eventTable, std::string name );
};


/* The commands for one object. */
class ObjectInfo
{
public:
    ObjectInfo( Object *object );
    void Process( void );

    Object                    *m_object;
    std::vector< Command * >   m_commands;
};

void FireEvent( eventTable_t *eventTable, std::string name );

#endif

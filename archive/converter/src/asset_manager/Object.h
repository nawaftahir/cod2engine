#ifndef OBJECT_H
#define OBJECT_H

#include <string>
#include <vector>

class Variable;


/* A command from a def file and its parameters. */
class Command
{
public:
    std::string                name;
    std::vector< Variable * >  params;
};


/* Anything that a def file can send commands to. */
class Object
{
public:
    virtual void ProcessEvent( Command *command ) = 0;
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

#endif

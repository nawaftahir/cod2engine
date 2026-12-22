/* Header name from Object.cpp. */

#ifndef OBJECT_H
#define OBJECT_H

#include <string>
#include <vector>
#include <map>

class Variable;


/* A command from a resdef file. Class name unknown, members from the ValueMap.cpp asserts. */
class Command
{
public:
    std::string             name;       /* +0x00 */
    std::vector<Variable *> params;     /* +0x1c */
};


class Event;

typedef std::map< std::string, std::vector< Event * > * > eventTable_t;


/* Something that can receive a command from a resdef file. Class name from .\Object.cpp. */
class Object
{
public:
    virtual void HandleEvent( Command *command ) = 0;

    Event *AddEvent( eventTable_t *eventTable, std::string name );
};


/* The commands an object runs on a named event. Class name unknown, "eventTable" is from the asserts. */
class Event
{
public:
    Event( Object *object );
    void Fire( void );

    Object                  *m_object;      /* +0x00 */
    std::vector<Command *>   m_commands;    /* +0x04 */
};

void FireEvent( eventTable_t *eventTable, std::string name );

#endif

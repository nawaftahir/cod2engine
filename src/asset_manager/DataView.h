#ifndef DATAVIEW_H
#define DATAVIEW_H

#include "Component.h"

class ValueData;

class DataView : public ValueComponent
{
public:
    DataView();
    virtual void          ValueUpdated( Variable *source );
    virtual void          ChildRemoved( Component *child );
    virtual bool          IsVisible( void );
    virtual eventTable_t *GetEventTable( void );
    virtual bool          NeedsRedraw( void ) { return false; } // original name unknown
    virtual ~DataView();
    virtual CSize         GetExtents( void );
    virtual void          Update( void );

    std::string  m_fileName;
    ValueData   *m_data;
    Component   *m_component;
};

#endif

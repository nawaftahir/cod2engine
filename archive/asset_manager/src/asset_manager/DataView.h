/* Original: e:\trees\asset_manager\asset_manager\DataView.h (name from .\DataView.cpp) */

#ifndef DATAVIEW_H
#define DATAVIEW_H

#include "Component.h"

/* Shows the dialog of the file a data variable points to. */
class DataView : public ValueComponent
{
public:
    DataView();
    virtual void          OnChange( Variable *source );
    virtual void          ChildRemoved( Component *child );
    virtual bool          IsVisible( void );
    virtual eventTable_t *GetEventTable( void );
    virtual bool          NeedsRedraw( void ) { return false; }
    virtual ~DataView();
    virtual CSize         GetExtents( void );
    virtual void          Update( void );

    std::string  m_fileName;                /* +0x4c */
    ValueData   *m_data;                    /* +0x68 */
    Component   *m_component;               /* +0x6c */
};

#endif

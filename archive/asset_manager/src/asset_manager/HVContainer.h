#ifndef HVCONTAINER_H
#define HVCONTAINER_H

#include "Component.h"

#define MAX_CHILDREN        1000

/* Lays out its children in a row or a column. */
class HVContainer : public Component
{
public:
    HVContainer( Component **children, bool horizontal );
    virtual void  ProcessEvent( Command *command );
    virtual void  ChildRemoved( Component *child );
    virtual bool  NeedsRedraw( void ) { return false; }
    virtual ~HVContainer();
    virtual CSize GetExtents( void );
    virtual void  Update( void );

    void AddChild( Component *c );
    void AddChildren( Component **children );

    bool         m_horizontal;
    CButton     *m_pGroupBox;
    std::string  m_title;
    bool         m_hasGroupBox;
    Component   *m_children[MAX_CHILDREN];
    int          m_numChildren;
};

#endif

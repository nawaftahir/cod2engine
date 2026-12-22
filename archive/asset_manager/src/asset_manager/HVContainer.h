/* Original: e:\trees\asset_manager\asset_manager\HVContainer.h (name from .\HVContainer.cpp) */

#ifndef HVCONTAINER_H
#define HVCONTAINER_H

#include "Component.h"

#define MAX_CHILDREN        1000

/* Lays out its children in a row or a column. */
class HVContainer : public Component
{
public:
    HVContainer( Component **children, bool horizontal );
    virtual void  HandleEvent( Command *command );
    virtual void  ChildRemoved( Component *child );
    virtual bool  NeedsRedraw( void ) { return false; }
    virtual ~HVContainer();
    virtual CSize GetExtents( void );
    virtual void  Update( void );

    void AddChild( Component *c );
    void AddChildren( Component **children );

    bool         m_horizontal;              /* +0x48 */
    CButton     *m_pGroupBox;               /* +0x4c */
    std::string  m_title;                   /* +0x50 */
    bool         m_hasGroupBox;             /* +0x6c */
    Component   *m_children[MAX_CHILDREN];  /* +0x70 */
    int          m_numChildren;             /* +0x1010 */
};

#endif

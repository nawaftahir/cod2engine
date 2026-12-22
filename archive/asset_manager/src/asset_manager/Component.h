/* Original: e:\trees\asset_manager\asset_manager\Component.h */

#ifndef COMPONENT_H
#define COMPONENT_H

#include <afxwin.h>
#include <afxcmn.h>

#include "parser.h"

/* A control of a resdef dialog. Member names from the Component.cpp asserts, methods named by use. */
class Component : public VariableListener, public Object
{
public:
    Component();
    virtual void HandleEvent( Command *command );
    virtual void OnChange( Variable *variable );
    virtual void OnDestroy( Variable *variable );
    virtual void ChildRemoved( Component *child )
    {
#line 21 "e:\\trees\\asset_manager\\asset_manager\\Component.h"
        assertmsg( false, "ChildRemoved called" );
    }
    virtual bool          IsVisible( void );
    virtual eventTable_t *GetEventTable( void );
    virtual bool          NeedsRedraw( void ) { return true; }
    virtual ~Component();
    virtual CSize         GetExtents( void ) = 0;
    virtual void          Update( void ) = 0;

    void        SetParent( Component *parent );
    void        SetPos( CPoint pos );
    void        SetHead( void );
    void        ClearHead( void );
    static void UpdateLayout( void );

    static Component *m_Head;               /* 0x00449f74 */

    Component   *m_Parent;                  /* +0x08 */
    CPoint       m_pos;                     /* +0x0c */
    int          m_width;                   /* +0x14 */
    int          m_height;                  /* +0x18 */
    std::string  m_tooltip;                 /* +0x1c */
    Variable    *m_VisibilityVariable;      /* +0x38 */
    bool         m_visible;                 /* +0x3c */
    CSize        m_extents;                 /* +0x40 */
};


/* A component that shows one variable. Class name unknown. */
class ValueComponent : public Component
{
public:
    ValueComponent();
    virtual void OnDestroy( Variable *variable );
    virtual bool IsVisible( void );
    virtual ~ValueComponent();
    virtual void SetValue( Variable *variable );

    Variable *m_value;                      /* +0x48 */
};


/* A component with a label on its left side. Class name unknown. */
class LabelComponent : public ValueComponent
{
public:
    LabelComponent();
    virtual void HandleEvent( Command *command );
    virtual void SetValue( Variable *variable );

    std::string GetLabel( void );

    std::string m_name;                     /* +0x4c */
    std::string m_label;                    /* +0x68 */
    bool        m_hasLabel;                 /* +0x84 */
    int         m_labelWidth;               /* +0x88 */
};


extern CScrollView  *g_mainWnd;             /* 0x0044e1ec */
extern CToolTipCtrl  g_tooltipCtrl;             /* 0x0044df88 */

#endif

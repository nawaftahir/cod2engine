#ifndef COMPONENT_H
#define COMPONENT_H

#include <afxwin.h>
#include <afxcmn.h>

#include "Variable.h"
#include "assertive.h"

/* A control of a resdef dialog. Member names from the Component.cpp asserts, methods named by use. */
class Component : public ValueListener, public Object
{
public:
    Component();
    virtual void ProcessEvent( Command *command );
    virtual void ValueUpdated( Variable *variable );
    virtual void ValueDestroyed( Variable *variable );
    virtual void ChildRemoved( Component *child )
    {
#line 21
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

    static Component *m_Head;

    Component   *m_Parent;
    CPoint       m_pos;
    int          m_width;
    int          m_height;
    std::string  m_tooltip;
    Variable    *m_VisibilityVariable;
    bool         m_visible;
    CSize        m_extents;
};


/* A component that shows one variable. Class name unknown. */
class ValueComponent : public Component
{
public:
    ValueComponent();
    virtual void ValueDestroyed( Variable *variable );
    virtual bool IsVisible( void );
    virtual ~ValueComponent();
    virtual void SetValue( Variable *variable );

    Variable *m_value;
};


/* A component with a label on its left side. Class name unknown. */
class LabelComponent : public ValueComponent
{
public:
    LabelComponent();
    virtual void ProcessEvent( Command *command );
    virtual void SetValue( Variable *variable );

    std::string GetLabel( void );

    std::string m_name;
    std::string m_label;
    bool        m_hasLabel;
    int         m_labelWidth;
};


extern CScrollView  *g_mainWnd;
extern CToolTipCtrl  g_tooltipCtrl;

#endif

#ifndef BUTTON_H
#define BUTTON_H

#include "Component.h"

#define MAX_BUTTON          1000
#define IDC_BUTTON_START    14000
#define IDC_BUTTON_END      14999

class Button : public ValueComponent
{
public:
    Button( std::string text, std::string event );
    virtual void  ProcessEvent( Command *command );
    virtual ~Button();
    virtual CSize GetExtents( void );
    virtual bool  IsVisible( void );
    virtual void  Update( void );

    void        SetText( std::string text );
    void        Clicked( void );
    static void Clicked( int i );
    static void Init( void );

    static Button *list[MAX_BUTTON];

    CButton     *m_pButton;
    std::string  m_text;
    std::string  m_event;
    int          m_iIndex;
};

#endif

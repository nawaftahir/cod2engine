/* Original: e:\trees\asset_manager\asset_manager\Button.h (name from .\Button.cpp) */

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
    virtual void  HandleEvent( Command *command );
    virtual ~Button();
    virtual CSize GetExtents( void );
    virtual bool  IsVisible( void );
    virtual void  Update( void );

    void        SetText( std::string text );
    void        Clicked( void );
    static void Clicked( int i );
    static void Init( void );

    static Button *list[MAX_BUTTON];        /* 0x00447040 */

    CButton     *m_pButton;                 /* +0x4c */
    std::string  m_text;                    /* +0x50 */
    std::string  m_event;                   /* +0x6c */
    int          m_iIndex;                  /* +0x88 */
};

#endif

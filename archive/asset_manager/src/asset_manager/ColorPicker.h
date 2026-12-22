/* Original: e:\trees\asset_manager\asset_manager\ColorPicker.h (name from .\ColorPicker.cpp) */

#ifndef COLORPICKER_H
#define COLORPICKER_H

#include "Component.h"

#define MAX_COLORPICKER         1000
#define IDC_COLORPICKER_START   16000
#define IDC_COLORPICKER_END     16999

/* An edit box filled with one color. Class name unknown. */
class CColorEdit : public CEdit
{
public:
    CColorEdit();
    virtual ~CColorEdit();

    void SetColor( COLORREF color );

    afx_msg HBRUSH CtlColor( CDC *pDC, UINT nCtlColor );
    DECLARE_MESSAGE_MAP()

    CBrush *m_brush;                        /* +0x54 */
};


class ColorPicker : public LabelComponent
{
public:
    ColorPicker();
    virtual void  OnChange( Variable *variable );
    virtual ~ColorPicker();
    virtual CSize GetExtents( void );
    virtual void  Update( void );

    void        Clicked( void );
    static void Clicked( int i );
    static void Init( void );

    static ColorPicker *list[MAX_COLORPICKER];  /* 0x00448fb8 */

    CColorEdit *m_pPreview;                 /* +0x8c */
    CButton    *m_pButton;                  /* +0x90 */
    int         m_iIndex;                   /* +0x94 */
};

#endif

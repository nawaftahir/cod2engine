#ifndef UI_UTILS_H
#define UI_UTILS_H

int Net_LocalClientNum(void);

inline int Window_GetDynamicFlags(Window *w)
{
    return w->dynamicFlags[Net_LocalClientNum()];
}

inline int Window_GetOffsetTime(Window *w)
{
    return w->offsetTime[0];
}

inline UiRectangle *Window_GetRectClient(Window *w)
{
    return &w->rectClient[0];
}

inline UiRectangle *Window_GetRectEffects0(Window *w)
{
    return &w->rectEffects0[0];
}

inline UiRectangle *Window_GetRectEffects1(Window *w)
{
    return &w->rectEffects1[0];
}

inline int Window_GetStaticFlags(Window *w)
{
    return w->staticFlags;
}

inline int Menu_GetCursorItem(menuDef_t *menu)
{
    return menu->cursorItem[0];
}

inline UiRectangle *Item_GetTextRect(itemDef_t *item)
{
    return &item->textRect[Net_LocalClientNum()];
}

inline int Item_GetCursorPos(itemDef_t *item)
{
    return item->cursorPos[0];
}

inline int ListBox_GetCursorPos(listBoxDef_s *listPtr)
{
    return listPtr->cursorPos[0];
}

inline int ListBox_GetStartPos(listBoxDef_s *listPtr)
{
    return listPtr->startPos[0];
}

inline int ListBox_GetEndPos(listBoxDef_s *listPtr)
{
    return listPtr->endPos[0];
}

inline bool Window_IsHorizontal(Window *w)
{
    return ((unsigned int)Window_GetStaticFlags(w) >> 21) & 1;
}

inline bool Window_IsVisible(Window *w)
{
    return (Window_GetDynamicFlags(w) & 4) != 0;
}

inline bool Window_HasFocus(Window *w)
{
    if (!Window_IsVisible(w))
        return false;
    return (Window_GetDynamicFlags(w) & 2) != 0;
}

#endif

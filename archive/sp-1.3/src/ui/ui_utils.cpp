#include <ctype.h>
#include "ui_local.h"
#include "ui_utils.h"
#include <string.h>
#include <stdlib.h>

extern const char *Dvar_GetVariantString(const char *dvarName);
extern "C" void I_strncat(char *dest, int destSize, const char *src);
extern "C" int I_stricmp(const char *s1, const char *s2);
extern qboolean String_Parse(const char **p, char *out, int outSize);
extern "C" char *Com_ParseOnLine( const char *( *data_p ) );
extern void *Hunk_AllocAlignInternal(int size, int alignment);
extern void *Hunk_AllocLowAlignInternal(int size, int alignment);
extern void Com_Printf(const char *fmt, ...);

/* The menu string pool must persist for the whole UI lifetime. On x64 it was
 * being allocated from the HIGH hunk, which the menu-load path churns (temp
 * allocations / mark rollbacks), so freshly-added stringDef nodes had their
 * 8-byte str field clobbered and later lookups crashed. Put the pool in the
 * LOW permanent hunk on x64 (x86 keeps its original high-hunk behavior). */
#if defined(COD2_X64)
#define STRPOOL_ALLOC(sz, al) Hunk_AllocLowAlignInternal((sz), (al))
#else
#define STRPOOL_ALLOC(sz, al) Hunk_AllocAlignInternal((sz), (al))
#endif

static stringDef_t *g_strHandle[2048];

void Window_SetStaticFlags(Window *w, const int flags);
qboolean Item_EnableShowViaDvar(const itemDef_t *item, int flag);
qboolean Item_IsEditFieldDef(itemDef_t *item);
listBoxDef_s *Item_GetListBoxDef(itemDef_t *item);
multiDef_s *Item_GetMultiDef(itemDef_t *item);
void *UI_Alloc(int size, int alignment);
void String_Init(void);
qboolean Int_Parse(const char **p, int *i);
qboolean Float_Parse(const char **p, float *f);
void Window_SetOffsetTime(Window *w, int offsetTime);
void Window_SetRect(Window *w, const rectDef_s *rect);
void Window_SetRectClient(Window *w, const rectDef_s *rectClient);
void Window_SetRectEffects0(Window *w, const rectDef_s *rectEffects0);
void Window_SetRectEffects1(Window *w, const rectDef_s *rectEffects1);
void Window_SetDynamicFlags(Window *w, const int flags);
void Menu_SetCursorItem(menuDef_t *menu, int cursorItem);
void Item_SetTextRect(itemDef_t *item, const rectDef_t *textRect);
void Item_SetCursorPos(itemDef_t *item, int cursorPos);
int Item_GetCursorPosOffset(const itemDef_t *item, const char *text, int delta);
void ListBox_SetCursorPos(listBoxDef_s *listBox, int cursorPos);
void ListBox_SetStartPos(listBoxDef_s *listBox, int startPos);
void ListBox_SetEndPos(listBoxDef_s *listBox, int endPos);
byte ListBox_HasValidCursorPos(const listBoxDef_s *listBox);
void Window_AddDynamicFlags(Window *w, const int newFlags);
void Window_RemoveDynamicFlags(Window *w, const int newFlags);
editFieldDef_s *Item_GetEditFieldDef(itemDef_t *item);
const char *String_Alloc(const char *p);
void Item_SetScreenCoords(itemDef_t *item, float x, float y, int horzAlign, int vertAlign);
void Menu_UpdatePosition(menuDef_t *menu);
qboolean Rect_Parse(const char **p, rectDef_t *r);

// Q_IsColorString plus the CoD2 digit check.
#define I_IsColorString(p) ((p) && *(p) == '^' && *((p) + 1) && *((p) + 1) != '^' && *((p) + 1) >= '0' && *((p) + 1) <= '9')

#ifdef COD2SP
void Window_SetOffsetTime(Window *w, int offsetTime)
{
    w->offsetTime[0] = offsetTime;
}

void Window_SetRect(Window *w, const rectDef_s *rect)
{
    w->rect[0] = *rect;
}

#endif // COD2SP
void Window_SetRectClient(Window *w, const rectDef_s *rectClient)
{
    w->rectClient[0] = *rectClient;
}

void Window_SetRectEffects0(Window *w, const rectDef_s *rectEffects0)
{
    w->rectEffects0[0] = *rectEffects0;
}

void Window_SetRectEffects1(Window *w, const rectDef_s *rectEffects1)
{
    w->rectEffects1[0] = *rectEffects1;
}

void Window_SetDynamicFlags(Window *w, const int flags)
{
    w->dynamicFlags[Net_LocalClientNum()] = flags;
}

void Window_AddDynamicFlags(Window *w, const int newFlags)
{
    int flags;

    flags = Window_GetDynamicFlags(w);
    Window_SetDynamicFlags(w, flags | newFlags);
}

void Window_RemoveDynamicFlags(Window *w, const int newFlags)
{
    int flags;
    int modifiedFlags;

    flags = Window_GetDynamicFlags(w);
    modifiedFlags = newFlags;
    if (modifiedFlags & 4)
        modifiedFlags |= 2;

    Window_SetDynamicFlags(w, flags & ~modifiedFlags);
}

void Window_SetStaticFlags(Window *w, const int flags)
{
    w->staticFlags = flags;
}
void Menu_SetCursorItem(menuDef_t *menu, int cursorItem)
{
    menu->cursorItem[0] = cursorItem;
}

int Item_CanFocus(const itemDef_t *item);

#ifdef COD2SP
// unreferenced, name unknown: item to the left of the cursor item
#else // !COD2SP
extern uiInfo_t *uiInfo;

// Unused; original name unknown. Item to the left of the cursor item.
#endif // COD2SP
bool Menu_HasItemLeft(menuDef_t *menu)
{
    const itemDef_t *cur;
    const itemDef_t *item;
    float y;
    int i;
    int cursorItem;

    cursorItem = menu->cursorItem[0];
    if (cursorItem < 0 || cursorItem >= menu->itemCount)
        return 0;
    cur = menu->items[cursorItem];
    y = cur->window.rect[0].h * 0.5f + cur->window.rect[0].y;
    i = cursorItem - 1;
    while (i >= 0) {
        if (Item_CanFocus(menu->items[i])) {
            item = menu->items[i];
            if (y > item->window.rect[0].y
                && item->window.rect[0].h + item->window.rect[0].y > y
                && item->window.rect[0].x < cur->window.rect[0].x)
                return 1;
            return 0;
        }
        i--;
    }
    return 0;
}

#ifdef COD2SP
// unreferenced, name unknown: item to the right of the cursor item
#else // !COD2SP
// Unused; original name unknown. Item to the right of the cursor item.
#endif // COD2SP
bool Menu_HasItemRight(menuDef_t *menu)
{
    const itemDef_t *cur;
    const itemDef_t *item;
    float y;
    int i;
    int cursorItem;

    cursorItem = menu->cursorItem[0];
    if (cursorItem < 0 || cursorItem >= menu->itemCount)
        return 0;
    cur = menu->items[cursorItem];
    y = cur->window.rect[0].h * 0.5f + cur->window.rect[0].y;
    i = cursorItem + 1;
    while (i < menu->itemCount) {
        if (Item_CanFocus(menu->items[i])) {
            item = menu->items[i];
            if (y > item->window.rect[0].y
                && item->window.rect[0].h + item->window.rect[0].y > y
                && item->window.rect[0].x > cur->window.rect[0].x)
                return 1;
            return 0;
        }
        i++;
    }
    return 0;
}

#ifdef COD2SP
// unreferenced, name unknown (Item_SetFocus checks)
#else // !COD2SP
// Unused; original name unknown. Item_SetFocus checks.
#endif // COD2SP
int Item_CanFocus(const itemDef_t *item)
{
    if (!item || (item->window.staticFlags & 0x100000) || !Window_IsVisible((Window *)&item->window))
        return 0;
    if ((item->dvarFlags & 3) && !Item_EnableShowViaDvar(item, 1))
        return 0;
    if ((item->dvarFlags & 0xc) && !Item_EnableShowViaDvar(item, 4))
        return 0;
    return 1;
}

qboolean Item_EnableShowViaDvar(const itemDef_t *item, int flag)
{
    char script[1024];
    char val[1024];
    const char *testValue;
    const char *p;

    memset(script, 0, 1024);

    if (item && item->enableDvar && *item->enableDvar && item->dvarTest && *item->dvarTest) {
        testValue = Dvar_GetVariantString(item->dvarTest);

        I_strncat(script, 1024, item->enableDvar);
        p = script;

        while (String_Parse(&p, val, 1024)) {
            if (val[0] == ';' && val[1] == '\0')
                continue;

            if (item->dvarFlags & flag) {
                if (I_stricmp(testValue, val) == 0)
                    return 1;
            } else {
                if (I_stricmp(testValue, val) == 0)
                    return 0;
            }
        }

        return (item->dvarFlags & flag) == 0;
    }

    return 1;
}

void Item_SetTextRect(itemDef_t *item, const rectDef_t *textRect)
{
    item->textRect[0] = *textRect;
}

void Item_SetCursorPos(itemDef_t *item, int cursorPos)
{
    item->cursorPos[0] = cursorPos;
}

int Item_GetCursorPosOffset(const itemDef_t *item, const char *text, int delta)
{
    int pos;

    pos = item->cursorPos[0];
    if (delta <= 0) {
        while (pos) {
            if (!delta)
                break;
            if (pos >= 2 && I_IsColorString(&text[pos - 2])) {
                pos -= 2;
            } else {
                pos--;
                delta++;
            }
        }
    } else {
        while (1) {
            while (I_IsColorString(&text[pos]))
                pos += 2;
            if (!text[pos] || !delta)
                break;
            pos++;
            delta--;
        }
    }

    return pos;
}

void ListBox_SetCursorPos(listBoxDef_s *listBox, int cursorPos)
{
    listBox->cursorPos[0] = cursorPos;
}

void ListBox_SetStartPos(listBoxDef_s *listBox, int startPos)
{
    listBox->startPos[0] = startPos;
}

void ListBox_SetEndPos(listBoxDef_s *listBox, int endPos)
{
    listBox->endPos[0] = endPos;
}

#ifndef COD2SP
#endif // COD2SP
byte ListBox_HasValidCursorPos(const listBoxDef_s *listBox)
{
    if (listBox->cursorPos[0] >= listBox->endPos[0])
        return false;
    return listBox->cursorPos[0] >= listBox->startPos[0];
}

void Item_SetScreenCoords(itemDef_t *item, float x, float y, int horzAlign, int vertAlign)
{
    rectDef_t newRect;
    const rectDef_t *textRect;

    if (item == NULL)
        return;

    if (item->window.border != 0) {
        x += item->window.borderSize;
        y += item->window.borderSize;
    }

    newRect = item->window.rect[0];
    newRect.x = item->window.rectClient[0].x + x;
    newRect.y = item->window.rectClient[0].y + y;
    newRect.w = item->window.rectClient[0].w;
    newRect.h = item->window.rectClient[0].h;

    if (item->window.rectClient[0].horzAlign != 0 || item->window.rectClient[0].vertAlign != 0) {
        newRect.horzAlign = item->window.rectClient[0].horzAlign;
        newRect.vertAlign = item->window.rectClient[0].vertAlign;
    } else {
        newRect.horzAlign = horzAlign;
        newRect.vertAlign = vertAlign;
    }
    item->window.rect[0] = newRect;

    textRect = &item->textRect[0];
    newRect = *textRect;
    newRect.w = 0;
    newRect.h = 0;
    Item_SetTextRect(item, &newRect);
}

void Menu_UpdatePosition(menuDef_t *menu)
{
    float x, y;
    int i;

    if (menu == NULL)
        return;

    x = menu->window.rect[0].x;
    y = menu->window.rect[0].y;

    if (menu->window.border != 0) {
        x += menu->window.borderSize;
        y += menu->window.borderSize;
    }

    for (i = 0; i < menu->itemCount; i++) {
        Item_SetScreenCoords(menu->items[i], x, y,
                             menu->window.rect[0].horzAlign, menu->window.rect[0].vertAlign);
    }
}

qboolean Item_IsEditFieldDef(itemDef_t *item)
{
    switch (item->dataType) {
    case 0:
    case 4:
    case 9:
    case 10:
    case 11:
    case 14:
    case 16:
    case 17:
    case 18:
        return 1;
    default:
        return 0;
    }
}

listBoxDef_s *Item_GetListBoxDef(itemDef_t *item)
{
    if (item->dataType == 6)
        return item->typeData.listBox;
    Com_Printf("^1Menu Error: Expecting type: ITEM_TYPE_LISTBOX\n");
    return NULL;
}

editFieldDef_s *Item_GetEditFieldDef(itemDef_t *item)
{

    switch (item->dataType) {
    case 0:
    case 4:
    case 9:
    case 10:
    case 11:
    case 14:
    case 16:
    case 17:
    case 18:
        return item->typeData.editField;
    }

    Com_Printf("^1Menu Error: Expecting type: ITEM_TYPE_EDITFIELD, ITEM_TYPE_NUMERICFIELD, ITEM_TYPE_DECIMALFIELD, ITEM_TYPE_VALIDFILEFIELD, ITEM_TYPE_UPREDITFIELD, ITEM_TYPE_YESNO, ITEM_TYPE_BIND, ITEM_TYPE_SLIDER, or ITEM_TYPE_TEXT\n");
    return NULL;
}

multiDef_s *Item_GetMultiDef(itemDef_t *item)
{
    return item->typeData.multi;
}

static long hashForString(const char *str)
{
    int i;
    int letter;
    long hash = 0;

    for (i = 0; str[i] != '\0'; ++i) {
        letter = tolower(str[i]);
        hash += (long)letter * (i + 119);
    }

    return hash & 2047;
}

void *UI_Alloc(int size, int alignment)
{
    return Hunk_AllocAlignInternal(size, alignment);
}

void String_Init(void)
{
    memset(g_strHandle, 0, sizeof(g_strHandle));
}

const char *String_Alloc(const char *p)
{
    static const char *staticNULL = "";
    long hash;
    char *str;
    stringDef_t *s;
    stringDef_t *last;
    stringDef_t *newDef;

    if (p == NULL)
        return NULL;

    if (*p == '\0')
        return staticNULL;

    hash = hashForString(p);

    s = g_strHandle[hash];
    while (s != NULL) {
        if (strcmp(p, s->str) == 0) {   /* was *(char**)(s+4): x86 stringDef_t.str offset */
            return s->str;
        }
        s = s->next;
    }

    str = (char *)STRPOOL_ALLOC(strlen(p) + 1, 1);
    strcpy(str, p);

    s = g_strHandle[hash];
    last = s;
    while (s != NULL && s->next) {
        last = s;
        s = s->next;
    }

    newDef = (stringDef_t *)STRPOOL_ALLOC((int)sizeof(stringDef_t), (int)sizeof(void *));
    newDef->next = 0;
    newDef->str = str;

    if (last != NULL) {
        last->next = newDef;
    } else {
        g_strHandle[hash] = newDef;
    }

    return str;
}

qboolean Int_Parse(const char **p, int *i)
{
    const char *token;

    token = Com_ParseOnLine(p);
    if (!token || *token == '\0')
        return 0;

    *i = atoi(token);
    return 1;
}

qboolean Float_Parse(const char **p, float *f)
{
    const char *token;

    token = Com_ParseOnLine(p);
    if (!token || *token == '\0')
        return 0;

    *f = (float)atof(token);
    return 1;
}

qboolean Rect_Parse(const char **p, rectDef_t *r)
{
    const char *token;

    token = Com_ParseOnLine(p);
    if (!token || *token == '\0')
        return 0;
    r->x = (float)atof(token);

    token = Com_ParseOnLine(p);
    if (!token || *token == '\0')
        return 0;
    r->y = (float)atof(token);

    token = Com_ParseOnLine(p);
    if (!token || *token == '\0')
        return 0;
    r->w = (float)atof(token);

    token = Com_ParseOnLine(p);
    if (!token || *token == '\0')
        return 0;
    r->h = (float)atof(token);

    return 1;
}


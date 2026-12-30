#include <ctype.h>
#include "client.h"

int g_console_field_width = 620;

const dvar_t *con_restricted;
static const dvar_t *con_boldgamemessagetime;
static const dvar_t *con_gamemessagetime;
static const dvar_t *con_minicontime;
static const dvar_t *con_miniconlines;
const dvar_t *con_typewriter_printspeed;
static const dvar_t *con_subtitleScale;
// Unused; original name unknown.
int conUnref17, conUnref40, marker_cl_console;
extern const vec4_t colorWhite;
extern field_t historyEditLines[];
extern clientActive_t * const cl;
extern ALIGNED(128) field_t g_consoleField;
/* dvar globals */
extern dvar_t *cl_paused;
extern const dvar_t *cl_noprint;

float g_console_char_height = 16.0f;

extern float ceilf(float x);
extern float floorf(float x);

extern void Field_Clear(field_t *field);
extern bool Dvar_GetBool(const char *dvarName);

extern char *CopyStringInternal(const char *in);
extern "C" void Z_FreeInternal( void *ptr );
extern unsigned char ColorIndex(unsigned char c);
extern int Cmd_Argc(void);
extern const char *Cmd_Argv( int arg );
extern void Com_Printf(const char *fmt, ...);
extern fileHandle_t FS_FOpenFileWrite(const char *filename);
extern int FS_Write(const void *buffer, int len, int h);
extern void FS_FCloseFile(fileHandle_t h);
extern "C" int I_strnicmp(const char *s1, const char *s2, int n);
extern "C" void I_strncpyz(char *dest, const char *src, int destsize);
extern void Cmd_TokenizeString(const char *text);
extern void Dvar_ForEach(void (*callback)(const char *));
extern void Cmd_ForEach(void (*callback)(const char *));
extern void Cmd_AddCommand(const char *name, void (*function)(void));
extern dvar_t *Dvar_RegisterVec4(const char *dvarName, float x, float y, float z, float w, float min, float max, unsigned short flags);
extern dvar_t *Dvar_RegisterFloat(const char *dvarName, float value, float min, float max, unsigned short flags);
extern dvar_t *Dvar_RegisterInt(const char *dvarName, int value, int min, int max, unsigned short flags);
dvar_t *Dvar_RegisterBool(const char *dvarName, bool value, unsigned short flags);
extern dvar_t* Dvar_FindVar(const char* dvarName);
extern bool Dvar_HasLatchedValue(const dvar_t *var);
extern const char *Dvar_DisplayableValue(const dvar_t *dvar);
extern const char *Dvar_DisplayableLatchedValue(const dvar_t *dvar);
extern const char *Dvar_DisplayableResetValue(const dvar_t *dvar);
extern const char *Dvar_GetVariantString(const char *dvarName);
extern const char *Dvar_DomainToString_GetLines(unsigned char type, DvarLimits domain, char *outBuffer, int outBufferLen, int *outLineCount);
extern void CalcScreenPlacement(float *xAdj, float *yAdj, float *xScale, float *yScale, int horzAlign, int vertAlign);
extern void CalcScreenX(float *x, int align);
extern void CalcScreenY(float *y, int align);
extern Font_s *UI_GetFontHandle(int fontEnum, float scale);
extern "C" char *va( const char *format, ... );
extern void Field_Draw(field_t *edit, int x, int y, qboolean showCursor);
extern void SCR_DrawSmallStringExt(int x, int y, const char *str, const float *color);
extern void SCR_DrawConsoleString(int x, int y, const short int *text, int len, const float *color);
extern int SEH_PrintStrlen(const char *str);
extern "C" const char *getBuildNumber(void);
extern int Sys_IsMainThread(void);
extern int Sys_Milliseconds(void);
extern void Com_StripExtension(const char *in, char *out);
#ifndef _WIN32
extern void qsort(void *base, int nmemb, int size, int (*compar)(const void *, const void *));
#endif
extern const char **Cmd_GetAutoCompleteFileList(const char *cmd, int *fileCount, int maxCount);
extern "C" void FS_FreeFileList(char **list, int count);
extern int strnicmp(const char *s1, const char *s2, size_t n);
extern void *__DefaultRuneLocale;
extern refexport_t re;
extern void CL_DrawText(const char *text, int maxChars, struct Font_s *font, float x, float y, int horzAlign, int vertAlign, float xScale, float yScale, const float *color, int style);
extern clientStatic_t cls;

static struct ConDrawInputGlob conDrawInputGlob;
static ALIGNED(128) struct Console con;
static const dvar_t *con_inputBoxColor;
static const dvar_t *con_inputHintBoxColor;
static const dvar_t *con_outputBarColor;
static const dvar_t *con_outputSliderColor;
static const dvar_t *con_outputWindowColor;
extern "C" int I_stricmp(const char *s1, const char *s2);

extern const vec4_t con_versionColor;
extern const vec4_t con_inputCommandMatchColor;
extern const vec4_t con_inputDvarMatchColor;
extern const vec4_t con_inputDvarValueColor;
extern const vec4_t con_inputDvarInactiveValueColor;
extern const vec4_t con_inputDvarInfoColor;

void Con_ToggleConsole_f(void);
void Con_Bottom(void);
static void Con_Dump_f(void);
void Con_Shutdown(void);
static void Con_ClearMessageWindow(MessageWindow *msgwnd);
static void Con_UpdateNotifyLine(print_msg_type_t type, qboolean linefeed, int flags);
static void Con_Linefeed(print_msg_type_t type, int flags);
void Con_AutoCompleteFromList(const char **strings, int stringCount, const char *prefix, char *completed, int sizeofCompleted);
static void ConDraw_Box(float x, float y, float w, float h, const vec_t *color);
static int ConDrawInput_CompareStrings(const void *e0, const void *e1);
static void Con_DrawStringOnHUD(int x, int y, int charHeight, int horzAlign, int vertAlign, const short int *string, int length, float alpha, float msgwndScale, qboolean centerText);
void Con_ToggleConsoleOutput(void);
void Con_DrawOuputWindow(void);
void Con_PageUp(void);
void Con_PageDown(void);
void Con_Top(void);
byte Con_IsActive(void);
static void Con_Clear_f(void);
static void Con_DrawMessageWindow(MessageWindow *msgwnd, int x, int y, int charHeight, int horzAlign, int vertAlign, float alpha, float msgwndScale, msgwnd_mode_t mode);
void Con_DrawSubtitles(int xPos, int yPos, int charHeight, float alpha, msgwnd_mode_t mode);
void Con_DrawMiniConsole(int xPos, int yPos, float alpha);
void Con_DrawBoldMessages(int xPos, int yPos, float alpha, msgwnd_mode_t mode);
void Con_DrawNotify(int xPos, int yPos, float alpha, msgwnd_mode_t mode);
static void ConDrawInput_IncrMatchCounter(const char *str);
void Con_ClearNotify(void);
void Con_ClearSubtitles(void);
static void ConDrawInput_DvarMatch(const char *str);
const char *Con_TokenizeInput(void);
byte Con_AnySpaceAfterCommand(void);
void Con_CheckResize(void);
extern void CL_LookupColor(unsigned char c, vec_t *color);
static void Con_OneTimeInit(void);
static int CL_ConsolePrint_AddLine(print_msg_type_t type, const char *txt, int duration, int linewidth, int color, int flags);
void CL_ConsolePrint(print_msg_type_t type, const char *txt, int duration, int linewidth, int flags);
int SND_PlayLocalSoundAliasByName(const char *aliasname, snd_alias_system_t system);

void Sys_EnterCriticalSection(int section);
void Sys_LeaveCriticalSection(int section);
void CL_ConsoleFixPosition(void);
void Con_Close(void);
static void ConDrawInput_AutoCompleteArg(const char **stringList, int stringCount);
static void ConDrawInput_CmdMatch(const char *str);
static void ConDrawInput_DetailedDvarMatch(const char *str);
static void ConDrawInput_DetailedCmdMatch(const char *str);
static void Con_DrawInput(void);
void Con_DrawConsole(void);
void Con_Init(void);

void Con_ToggleConsole_f(void)
{
    field_t *field;

    field = &g_consoleField;
    Field_Clear(field);
    field->widthInPixels = g_console_field_width;
    field->charHeight = g_console_char_height;
    field->fixedSize = 1;
    con.outputVisible = 0;
    cl->keyCatchers ^= 1;
}

// Unused.
void Con_OpenConsole(void)
{
    if (!(cl->keyCatchers & 1))
        Con_ToggleConsole_f();
}

void Con_OpenConsoleOutput(void)
{
    if (cl->keyCatchers & 1)
        con.outputVisible = 1;
}

void Con_CloseConsole(void)
{
    if (cl->keyCatchers & 1)
        Con_ToggleConsole_f();
}

static void Con_Clear_f(void)
{
    int i;
    for (i = 0; i < 65536; i++) {
        con.textBuffer[i] = (ColorIndex(0x37) << 8) | 0x20;
    }
    con.display = con.currentLine;
}

static void Con_Dump_f(void)
{
    int l, x, i;
    short *line;
    int f;
    char buffer[0x400];

    if (Cmd_Argc() != 2) {
        Com_Printf("usage: condump <filename>\n");
        return;
    }

    Com_Printf("Dumped console text to %s.\n", Cmd_Argv(1));

    f = FS_FOpenFileWrite(Cmd_Argv(1));
    if (!f) {
        Com_Printf("ERROR: couldn't open.\n");
        return;
    }

    // skip empty lines
    for (l = con.currentLine - con.totallines + 1; l <= con.currentLine; l++) {
        line = con.textBuffer + (l % con.totallines) * con.linewidth;
        for (x = 0; x < con.linewidth; x++)
            if ((line[x] & 0xff) != ' ')
                break;
        if (x != con.linewidth)
            break;
    }

    // write the remaining lines
    buffer[con.linewidth] = 0;
    for (; l <= con.currentLine; l++) {
        line = con.textBuffer + (l % con.totallines) * con.linewidth;
        for (i = 0; i < con.linewidth; i++)
            buffer[i] = line[i] & 0xff;
        for (x = con.linewidth - 1; x >= 0; x--) {
            if (buffer[x] == ' ')
                buffer[x] = 0;
            else
                break;
        }
        strcat(buffer, "\n");
        FS_Write(buffer, strlen(buffer), f);
    }

    FS_FCloseFile(f);
}

static void Con_ClearMessageWindow(MessageWindow *msgwnd)
{
    int i;

    memset(msgwnd->messages, 0, msgwnd->count * sizeof(Message));
    memset(msgwnd->lines, 0, msgwnd->count * sizeof(MessageLine));
    msgwnd->messageIndex = 0;
    msgwnd->lineIndex = 0;
    msgwnd->typingLineIndex = -1;
    for (i = 0; i < msgwnd->count; i++)
        msgwnd->lines[i].messageIndex = -1;
}

void Con_ClearNotify(void)
{
    Con_ClearMessageWindow(&con.messageBuffer->gamemsgWindow);
    Con_ClearMessageWindow(&con.messageBuffer->boldmsgWindow);
}

// Unused.
void Con_ClearMiniConsole(void)
{
    Con_ClearMessageWindow(&con.messageBuffer->minicon);
}

void Con_ClearSubtitles(void)
{
    Con_ClearMessageWindow(&con.messageBuffer->subtitle);
}

void Con_CheckResize(void)
{
    int i;
    int j;
    int width;
    int oldwidth;
    int oldtotallines;
    int numlines;
    int numchars;
    short *tbuf;

    LargeLocal largeLocal(0x20000);
    tbuf = (short *)largeLocal.GetBuf();

    Vector2Set(con.screenMin, 4.0f, 4.0f);
    Vector2Set(con.screenMax, -4.0f, -4.0f);

    CalcScreenX(&con.screenMin[0], 1);
    CalcScreenY(&con.screenMin[1], 1);
    CalcScreenX(&con.screenMax[0], 3);
    CalcScreenY(&con.screenMax[1], 3);

    con.screenMin[0] = floorf(con.screenMin[0]);
    con.screenMin[1] = floorf(con.screenMin[1]);
    con.screenMax[0] = floorf(con.screenMax[0]);
    con.screenMax[1] = floorf(con.screenMax[1]);

    width = (int)(con.screenMax[0] - con.screenMin[0]);
    if (width < 640)
        width = 640;
    width = width / 8 - 2;

    if (width == con.linewidth)
        return;

    if (width < 1) {
        width = 78;
        con.linewidth = width;
        con.totallines = 0x10000 / con.linewidth;
        for (i = 0; i < 0x10000; i++)
            con.textBuffer[i] = (short)((ColorIndex(0x37) << 8) | 0x20);
    } else {
        oldwidth = con.linewidth;
        con.linewidth = width;
        oldtotallines = con.totallines;
        con.totallines = 0x10000 / con.linewidth;
        numlines = oldtotallines;

        if (con.totallines < numlines)
            numlines = con.totallines;

        numchars = oldwidth;

        if (con.linewidth < numchars)
            numchars = con.linewidth;

        memcpy(tbuf, con.textBuffer, 0x20000);
        for (i = 0; i < 0x10000; i++)
            con.textBuffer[i] = (short)((ColorIndex(0x37) << 8) | 0x20);

        for (i = 0; i < numlines; i++) {
            for (j = 0; j < numchars; j++) {
                con.textBuffer[(con.totallines - 1 - i) * con.linewidth + j] =
                    tbuf[((con.currentLine - i + oldtotallines) % oldtotallines) * oldwidth + j];
            }
        }

        Con_ClearNotify();
        Con_ClearMiniConsole();
        Con_ClearSubtitles();
    }

    con.currentLine = con.totallines - 1;
    con.display = con.currentLine;
}

static void Con_InitMessageWindow(MessageWindow *msgwnd, MessageLine *lines, Message *messages, int count, int padding, int scrollTime, int fadeIn, int fadeOut)
{
    msgwnd->lines = lines;
    msgwnd->messages = messages;
    msgwnd->lineIndex = 0;
    msgwnd->messageIndex = 0;
    msgwnd->count = count;
    msgwnd->padding = padding;
    msgwnd->scrolltime = scrollTime;
    msgwnd->fadein = fadeIn;
    msgwnd->fadeout = fadeOut;
    msgwnd->typingLineIndex = -1;
}

void Con_Init(void)
{
    field_t *consoleField;
    field_t *history;
    int i;

    con_restricted = Dvar_RegisterBool("monkeytoy", 1, 0x1001);

    consoleField = &g_consoleField;
    Field_Clear(consoleField);
    consoleField->widthInPixels = g_console_field_width;
    consoleField->charHeight = g_console_char_height;
    consoleField->fixedSize = 1;

    history = historyEditLines;
    for (i = 0; i < 32; i++) {
        Field_Clear(&history[i]);
        history[i].widthInPixels = g_console_field_width;
        history[i].charHeight = g_console_char_height;
        history[i].fixedSize = 1;
    }

    Cmd_AddCommand("clear", Con_Clear_f);
    Cmd_AddCommand("condump", Con_Dump_f);
}

void Con_Shutdown(void)
{
}

static int Con_GetDefaultMsgDuration(print_msg_type_t type)
{
    switch (type) {
    case PMSG_CONSOLE:
        return I_fround(con_minicontime->current.decimal * 1000.0f);
    case PMSG_GAME:
        return I_fround(con_gamemessagetime->current.decimal * 1000.0f);
    case PMSG_BOLDGAME:
        return I_fround(con_boldgamemessagetime->current.decimal * 1000.0f);
    case PMSG_SUBTITLE:
        return 5000;
    }

    return 0;
}

static void Con_CopyCurrentConsoleLineText(MessageLine *line)
{
    int len;
    int textOffset;
    int i;

    len = con.linewidth;
    if (len >= 78)
        len = 78;

    textOffset = (con.currentLine % con.totallines) * con.linewidth;
    for (i = 0; i < len; i++)
        line->textBuffer[i] = con.textBuffer[textOffset + i];

    for (i = len; i < 78; i++)
        line->textBuffer[i] = (short)((ColorIndex(0x37) << 8) | 0x20);
}

static void Con_UpdateMessage(MessageWindow *msgwnd, int duration)
{
    Message *message;

    msgwnd->messageIndex = (msgwnd->messageIndex + 1) % msgwnd->count;
    message = &msgwnd->messages[msgwnd->messageIndex];
    message->duration = duration;
    message->startTime = cl->serverTime;
    message->endTime = cl->serverTime + duration;
}

static void Con_UpdateMessageWindowLine(print_msg_type_t type, MessageWindow *msgwnd, qboolean linefeed, int flags)
{
    int paddingCount;
    MessageLine *line;
    Message *message;

    line = &msgwnd->lines[msgwnd->lineIndex];
    line->typingStartTime = 0;
    line->displayLength = 0;
    line->messageIndex = msgwnd->messageIndex;
    line->displayFlags = flags;
    Con_CopyCurrentConsoleLineText(line);

    if (!linefeed || msgwnd->count <= 0)
        return;

    msgwnd->lineIndex = (msgwnd->lineIndex + 1) % msgwnd->count;

    for (paddingCount = 0; paddingCount < msgwnd->padding; paddingCount++) {
        line = &msgwnd->lines[(msgwnd->lineIndex + paddingCount) % msgwnd->count];
        if (line->messageIndex == -1)
            continue;

        message = &msgwnd->messages[line->messageIndex];
        if (message->endTime - msgwnd->fadeout > cl->serverTime) {
            message->startTime += cl->serverTime - (message->endTime - msgwnd->fadeout);
            message->endTime = msgwnd->fadeout + cl->serverTime;
        }
    }
}

static void Con_UpdateNotifyMessage(print_msg_type_t type, int duration)
{
    if (con.currentLine < 0)
        return;

    switch (type) {
    case PMSG_CONSOLE:
        Con_UpdateMessage(&con.messageBuffer->minicon, duration);
        break;
    case PMSG_GAME:
        Con_UpdateMessage(&con.messageBuffer->gamemsgWindow, duration);
        break;
    case PMSG_BOLDGAME:
        Con_UpdateMessage(&con.messageBuffer->boldmsgWindow, duration);
        break;
    case PMSG_SUBTITLE:
        Con_UpdateMessage(&con.messageBuffer->subtitle, duration);
        break;
    }
}

static void Con_UpdateNotifyLine(print_msg_type_t type, qboolean linefeed, int flags)
{
    if (con.currentLine < 0)
        return;

    switch (type) {
    case PMSG_CONSOLE:
        Con_UpdateMessageWindowLine(type, &con.messageBuffer->minicon, linefeed, flags);
        break;
    case PMSG_GAME:
        Con_UpdateMessageWindowLine(type, &con.messageBuffer->gamemsgWindow, linefeed, flags);
        break;
    case PMSG_BOLDGAME:
        Con_UpdateMessageWindowLine(type, &con.messageBuffer->boldmsgWindow, linefeed, flags);
        break;
    case PMSG_SUBTITLE:
        Con_UpdateMessageWindowLine(type, &con.messageBuffer->subtitle, linefeed, flags);
        break;
    }
}

static void Con_Linefeed(print_msg_type_t type, int flags)
{
    int i;

    Con_UpdateNotifyLine(type, 1, flags);

    con.lineOffset = 0;
    if (con.display == con.currentLine)
        con.display++;
    con.currentLine++;

    for (i = 0; i < con.linewidth; i++)
        con.textBuffer[(con.currentLine % con.totallines) * con.linewidth + i] = (short)((ColorIndex(0x37) << 8) | 0x20);
}

static void Con_InitMessageBuffer(void)
{
    MessageBuffer *messageBuffer;

    messageBuffer = con.messageBufferArray;

    Con_InitMessageWindow(&messageBuffer->gamemsgWindow, messageBuffer->gamemsg_lines, messageBuffer->gameMsgs, 9, 3, 250, 250, 500);
    Con_InitMessageWindow(&messageBuffer->boldmsgWindow, messageBuffer->boldgamemsg_lines, messageBuffer->boldMsgs, 9, 3, 250, 250, 500);
    Con_InitMessageWindow(&messageBuffer->subtitle, messageBuffer->subtitle_lines, messageBuffer->subtitleMsgs, 10, 3, 250, 250, 500);
    Con_InitMessageWindow(&messageBuffer->minicon, messageBuffer->minicon_lines, messageBuffer->miniconMsgs, con_miniconlines->current.integer, 0, 0, 0, 0);

    con.messageBuffer = messageBuffer;
}

static void Con_OneTimeInit(void)
{
    con_inputBoxColor = Dvar_RegisterVec4("con_inputBoxColor", 0.25f, 0.25f, 0.2f, 1.0f, 0.0f, 1.0f, 0x1001);
    con_inputHintBoxColor = Dvar_RegisterVec4("con_inputHintBoxColor", 0.4f, 0.4f, 0.35f, 1.0f, 0.0f, 1.0f, 0x1001);
    con_outputBarColor = Dvar_RegisterVec4("con_outputBarColor", 1.0f, 1.0f, 0.95f, 0.6f, 0.0f, 1.0f, 0x1001);
    con_outputSliderColor = Dvar_RegisterVec4("con_outputSliderColor", 0.15f, 0.15f, 0.1f, 0.6f, 0.0f, 1.0f, 0x1001);
    con_outputWindowColor = Dvar_RegisterVec4("con_outputWindowColor", 0.35f, 0.35f, 0.3f, 0.75f, 0.0f, 1.0f, 0x1001);

    con_gamemessagetime = Dvar_RegisterFloat("con_gamemessagetime", 5.0f, 0.0f, 3.402823466e38f, 0x1000);
    con_boldgamemessagetime = Dvar_RegisterFloat("con_boldgamemessagetime", 8.0f, 0.0f, 3.402823466e38f, 0x1000);
    con_minicontime = Dvar_RegisterFloat("con_minicontime", 4.0f, 0.0f, 3.402823466e38f, 0x1001);
    con_miniconlines = Dvar_RegisterInt("con_miniconlines", 5, 0, 100, 0x1001);
    con_typewriter_printspeed = Dvar_RegisterInt("con_typewriter_printspeed", 40, 0, 400, 0x1001);
    con_subtitleScale = Dvar_RegisterFloat("con_subtitleScale", 1.0f, 0.0f, 3.402823466e38f, 0x1000);

    Con_InitMessageBuffer();

    con.color[0] = 1.0f;
    con.color[1] = 1.0f;
    con.color[2] = 1.0f;
    con.color[3] = 1.0f;
    con.linewidth = -1;
    Con_CheckResize();
    con.initialized = 1;
}

extern unsigned int SEH_ReadCharFromString(const char **ppsText, int *pbIsTrailingPunctuation);
extern int Language_IsAsian();
extern const dvar_t *cg_subtitleCharHeight;

static int CL_ConsolePrint_AddLine(print_msg_type_t type, const char *txt, int duration, int linewidth, int color, int flags)
{
    int c;
    int l;
    int lineBroken;
    int targetLineWidth;
    int maxLinewidth;
    float printLen;
    const char *p;

    Con_UpdateNotifyMessage(type, duration);

    if (type == PMSG_CONSOLE || type == PMSG_LOGFILE)
        maxLinewidth = con.linewidth;
    else
        maxLinewidth = I_min(78, con.linewidth);

    if (linewidth <= 0 || linewidth > maxLinewidth)
        linewidth = maxLinewidth;

    if (type != con.prevType && con.lineOffset > 0)
        Con_Linefeed(con.prevType, flags);

    p = txt;
    lineBroken = 0;
    if (Language_IsAsian() && (type == PMSG_SUBTITLE || type == PMSG_GAME || type == PMSG_BOLDGAME)) {
        /* 1.3: pixel-width wrapping for the double-byte languages */
        float charHeight;
        float fontScale;
        float normScale;
        Font_s *font;
        int curWidth;
        int charWidth;
        int letter;

        if (type == PMSG_SUBTITLE)
            charHeight = (float)cg_subtitleCharHeight->current.integer;
        else
            charHeight = 12.0f;
        fontScale = charHeight * (1.0f / 48.0f);
        font = UI_GetFontHandle(type == PMSG_BOLDGAME ? 4 : 0, fontScale);
        normScale = re.NormalizedTextScale(font, fontScale);
        if (type == PMSG_SUBTITLE)
            normScale *= con_subtitleScale->current.decimal;
        curWidth = 0;

        while (*p) {
            const char *q = p;

            letter = SEH_ReadCharFromString(&q, NULL);
            if (letter == '^' && q && *q != '^' && *q >= '0' && *q <= '9') {
                color = ColorIndex(*q);
                p = q + 1;
                continue;
            }

            {
                const char *s = p;
                int w = curWidth;
                int off = con.lineOffset;

                do {
                    charWidth = re.TextWidth(s, 1, font);

                    letter = SEH_ReadCharFromString(&s, NULL);
                    if (letter <= ' ')
                        break;
                    off++;
                    w += charWidth;
                    if (off > con.linewidth || (float)w * normScale > (float)linewidth * 6.5f) {
                        Con_Linefeed(type, flags);
                        lineBroken = 1;
                        curWidth = 0;
                        break;
                    }
                } while (!Language_IsAsian());
            }

            charWidth = re.TextWidth(p, 1, font);
            letter = SEH_ReadCharFromString(&p, NULL);

            switch (letter) {
            case '\n':
                Con_Linefeed(type, flags);
                curWidth = 0;
                break;
            case '\r':
                con.lineOffset = 0;
                curWidth = 0;
                break;
            default: {
                int line;

                if (!con.lineOffset && letter == ' ' && lineBroken)
                    break;
                line = con.currentLine % con.totallines;
                if ((unsigned int)letter > 0xff) {
                    if (con.lineOffset + 1 >= con.linewidth) {
                        Con_Linefeed(type, flags);
                        line = con.currentLine % con.totallines;
                        lineBroken = 1;
                        curWidth = 0;
                    }
                    con.textBuffer[line * con.linewidth + con.lineOffset] = (short)((color << 8) | ((unsigned int)letter >> 8));
                    con.lineOffset++;
                    letter &= 0xff;
                }
                con.textBuffer[line * con.linewidth + con.lineOffset] = (short)((color << 8) | letter);
                con.lineOffset++;
                curWidth += charWidth;
                if (con.lineOffset >= con.linewidth) {
                    Con_Linefeed(type, flags);
                    lineBroken = 1;
                    curWidth = 0;
                }
                break;
            }
            }
        }
    } else {
    targetLineWidth = linewidth;
    if (type == PMSG_GAME || type == PMSG_BOLDGAME) {
        l = SEH_PrintStrlen(txt);
        if (l > linewidth) {
            printLen = (float)l;
            targetLineWidth = (int)(printLen / (int)ceil(printLen / (float)linewidth));
        }
    }
    while ((c = *(unsigned char *)p) != 0) {
        if (*p == '^' && p[1] && p[1] != '^' && (unsigned char)p[1] >= '0' && (unsigned char)p[1] <= '9') {
            color = ColorIndex(p[1]);
            p += 2;
            continue;
        }

        for (l = 0; l < linewidth; l++) {
            if ((unsigned char)p[l] <= ' ')
                break;
        }

        if (l != linewidth && con.lineOffset + l > linewidth) {
            Con_Linefeed(type, flags);
            lineBroken = 1;
        }

        p++;

        switch (c) {
        case '\n':
            Con_Linefeed(type, flags);
            break;
        case '\r':
            con.lineOffset = 0;
            break;
        default:
            if (!con.lineOffset && c == ' ' && lineBroken)
                break;
            con.textBuffer[(con.currentLine % con.totallines) * con.linewidth + con.lineOffset] = (short)((color << 8) | c);
            con.lineOffset++;
            if (con.lineOffset >= linewidth || (con.lineOffset >= targetLineWidth && c == ' ')) {
                Con_Linefeed(type, flags);
                lineBroken = 1;
            }
            break;
        }
    }

    }

    if (con.lineOffset > 0) {
        if (type)
            Con_Linefeed(type, flags);
        else
            Con_UpdateNotifyLine(type, 0, flags);
    }

    con.prevType = type;
    return color;
}

void CL_ConsolePrint(print_msg_type_t type, const char *txt, int duration, int linewidth, int flags)
{
    const dvar_t *noPrint;
    int color;
    char lineText[0x1000];

    noPrint = cl_noprint;
    if (!noPrint || noPrint->current.boolean)
        return;
    if (type == PMSG_LOGFILE)
        return;

    if (!con.initialized)
        Con_OneTimeInit();

    if (!duration)
        duration = Con_GetDefaultMsgDuration(type);

    if (duration < 0)
        duration = 0;

    color = ColorIndex(0x37);
    Sys_EnterCriticalSection(0);

    if (type == PMSG_GAME || type == PMSG_BOLDGAME) {
        const char *newline;

        while ((newline = strchr(txt, '\n')) != NULL) {
            unsigned int copyCount = (unsigned int)(newline - txt) + 1;

            if (copyCount > 0xfff)
                copyCount = 0xfff;

            memcpy(lineText, txt, copyCount);
            lineText[copyCount] = '\0';
            color = CL_ConsolePrint_AddLine(type, lineText, duration, linewidth, color, flags);
            txt = newline + 1;
        }
    }

    CL_ConsolePrint_AddLine(type, txt, duration, linewidth, color, flags);
    Sys_LeaveCriticalSection(0);
}

static void CL_SaveMessageType(MemoryFile *memFile, MessageWindow *msgwnd)
{
    int lineIndex;
    int messageIndex;
    int time;
    int i;
    MessageLine *line;
    Message *message;

    MemFile_WriteInt(memFile, (msgwnd->typingLineIndex - msgwnd->lineIndex % msgwnd->count + msgwnd->count) % msgwnd->count);
    MemFile_WriteInt(memFile, msgwnd->messageIndex);

    for (i = 0; i < msgwnd->count; i++) {
        messageIndex = (msgwnd->messageIndex + i) % msgwnd->count;
        message = &msgwnd->messages[messageIndex];
        time = message->endTime < cl->serverTime ? 0 : message->endTime;
        MemFile_WriteInt(memFile, time);
        if (time) {
            MemFile_WriteInt(memFile, message->startTime);
            MemFile_WriteInt(memFile, message->duration);
        }
    }

    for (i = 0; i < msgwnd->count; i++) {
        lineIndex = (msgwnd->lineIndex + i) % msgwnd->count;
        line = &msgwnd->lines[lineIndex];
        MemFile_WriteInt(memFile, line->messageIndex);
        if (line->messageIndex != -1) {
            MemFile_WriteInt(memFile, line->displayFlags);
            MemFile_WriteInt(memFile, line->displayLength);
            MemFile_WriteInt(memFile, line->typingStartTime);
            {
                const short *text = line->textBuffer;
                MemFile_WriteData(memFile, sizeof(line->textBuffer), text);
            }
        }
    }
}

static void CL_RestoreMessageType(MemoryFile *memFile, MessageWindow *msgwnd, print_msg_type_t type)
{
    int i;
    int len;
    int textSize;
    int skipSize;
    MessageLine *line;
    Message *message;

    Con_ClearMessageWindow(msgwnd);

    len = I_min(78, con.linewidth);
    textSize = len * 2;
    skipSize = I_max(0, (int)sizeof(line->textBuffer) - textSize);

    msgwnd->lineIndex = 0;
    msgwnd->typingLineIndex = MemFile_ReadInt(memFile);
    msgwnd->messageIndex = MemFile_ReadInt(memFile);

    for (i = 0; i < msgwnd->count; i++) {
        message = &msgwnd->messages[(msgwnd->messageIndex + i) % msgwnd->count];
        message->endTime = MemFile_ReadInt(memFile);
        if (!message->endTime) {
            message->startTime = 0;
            message->duration = 0;
        } else {
            message->startTime = MemFile_ReadInt(memFile);
            message->duration = MemFile_ReadInt(memFile);
        }
    }

    for (i = 0; i < msgwnd->count; i++) {
        line = &msgwnd->lines[i];
        line->messageIndex = MemFile_ReadInt(memFile);
        if (line->messageIndex > -1) {
            line->displayFlags = MemFile_ReadInt(memFile);
            line->displayLength = MemFile_ReadInt(memFile);
            line->typingStartTime = MemFile_ReadInt(memFile);
            MemFile_ReadData(memFile, textSize, &con.textBuffer[(con.currentLine % con.totallines) * con.linewidth]);
            MemFile_SkipData(memFile, skipSize);
            Con_CopyCurrentConsoleLineText(line);
            con.currentLine++;
        }
    }
}

void CL_SaveMessages(MemoryFile *memFile)
{
    CL_SaveMessageType(memFile, &con.messageBuffer->gamemsgWindow);
    CL_SaveMessageType(memFile, &con.messageBuffer->boldmsgWindow);
    CL_SaveMessageType(memFile, &con.messageBuffer->subtitle);
}

void CL_RestoreMessages(MemoryFile *memFile)
{
    int i;
    qboolean atEnd;

    atEnd = con.display == con.currentLine;
    if (con.lineOffset > 0)
        Con_Linefeed(con.prevType, 0);

    CL_RestoreMessageType(memFile, &con.messageBuffer->gamemsgWindow, PMSG_GAME);
    CL_RestoreMessageType(memFile, &con.messageBuffer->boldmsgWindow, PMSG_BOLDGAME);
    CL_RestoreMessageType(memFile, &con.messageBuffer->subtitle, PMSG_SUBTITLE);

    for (i = 0; i < con.linewidth; i++)
        con.textBuffer[(con.currentLine % con.totallines) * con.linewidth + i] = (short)((ColorIndex(0x37) << 8) | 0x20);

    if (atEnd)
        con.display = con.currentLine;
}

void CL_ConsoleFixPosition(void)
{
    CL_ConsolePrint(PMSG_CONSOLE, "\n", 0, 0, 0);
    con.display = con.currentLine - 1;
}

void Con_AutoCompleteFromList(const char **strings, int stringCount, const char *prefix, char *completed, int sizeofCompleted)
{
    int prefixLen = strlen(prefix);
    int stringIndex;
    int i;

    completed[0] = '\0';

    for (stringIndex = 0; stringIndex < stringCount; stringIndex++) {
        const char *string = strings[stringIndex];

        if (strnicmp(prefix, string, prefixLen) != 0)
            continue;

        if (completed[0] == '\0') {

            I_strncpyz(completed, string, sizeofCompleted);
        } else {

            for (i = prefixLen; string[i] == completed[i] && completed[i]; i++)
                ;
            completed[i] = '\0';
        }
    }
}

const char *Con_TokenizeInput(void)
{
    const char *cmd;

    Cmd_TokenizeString(g_consoleField.buffer);
    cmd = Cmd_Argv(0);
    if (*cmd == '\\' || *cmd == '/')
        ++cmd;
    while (isspace(*cmd))
        ++cmd;
    return cmd;
}

byte Con_AnySpaceAfterCommand(void)
{
    int charIndex;

    for (charIndex = 0; isspace(g_consoleField.buffer[charIndex]); ++charIndex)
        ;
    while (g_consoleField.buffer[charIndex]) {
        if (isspace(g_consoleField.buffer[charIndex]))
            return 1;
        ++charIndex;
    }
    return 0;
}

// Unused; original name unknown.
int ConDrawInput_TextHeight(Font_s *font)
{
    return re.TextHeight(font);
}

static int ConDrawInput_TextWidth(const char *text)
{
    return re.TextWidth(text, 0, cls.consoleFont);
}

static void ConDrawInput_Text(const char *str, const vec_t *color)
{
    re.DrawText(str, 0x7fffffff, cls.consoleFont, conDrawInputGlob.x, conDrawInputGlob.y + conDrawInputGlob.fontHeight, 1.0f, 1.0f, color, 0);
}

static void ConDrawInput_TextLimitChars(const char *text, int maxChars, const vec_t *color)
{
    Font_s *font = cls.consoleFont;

    re.DrawText(text, maxChars, font, conDrawInputGlob.x, conDrawInputGlob.y + conDrawInputGlob.fontHeight, 1.0f, 1.0f, color, 0);
}

static void ConDrawInput_NextLine(void)
{
    conDrawInputGlob.y += conDrawInputGlob.fontHeight;
    conDrawInputGlob.x = conDrawInputGlob.leftX;
}

// Unused; original name unknown.
void ConDrawInput_Over(int width)
{
    conDrawInputGlob.x += (float)width;
}

static void ConDrawInput_TextAndOver(const char *str, const vec_t *color)
{
    ConDrawInput_Text(str, color);
    conDrawInputGlob.x += (float)re.TextWidth(str, 0, cls.consoleFont);
}

extern void CL_DrawStretchPicPhysical(float x, float y, float w, float h, float s1, float t1, float s2, float t2, const vec_t *color, Material *material);

static void ConDraw_Box(float x, float y, float w, float h, const vec_t *color)
{
    clientStatic_t *cls_ = &cls;
    vec4_t darkColor;

    CL_DrawStretchPicPhysical(x, y, w, h, 0.0f, 0.0f, 0.0f, 0.0f, color, cls_->whiteMaterial);

    Vec4Scale(color, 0.5f, darkColor);
    darkColor[3] = color[3];

    CL_DrawStretchPicPhysical(x, y, 2.0f, h, 0.0f, 0.0f, 0.0f, 0.0f, darkColor, cls_->whiteMaterial);
    CL_DrawStretchPicPhysical(x + w - 2.0f, y, 2.0f, h, 0.0f, 0.0f, 0.0f, 0.0f, darkColor, cls_->whiteMaterial);
    CL_DrawStretchPicPhysical(x, y, w, 2.0f, 0.0f, 0.0f, 0.0f, 0.0f, darkColor, cls_->whiteMaterial);
    CL_DrawStretchPicPhysical(x, y + h - 2.0f, w, 2.0f, 0.0f, 0.0f, 0.0f, 0.0f, darkColor, cls_->whiteMaterial);
}

static void ConDrawInput_Box(int lines, const vec_t *color)
{
    float x;
    float y;
    float w;
    float h;

    x = conDrawInputGlob.x - 6.0f;
    y = conDrawInputGlob.y - 6.0f;
    w = con.screenMax[0] - con.screenMin[0] - (x - con.screenMin[0]);
    h = (float)lines * conDrawInputGlob.fontHeight + 12.0f;
    ConDraw_Box(x, y, w, h, color);
}

// Unused; original name unknown.
int ConDrawInput_IsMatch(const char *str)
{
    return I_strnicmp(str, conDrawInputGlob.inputText, conDrawInputGlob.inputTextLen) == 0;
}

static void ConDrawInput_IncrMatchCounter(const char *str)
{
    if (I_strnicmp(str, conDrawInputGlob.inputText, conDrawInputGlob.inputTextLen) != 0)
        return;

    conDrawInputGlob.matchCount++;

    if (str[conDrawInputGlob.inputTextLen] == '\0')
        conDrawInputGlob.hasExactMatch = 1;
}
static void ConDrawInput_DvarMatch(const char *str)
{
    clientStatic_t *cls_;
    const char *value;

    if (I_strnicmp(str, conDrawInputGlob.inputText, conDrawInputGlob.inputTextLen) != 0)
        return;

    cls_ = &cls;

    re.DrawText(str, 0x18, cls_->consoleFont, conDrawInputGlob.x, conDrawInputGlob.y + conDrawInputGlob.fontHeight, 1.0f, 1.0f, con_inputDvarMatchColor, 0);
    conDrawInputGlob.x += 200.0f;

    value = Dvar_GetVariantString(str);
    re.DrawText(value, 0x28, cls_->consoleFont, conDrawInputGlob.x, conDrawInputGlob.y + conDrawInputGlob.fontHeight, 1.0f, 1.0f, con_inputDvarValueColor, 0);

    conDrawInputGlob.y += conDrawInputGlob.fontHeight;
    conDrawInputGlob.x = conDrawInputGlob.leftX;
}

static int ConDrawInput_CompareStrings(const void *e0, const void *e1)
{
    return I_stricmp(*(const char **)e0, *(const char **)e1);
}

static int ConDrawInput_TextFieldFirstArgChar(void)
{
    int charIndex;

    for (charIndex = 0; isspace(g_consoleField.buffer[charIndex]); ++charIndex)
        ;
    while (!isspace(g_consoleField.buffer[charIndex]))
        ++charIndex;
    while (isspace(g_consoleField.buffer[charIndex]))
        ++charIndex;
    return charIndex;
}

static void ConDrawInput_AutoCompleteArg(const char **stringList, int stringCount)
{
    const char *prefix;
    int prefixLen;
    int matchCount;
    int matchBufferUsed;
    int matchLenMax;
    int matchLen;
    int stringIndex;
    int matchIndex;
    const char *matches[16];
    char matchBuffer[1024];
    float x;
    float y;
    float w;
    float h;

    prefix = Cmd_Argv(1);
    prefixLen = strlen(prefix);
    matchCount = 0;
    matchBufferUsed = 0;
    matchLenMax = 0;
    for (stringIndex = 0; stringIndex < stringCount; ++stringIndex) {
        if (!I_strnicmp(prefix, stringList[stringIndex], prefixLen)) {
            if (matchCount == 16)
                return;
            if (matchBufferUsed + strlen(stringList[stringIndex]) >= 0x400)
                return;
            matches[matchCount] = &matchBuffer[matchBufferUsed];
            Com_StripExtension(stringList[stringIndex], (char *)matches[matchCount]);
            matchBufferUsed += strlen(matches[matchCount]) + 1;
            matchLen = ConDrawInput_TextWidth(matches[matchCount]);
            if (matchLenMax < matchLen)
                matchLenMax = matchLen;
            ++matchCount;
        }
    }
    if (matchCount) {
        qsort(matches, matchCount, sizeof(matches[0]), ConDrawInput_CompareStrings);
        x = (float)re.TextWidth(g_consoleField.buffer, ConDrawInput_TextFieldFirstArgChar(), cls.consoleFont) + conDrawInputGlob.leftX - 6.0f;
        y = con.screenMin[1] + conDrawInputGlob.fontHeight + 6.0f;
        w = (float)matchLenMax + 12.0f;
        h = (float)matchCount * conDrawInputGlob.fontHeight + 12.0f;
        ConDraw_Box(x, y, w, h, con_inputHintBoxColor->current.vector);
        conDrawInputGlob.x = x + 6.0f;
        conDrawInputGlob.y = y + 6.0f;
        conDrawInputGlob.leftX = conDrawInputGlob.x;
        for (matchIndex = 0; matchIndex < matchCount; ++matchIndex) {
            ConDrawInput_Text(matches[matchIndex], con_inputDvarInfoColor);
            conDrawInputGlob.y += conDrawInputGlob.fontHeight;
            conDrawInputGlob.x = conDrawInputGlob.leftX;
        }
    }
}

static void ConDrawInput_DetailedDvarMatch(const char *str)
{
    const dvar_t *dvar;
    bool hasLatchedValue;
    int lineCount;
    char dvarInfo[1024];

    if (I_strnicmp(str, conDrawInputGlob.inputText, conDrawInputGlob.inputTextLen))
        return;
    if (conDrawInputGlob.hasExactMatch && str[conDrawInputGlob.inputTextLen])
        return;

    dvar = Dvar_FindVar(str);
    hasLatchedValue = Dvar_HasLatchedValue(dvar);
    lineCount = hasLatchedValue ? 3 : 2;
    ConDrawInput_Box(lineCount, con_inputHintBoxColor->current.vector);
    ConDrawInput_TextLimitChars(str, 24, con_inputDvarMatchColor);
    conDrawInputGlob.x += 200.0f;
    ConDrawInput_TextLimitChars(Dvar_DisplayableValue(dvar), 40, con_inputDvarValueColor);
    conDrawInputGlob.y = conDrawInputGlob.y + conDrawInputGlob.fontHeight;
    conDrawInputGlob.x = conDrawInputGlob.leftX;
    if (hasLatchedValue) {
        ConDrawInput_Text("  latched value", con_inputDvarInactiveValueColor);
        conDrawInputGlob.x += 200.0f;
        ConDrawInput_TextLimitChars(Dvar_DisplayableLatchedValue(dvar), 40, con_inputDvarInactiveValueColor);
        conDrawInputGlob.y += conDrawInputGlob.fontHeight;
        conDrawInputGlob.x = conDrawInputGlob.leftX;
    }
    ConDrawInput_Text("  default", con_inputDvarInactiveValueColor);
    conDrawInputGlob.x += 200.0f;
    ConDrawInput_TextLimitChars(Dvar_DisplayableResetValue(dvar), 40, con_inputDvarInactiveValueColor);
    ConDrawInput_NextLine();
    ConDrawInput_NextLine();
    Dvar_DomainToString_GetLines(dvar->type, dvar->domain, dvarInfo, sizeof(dvarInfo), &lineCount);
    ConDrawInput_Box(lineCount + 1, con_inputHintBoxColor->current.vector);
    ConDrawInput_Text(dvarInfo, con_inputDvarInfoColor);
    conDrawInputGlob.y += conDrawInputGlob.fontHeight;
    conDrawInputGlob.x = conDrawInputGlob.leftX;
    if (dvar->type == DVAR_TYPE_ENUM && Cmd_Argc() == 2)
        ConDrawInput_AutoCompleteArg(dvar->domain.enumeration.strings, dvar->domain.enumeration.stringCount);
}

static void ConDrawInput_DetailedCmdMatch(const char *str)
{
    int fileCount;
    const char **files;

    if (I_strnicmp(str, conDrawInputGlob.inputText, conDrawInputGlob.inputTextLen))
        return;
    if (conDrawInputGlob.hasExactMatch && str[conDrawInputGlob.inputTextLen])
        return;

    ConDrawInput_Box(1, con_inputHintBoxColor->current.vector);
    ConDrawInput_Text(str, con_inputCommandMatchColor);
    float cy = conDrawInputGlob.y;
    conDrawInputGlob.y = cy + conDrawInputGlob.fontHeight;
    conDrawInputGlob.x = conDrawInputGlob.leftX;
    if (Cmd_Argc() == 2) {
        files = Cmd_GetAutoCompleteFileList(str, &fileCount, 10);
        if (fileCount) {
            ConDrawInput_AutoCompleteArg(files, fileCount);
            FS_FreeFileList((char **)files, 10);
        }
    }
}

static void ConDrawInput_CmdMatch(const char *str)
{
    if (I_strnicmp(str, conDrawInputGlob.inputText, conDrawInputGlob.inputTextLen) != 0)
        return;

    ConDrawInput_TextLimitChars(str, 0x7fffffff, con_inputCommandMatchColor);
    ConDrawInput_NextLine();
}

static void Con_DrawInput(void)
{
    const char *promptString;
    int matchCount;

    if (!(cl->keyCatchers & 1))
        return;
    if (!Sys_IsMainThread())
        return;

    promptString = va("%s: %s> ", "CoD2", "1.2");
    conDrawInputGlob.fontHeight = (float)re.TextHeight(cls.consoleFont);
    conDrawInputGlob.x = con.screenMin[0] + 6.0f;
    conDrawInputGlob.y = con.screenMin[1] + 6.0f;
    conDrawInputGlob.leftX = conDrawInputGlob.x;
    ConDrawInput_Box(1, con_inputBoxColor->current.vector);
    ConDrawInput_TextAndOver(promptString, con_versionColor);
    conDrawInputGlob.leftX = conDrawInputGlob.x;
    g_consoleField.widthInPixels = (int)(con.screenMax[0] - 6.0f - conDrawInputGlob.x);
    Field_Draw(&g_consoleField, (int)conDrawInputGlob.x, (int)conDrawInputGlob.y, 1);
    conDrawInputGlob.y += conDrawInputGlob.fontHeight;
    conDrawInputGlob.x = conDrawInputGlob.leftX;

    conDrawInputGlob.inputText = Con_TokenizeInput();
    conDrawInputGlob.inputTextLen = strlen(conDrawInputGlob.inputText);
    if (!conDrawInputGlob.inputTextLen)
        return;

    conDrawInputGlob.hasExactMatch = 0;
    conDrawInputGlob.matchCount = 0;
    Dvar_ForEach(ConDrawInput_IncrMatchCounter);
    Cmd_ForEach(ConDrawInput_IncrMatchCounter);

    matchCount = conDrawInputGlob.matchCount;
    if (!matchCount)
        return;

    conDrawInputGlob.y += conDrawInputGlob.fontHeight;
    conDrawInputGlob.x = conDrawInputGlob.leftX;
    if (matchCount > 24) {
        promptString = va("%i matches (too many to show)", matchCount);
        ConDrawInput_Box(1, con_inputHintBoxColor->current.vector);
        ConDrawInput_Text(promptString, con_inputDvarMatchColor);
        return;
    }

    if (matchCount == 1 || conDrawInputGlob.hasExactMatch && Con_AnySpaceAfterCommand()) {
        Dvar_ForEach(ConDrawInput_DetailedDvarMatch);
        Cmd_ForEach(ConDrawInput_DetailedCmdMatch);
    } else {
        ConDrawInput_Box(matchCount, con_inputHintBoxColor->current.vector);
        Dvar_ForEach(ConDrawInput_DvarMatch);
        Cmd_ForEach(ConDrawInput_CmdMatch);
    }
}

static void Con_DrawStringOnHUD(int x, int y, int charHeight, int horzAlign, int vertAlign, const short int *string, int length, float alpha, float msgwndScale, qboolean centerText)
{
    vec4_t color;
    Font_s *font;
    float fontScale;
    float xScale;
    float yScale;
    float xAdj;
    float yAdj;

    color[0] = 1.0f;
    color[1] = 1.0f;
    color[2] = 1.0f;
    color[3] = alpha;

    fontScale = (float)charHeight / 48.0f;
    if (centerText) {
        font = UI_GetFontHandle(4, fontScale);
        xScale = re.NormalizedTextScale(font, fontScale);
        x += (int)((float)re.ConsoleTextWidth(string, length, font) * xScale * -0.5f);
    } else {
        font = UI_GetFontHandle(0, fontScale);
        xScale = re.NormalizedTextScale(font, fontScale);
    }

    xScale *= msgwndScale;
    yScale = xScale;
    xAdj = (float)x;
    yAdj = (float)(y + (int)((float)re.TextHeight(font) * yScale));

    CalcScreenPlacement(&xAdj, &yAdj, &xScale, &yScale, horzAlign, vertAlign);
    re.DrawConsoleText(string, length, font, xAdj, yAdj, xScale, yScale, color, 3);
}

// Picks the oldest typewriter line that is not finished. Original name unknown.
static void Con_StartTypingLine(MessageWindow *msgwnd)
{
    int i;
    int lineIndex;
    int nextLineIndex;
    MessageLine *line;
    Message *message;

    if (msgwnd->typingLineIndex != -1)
        return;

    nextLineIndex = -1;
    for (i = msgwnd->lineIndex; i < msgwnd->lineIndex + msgwnd->count; i++) {
        lineIndex = i % msgwnd->count;
        line = &msgwnd->lines[lineIndex];
        if (line->messageIndex == -1)
            continue;
        if (!(line->displayFlags & 1))
            continue;
        if (line->displayFlags & 2)
            continue;

        if (nextLineIndex == -1)
            nextLineIndex = lineIndex;
        else if (msgwnd->messages[line->messageIndex].startTime < msgwnd->messages[msgwnd->lines[nextLineIndex].messageIndex].startTime)
            nextLineIndex = lineIndex;
    }

    if (nextLineIndex == -1)
        return;

    line = &msgwnd->lines[nextLineIndex];
    message = &msgwnd->messages[line->messageIndex];
    line->displayLength = 0;
    line->typingStartTime = cl->serverTime + 250;
    message->endTime = message->duration + line->typingStartTime;
    msgwnd->typingLineIndex = nextLineIndex;
}

// Original name unknown.
static void Con_FreeMessageLine(MessageLine *line)
{
    line->messageIndex = -1;
}

static void Con_CullFinishedLines(MessageWindow *msgwnd)
{
    int i;
    int lineIndex;
    MessageLine *line;

    for (i = msgwnd->lineIndex; i < msgwnd->lineIndex + msgwnd->count; i++) {
        lineIndex = i % msgwnd->count;
        line = &msgwnd->lines[lineIndex];
        if (line->messageIndex == -1)
            continue;
        if (cl->serverTime - msgwnd->messages[line->messageIndex].endTime < 0)
            break;

        Con_FreeMessageLine(line);
        if (lineIndex == msgwnd->typingLineIndex)
            msgwnd->typingLineIndex = -1;
    }
}

static void Con_DrawMessageWindowOldToNew(MessageWindow *msgwnd, int x, int y, int charHeight, int horzAlign, int vertAlign, float alpha, float msgwndScale, qboolean centered)
{
    int i;
    int lineIndex;
    MessageLine *line;
    Message *message;
    const short *text;
    int time;
    int fadeTime;
    int displayLength;
    int lastCharIndex;
    float fCurrAlpha;
    int lineHeight;

    lineHeight = charHeight;
    if (centered)
        lineHeight = charHeight + 4;

    if (msgwnd->typingLineIndex == -1)
        Con_StartTypingLine(msgwnd);
    Con_CullFinishedLines(msgwnd);

    for (i = msgwnd->lineIndex; i < msgwnd->lineIndex + msgwnd->count; i++) {
        line = &msgwnd->lines[i % msgwnd->count];
        if (line->messageIndex == -1)
            continue;

        message = &msgwnd->messages[line->messageIndex];
        if (!(line->displayFlags & 1)) {
            if (!message->startTime)
                continue;

            if (message->startTime > cl->serverTime) {
                Con_FreeMessageLine(line);
                continue;
            }
        }

        time = cl->serverTime - message->startTime;
        if (time < msgwnd->scrolltime)
            y += I_fround((1.0f - (float)time / msgwnd->scrolltime) * lineHeight);
    }

    for (i = msgwnd->lineIndex + msgwnd->count - 1; i >= msgwnd->lineIndex; i--) {
        lineIndex = i % msgwnd->count;
        line = &msgwnd->lines[lineIndex];
        if (line->messageIndex == -1)
            continue;

        message = &msgwnd->messages[line->messageIndex];
        if (!message->startTime || message->startTime > cl->serverTime)
            continue;

        time = cl->serverTime - message->startTime;
        y -= lineHeight;
        fadeTime = message->endTime;
        text = line->textBuffer;
        if (cl->serverTime - fadeTime >= 0)
            continue;

        if (time < msgwnd->fadein) {
            fCurrAlpha = (float)time * alpha / msgwnd->fadein;
        } else {
            fadeTime -= cl->serverTime;
            if (fadeTime < msgwnd->fadeout)
                fCurrAlpha = (float)fadeTime * alpha / msgwnd->fadeout;
            else
                fCurrAlpha = alpha;
        }

        displayLength = line->displayLength;
        if (msgwnd->typingLineIndex == lineIndex && displayLength < 78) {
            lastCharIndex = 77;
            do {
                if ((char)text[lastCharIndex] != ' ')
                    break;
            } while (--lastCharIndex > 0);

            time = cl->serverTime - displayLength * con_typewriter_printspeed->current.integer - line->typingStartTime;
            while (time > con_typewriter_printspeed->current.integer && line->displayLength <= lastCharIndex) {
                line->displayLength++;
                time -= con_typewriter_printspeed->current.integer;
                SND_PlayLocalSoundAliasByName("typewriter", (snd_alias_system_t)1);
            }

            if (line->displayLength > lastCharIndex) {
                line->displayFlags |= 2;
                msgwnd->typingLineIndex = -1;
            }
        } else if (line->displayFlags & 1) {
            if (!(line->displayFlags & 2))
                continue;
        } else {
            displayLength = 78;
        }

        Con_DrawStringOnHUD(x, y, lineHeight, horzAlign, vertAlign, text, displayLength, fCurrAlpha, msgwndScale, centered);
    }
}

static void Con_DrawMessageWindow(MessageWindow *msgwnd, int x, int y, int charHeight, int horzAlign, int vertAlign, float alpha, float msgwndScale, msgwnd_mode_t mode)
{
    qboolean reversed;
    int i;
    int j;
    MessageLine *line;
    Message *message;
    int time;
    float fCurrAlpha;
    int groupsize;
    int iOverStepStartHeight;
    int v;

    iOverStepStartHeight = 0;
    if ((cl->keyCatchers & 8) && !cl->displayHUDWithKeycatchUI)
        return;

    switch (mode) {
    case MWM_TOPDOWN:
        reversed = 0;
        break;
    case MWM_TOPDOWN_REVERSED:
        reversed = 1;
        break;
    case MWM_BOTTOMUP:
    case MWM_BOTTOMUP_CENTERED:
        Con_DrawMessageWindowOldToNew(msgwnd, x, y, charHeight, horzAlign, vertAlign, alpha, msgwndScale, mode == MWM_BOTTOMUP_CENTERED);
        return;
    default:
        return;
    }

    groupsize = 0;
    v = y;
    if (reversed)
        v -= charHeight;

    for (i = msgwnd->lineIndex; i < msgwnd->lineIndex + msgwnd->count; i++) {
        line = &msgwnd->lines[i % msgwnd->count];
        if (line->messageIndex == -1)
            continue;

        message = &msgwnd->messages[line->messageIndex];
        if (!message->startTime)
            continue;

        if (message->startTime > cl->serverTime) {
            if (!(line->displayFlags & 1))
                message->startTime = 0;
            continue;
        }

        if (cl->serverTime > message->endTime) {
            time = msgwnd->scrolltime - (cl->serverTime - message->endTime);
            if (time > 0) {
                if (reversed)
                    v -= I_fround((float)time / msgwnd->scrolltime * charHeight);
                else
                    v += I_fround((float)time / msgwnd->scrolltime * charHeight);
            }
            continue;
        }

        fCurrAlpha = alpha;
        if (cl->serverTime - message->startTime < msgwnd->fadein)
            fCurrAlpha = (float)(cl->serverTime - message->startTime) / msgwnd->fadein * alpha;
        else if (message->endTime - cl->serverTime < msgwnd->fadeout)
            fCurrAlpha = (float)(message->endTime - cl->serverTime) / msgwnd->fadeout * alpha;

        const short *text = line->textBuffer;

        if (reversed) {
            if (!groupsize) {
                for (j = i + 1; j < msgwnd->lineIndex + msgwnd->count; j++) {
                    if (line->messageIndex == -1)
                        break;
                    groupsize++;
                }
                if (groupsize) {
                    v -= groupsize * charHeight;
                    iOverStepStartHeight = v;
                    groupsize++;
                }
            } else {
                v += 2 * charHeight;
            }
        }

        Con_DrawStringOnHUD(x, v, charHeight, horzAlign, vertAlign, text, 78, fCurrAlpha, msgwndScale, 0);

        if (reversed) {
            if (groupsize) {
                groupsize--;
                if (!groupsize)
                    v = iOverStepStartHeight;
            }
            v -= charHeight;
        } else {
            v += charHeight;
        }
    }
}

void Con_DrawNotify(int xPos, int yPos, float alpha, msgwnd_mode_t mode)
{
    if (cl_paused->current.integer && Dvar_GetBool("cg_drawpaused"))
        return;

    Con_DrawMessageWindow(&con.messageBuffer->gamemsgWindow, xPos, yPos, 12, 1, 1, alpha, 1.0f, mode);
}

void Con_DrawBoldMessages(int xPos, int yPos, float alpha, msgwnd_mode_t mode)
{
    Con_DrawMessageWindow(&con.messageBuffer->boldmsgWindow, xPos, yPos, 12, 7, 1, alpha, 1.0f, mode);
}

void Con_DrawMiniConsole(int xPos, int yPos, float alpha)
{
    if (con.messageBuffer->minicon.count != con_miniconlines->current.integer) {
        con.messageBuffer->minicon.count = con_miniconlines->current.integer;
        Con_ClearMessageWindow(&con.messageBuffer->minicon);
    }
    Con_DrawMessageWindow(&con.messageBuffer->minicon, xPos, yPos, 12, 1, 1, alpha, 1.0f, MWM_TOPDOWN);
}

void Con_DrawSubtitles(int xPos, int yPos, int charHeight, float alpha, msgwnd_mode_t mode)
{
    Con_DrawMessageWindow(&con.messageBuffer->subtitle, xPos, yPos, charHeight, 1, 1, alpha, con_subtitleScale->current.decimal, mode);
}

void Con_ToggleConsoleOutput(void)
{
    con.outputVisible = (con.outputVisible == 0) ? 1 : 0;
}

static void Con_DrawOutputScrollBar(float x, float y, float width, float height)
{
    float frac;

    x += width;
    x -= 10.0f;
    ConDraw_Box(x, y, 10.0f, height, con_outputBarColor->current.vector);
    frac = 1.0f - (float)(con.currentLine - con.display) / (con.totallines - 1);
    y = (y + height - 10.0f - y) * frac + y;
    ConDraw_Box(x, y, 10.0f, 10.0f, con_outputSliderColor->current.vector);
}

static void Con_DrawOutputText(float x, float y, float height)
{
    vec4_t color;
    int rowCount;
    int rowIndex;
    int lineIndex;

    CL_LookupColor('7', color);
    rowCount = (int)(height / 16.0f);
    lineIndex = con.display;
    if (!con.lineOffset)
        lineIndex--;
    y += height;
    for (rowIndex = 0; rowIndex < rowCount; rowIndex++, lineIndex--) {
        if (lineIndex < 0)
            break;
        if (con.currentLine - lineIndex >= con.totallines)
            continue;
        y -= 16.0f;
        {
            const short *line = &con.textBuffer[(lineIndex % con.totallines) * con.linewidth];
            SCR_DrawConsoleString((int)x, (int)y, line, con.linewidth, color);
        }
    }
}

const char *Con_GetVersionString(void)
{
    return va("Build %s %s", getBuildNumber(), "win-x86");
}

static void Con_DrawOutputVersion(float x, float y, float width, float height)
{
    const char *version;

    version = Con_GetVersionString();
    SCR_DrawSmallStringExt((int)x, (int)(height - 16.0f + y), version, con_versionColor);
}

void Con_DrawOuputWindow(void)
{
    float x;
    float y;
    float width;
    float height;

    x = con.screenMin[0];
    width = con.screenMax[0] - con.screenMin[0];
    y = con.screenMin[1] + 32.0f;
    height = con.screenMax[1] - con.screenMin[1] - 32.0f;
    ConDraw_Box(con.screenMin[0], y, width, height, con_outputWindowColor->current.vector);

    x += 6.0f;
    y += 6.0f;
    width -= 12.0f;
    height -= 12.0f;
    Con_DrawOutputVersion(x, y, width, height);
    Con_DrawOutputScrollBar(x, y, width, height);
    Con_DrawOutputText(x, y, height - 28.0f);
}

void Con_DrawSolidConsole(void)
{
    if (!(cl->keyCatchers & 1))
        con.outputVisible = 0;
    if (con.outputVisible)
        Con_DrawOuputWindow();
    Con_DrawInput();
}

void Con_DrawConsole(void)
{
    Con_CheckResize();
    if (cl->keyCatchers & 1)
        Con_DrawSolidConsole();
}

void Con_PageUp(void)
{
    con.display -= 2;
    if (con.currentLine - con.display >= con.totallines)
        con.display = con.currentLine - con.totallines + 1;
}

void Con_PageDown(void)
{
    con.display += 2;
    if (con.display > con.currentLine)
        con.display = con.currentLine;
}

void Con_Top(void)
{
    con.display = con.totallines;
    if (con.currentLine - con.totallines >= con.totallines)
        con.display = con.currentLine - con.totallines + 1;
}

void Con_Bottom(void)
{
    con.display = con.currentLine;
}

void Con_Close(void)
{
    int *hacks = (int *)legacyHacks;
    int active = hacks[1];
    if (!active)
        return;

    Field_Clear(&g_consoleField);
    Con_ClearNotify();
    Con_ClearMessageWindow(&con.messageBuffer->minicon);
    Con_ClearSubtitles();
    cl->keyCatchers &= ~1;
}

byte Con_IsActive(void)
{
    return cl->keyCatchers & 1;
}

extern const vec4_t g_color_table[8];
const vec4_t g_color_table[8] = {
    { 0.0f, 0.0f, 0.0f, 1.0f },
    { 1.0f, 0.0f, 0.0f, 1.0f },
    { 0.0f, 1.0f, 0.0f, 1.0f },
    { 1.0f, 1.0f, 0.0f, 1.0f },
    { 0.0f, 0.0f, 1.0f, 1.0f },
    { 0.0f, 1.0f, 1.0f, 1.0f },
    { 1.0f, 0.0f, 1.0f, 1.0f },
    { 1.0f, 1.0f, 1.0f, 1.0f }
};

static const vec4_t con_versionColor = { 1.0f, 1.0f, 0.0f, 1.0f };
/* Unused; original name unknown. */
extern const float con_unusedFloat4;
const float con_unusedFloat4 = 4.0f;
static const vec4_t con_inputCommandMatchColor = { 0.8f, 0.8f, 1.0f, 1.0f };
static const vec4_t con_inputDvarMatchColor = { 1.0f, 1.0f, 0.8f, 1.0f };
static const vec4_t con_inputDvarValueColor = { 1.0f, 1.0f, 1.0f, 1.0f };
static const vec4_t con_inputDvarInactiveValueColor = { 0.8f, 0.8f, 0.8f, 1.0f };
static const vec4_t con_inputDvarInfoColor = { 0.8f, 0.8f, 1.0f, 1.0f };
/* Unused; original name unknown. */
extern const float con_unusedFloats[4];
const float con_unusedFloats[4] = { 6.0f, 32.0f, 6.0f, 10.0f };

extern clientConnection_t * const clc;

// Empty and unused; original name unknown.
void Con_Stub(void)
{
}

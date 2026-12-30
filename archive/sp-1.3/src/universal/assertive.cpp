#ifndef NDEBUG	// the tools: message box with a stack trace read from the .map files
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <windows.h>
#include <direct.h>
#ifdef EFFECTSED	// decides stack slots here
#include <io.h>
#else
#include <malloc.h>
#endif
#pragma optimize("y", off) // the handler walks the stack through the frame pointers
extern "C" {

void FixWindowsDesktop()
{
    ChangeDisplaySettingsA(NULL, 0);
    HWND desktop = GetDesktopWindow();
    HDC dc = GetDC(desktop);
    WORD ramp[3][256];
    for (WORD i = 0; i < 256; ++i)
    {
        ramp[0][i] = 257 * i;
        ramp[1][i] = 257 * i;
        ramp[2][i] = 257 * i;
    }
    SetDeviceGammaRamp(dc, ramp);
    ReleaseDC(desktop, dc);
}

#ifdef COD2RADIANT
char assertWorkingDirectory[1024];

void Assert_SaveWorkingDirectory()
{
    _getcwd(assertWorkingDirectory, sizeof(assertWorkingDirectory));
}

void Assert_RestoreWorkingDirectory()
{
    _chdir(assertWorkingDirectory);
}
#endif

}

#include <new>

extern "C" void Com_Printf(const char *fmt, ...);
extern "C" void OutOfMemory(const char *file, int line);

struct LineNode
{
    char *name;
    unsigned int address;
    int line;
    LineNode *next;

    LineNode(LineNode *nextNode);
    void freeChainA();
    LineNode *destroyA(int flags);
};

LineNode::LineNode(LineNode *nextNode)
{
    next = nextNode;
}

void LineNode::freeChainA()
{
    LineNode *child = next;
    if (child)
    {
        child->freeChainA();
        operator delete(child);
    }
}

LineNode *LineNode::destroyA(int flags)
{
    if (next)
        next->destroyA(1);
    if (flags & 1)
        operator delete(this);
    return this;
}

struct SymNode
{
    char *name;
    unsigned int address;
    char *symbol;
    SymNode *next;

    SymNode(SymNode *nextNode);
    void freeChainB();
    SymNode *destroyB(int flags);
};

SymNode::SymNode(SymNode *nextNode)
{
    next = nextNode;
}

void SymNode::freeChainB()
{
    SymNode *child = next;
    if (child)
    {
        child->freeChainB();
        operator delete(child);
    }
}

SymNode *SymNode::destroyB(int flags)
{
    if (next)
        next->destroyB(1);
    if (flags & 1)
        operator delete(this);
    return this;
}

struct HashNode
{
    char *string;
    int hash;
    HashNode *next;

    HashNode(const char *name, int hashValue, HashNode *nextNode);
    void freeChain();
    HashNode *destroy(int flags);
};

struct StrTable
{
    char *moduleName;
    unsigned int base;
    unsigned int end;
    LineNode *withLines;
    SymNode *noLines;
    HashNode *buckets[256];
    unsigned int iter;
    StrTable *next;

    StrTable();
    void freeAll();
    StrTable *destroy(int flags);
};

#line 237
HashNode::HashNode(const char *name, int hashValue, HashNode *nextNode)
{
    next = nextNode;
    string = (char *)operator new(strlen(name) + 1);
    if (!string)
        OutOfMemory(__FILE__, __LINE__);
    strcpy(string, name);
    hash = hashValue;
}

void HashNode::freeChain()
{
    HashNode *child = next;
    if (child)
    {
        child->freeChain();
        operator delete(child);
    }
    operator delete(string);
}

HashNode *HashNode::destroy(int flags)
{
    if (next)
        next->destroy(1);
    operator delete(string);
    if (flags & 1)
        operator delete(this);
    return this;
}

StrTable::StrTable()
{
    moduleName = 0;
    base = 0;
    end = 0;
    withLines = 0;
    noLines = 0;
    next = 0;
    memset(buckets, 0, sizeof(buckets));
}

void StrTable::freeAll()
{
    StrTable *nextTable = next;
    if (nextTable)
    {
        nextTable->freeAll();
        operator delete(nextTable);
    }
    operator delete(moduleName);
    SymNode *list = noLines;
    if (list)
        list->destroyB(1);
    LineNode *lines = withLines;
    if (lines)
        lines->destroyA(1);
    for (iter = 0; iter < 256; ++iter)
    {
        HashNode *node = buckets[iter];
        if (node)
            node->destroy(1);
    }
}

StrTable *StrTable::destroy(int flags)
{
    freeAll();
    if (flags & 1)
        operator delete(this);
    return this;
}

static int HashString(const char *str)
{
    int hash = 0;
    for (; *str; ++str)
        hash = *str + 31337 * hash;
    return hash;
}

#line 331
char *InternString(StrTable *table, const char *str)
{
    int hash = HashString(str);
    int bucket = hash & 0xff;
    for (HashNode *node = table->buckets[bucket]; node; node = node->next)
    {
        if (node->hash == hash && !strcmp(node->string, str))
            return node->string;
    }
    if (!(table->buckets[bucket] = new HashNode(str, hash, table->buckets[bucket])))
        OutOfMemory(__FILE__, __LINE__);
    return table->buckets[bucket]->string;
}

static void ParseError(const char *text)
{
    MessageBoxA(NULL, text, ".map parse error", MB_ICONERROR);
}

static bool ReadLine(FILE *file, char *buffer, int size, bool report)
{
    if (fgets(buffer, size, file))
        return true;
    if (report)
        ParseError("Unexpected end-of-file parsing .map file");
    return false;
}

#ifdef COD2RADIANT
bool SkipLines(char *buffer, int size, FILE *file, int count)
{
    for (int i = 0; i < count; ++i)
    {
        if (!ReadLine(file, buffer, size, true))
            return false;
    }
    return true;
}

#endif
#if defined(COD2RAD) || defined(COD2RADIANT)	// older revision: the loops are written out
#define SKIP_MAP_LINES(count) \
    for (int skip = 0; skip < count; ++skip) \
    { \
        if (!ReadLine(file, lineBuffer, 0x7fff, true)) \
            return false; \
    }
#else
static bool SkipLines(char *buffer, int size, FILE *file, int count)
{
    for (int i = 0; i < count; ++i)
    {
        if (!ReadLine(file, buffer, size, true))
            return false;
    }
    return true;
}

#define SKIP_MAP_LINES(count) \
    if (!SkipLines(lineBuffer, 0x7fff, file, count)) \
        return false;
#endif

extern "C" int g_assertsDisabled = 0;
char lineBuffer[0x8000];
int marker_assertive;
extern "C" bool shouldQuitOnError = false;
bool g_assertRecursive = false;
extern "C" void (*g_assertHandler)(const char *msg) = NULL;
static StrTable *g_mapModules = NULL;
// reads a linker .map file into table; line numbers are relative to the preferred load address
static bool ParseMapFile(StrTable *table, FILE *file, int base)
{
    int loadAddress, segment, offset, value, count, fileName;
    char symbol[1024];
    char name[1024];

    lineBuffer[0x7fff] = 0;
    do
    {
        if (!ReadLine(file, lineBuffer, 0x7fff, true))
            return false;
    } while (sscanf(lineBuffer, " Preferred load address is %x\r\n", &loadAddress) != 1);
    table->base = base;
    SKIP_MAP_LINES(2)
    for (;;)
    {
        if (!ReadLine(file, lineBuffer, 0x7fff, true))
            return false;
        if (!strcmp(lineBuffer, "\r\n"))
            break;
        if (sscanf(lineBuffer, "%x:%x %xH %s %s", &segment, &offset, &value, symbol, name) != 5)
        {
            ParseError("Unknown line format in the segments section");
            return false;
        }
        if (segment == 1)
        {
#ifdef COD2RADIANT
            unsigned int end = offset + value + base + 0x1000;
#else
            unsigned int end = (unsigned int)offset + value + base + 0x1000;
#endif
            if (table->end < end)
                table->end = end;
        }
    }
    do
    {
        if (!ReadLine(file, lineBuffer, 0x7fff, true))
            return false;
    } while (!strstr(lineBuffer, "Publics by Value"));
    SKIP_MAP_LINES(1)
    for (;;)
    {
        if (!ReadLine(file, lineBuffer, 0x7fff, true))
            return false;
        if (!strcmp(lineBuffer, "\r\n"))
            break;
        if (sscanf(lineBuffer, "%x:%x %s %x", &segment, &offset, symbol, &value) != 4)
        {
            ParseError("Unknown line format in the public symbols section");
            return false;
        }
        char *objectName = strrchr(lineBuffer, ' ');
        if (!objectName || sscanf(objectName + 1, "%s", name) != 1)
        {
            ParseError("Couldn't parse file name in the public symbols section");
            return false;
        }
        table->noLines = new SymNode(table->noLines);
#line 491
        if (!table->noLines)
            OutOfMemory(__FILE__, __LINE__);
        table->noLines->name = InternString(table, name);
        table->noLines->address = value - loadAddress + base;
        table->noLines->symbol = InternString(table, symbol);
    }
    SKIP_MAP_LINES(2)
    if (!ReadLine(file, lineBuffer, 0x7fff, true))
        return false;
    if (!strcmp(lineBuffer, " Static symbols\r\n"))
    {
        SKIP_MAP_LINES(1)
        for (;;)
        {
            if (!ReadLine(file, lineBuffer, 0x7fff, false))
                break;
            if (!lineBuffer[0] || !strcmp(lineBuffer, "\r\n"))
                break;
            if (sscanf(lineBuffer, "%x:%x %s %x", &segment, &offset, symbol, &value) != 4)
            {
                ParseError("Unknown line format in the static symbols section");
                return false;
            }
            char *objectName = strrchr(lineBuffer, ' ');
            if (!objectName || sscanf(objectName + 1, "%s", name) != 1)
            {
                ParseError("Couldn't parse file name in the static symbols section");
                return false;
            }
            table->noLines = new SymNode(table->noLines);
#line 532
            if (!table->noLines)
                OutOfMemory(__FILE__, __LINE__);
            table->noLines->name = InternString(table, name);
            table->noLines->address = value;
            table->noLines->symbol = InternString(table, symbol);
        }
    }
    for (;;)
    {
        if (!ReadLine(file, lineBuffer, 0x7fff, false))
            return true;
        if (strncmp(lineBuffer, "Line numbers for ", 17))
        {
            ParseError("Expected line number section");
            return false;
        }
        char *open = strchr(lineBuffer, '(');
        if (!open)
        {
            ParseError("Couldn't find '(' for the name of the source file in line number section");
            return false;
        }
        char *close = strchr(open, ')');
        if (!close)
        {
            ParseError("Couldn't find ')' for the name of the source file in line number section");
            return false;
        }
        strncpy(name, open + 1, close - open - 1);
        name[close - open - 1] = 0;
        fileName = (int)InternString(table, name);
        SKIP_MAP_LINES(1)
        for (;;)
        {
            if (!ReadLine(file, lineBuffer, 0x7fff, false))
                break;
            if (!lineBuffer[0] || !strcmp(lineBuffer, "\r\n"))
                break;
            int segs[4], offs[4], lines[4];
            count = sscanf(lineBuffer, "%i %x:%x %i %x:%x %i %x:%x %i %x:%x\r\n", &lines[0], &segs[0], &offs[0], &lines[1], &segs[1], &offs[1], &lines[2], &segs[2], &offs[2], &lines[3], &segs[3], &offs[3]);
            if (count % 3 || count / 3 <= 0)
            {
                ParseError("unknown line format in the line number section");
                return false;
            }
            for (int i = 0; i * 3 < count; ++i)
            {
                table->withLines = new LineNode(table->withLines);
#line 596
                if (!table->withLines)
                    OutOfMemory(__FILE__, __LINE__);
                table->withLines->name = (char *)fileName;
                table->withLines->address = offs[i] + base + 0x1000;
                table->withLines->line = lines[i];
            }
        }
    }
}

// module handle of the .exe or .dll that a .map file name belongs to
static HMODULE GetModuleBase(const char *mapName)
{
    char moduleName[260];
    int length = strlen(mapName);
    int i;
    for (i = length - 1; i >= 0; --i)
    {
        if (mapName[i] == '.' || mapName[i] == '/' || mapName[i] == '\\')
            break;
    }
    if (i >= 0 && mapName[i] == '.')
        length = i;
    memcpy(moduleName, mapName, length);
    strcpy(moduleName + length, ".exe");
    HMODULE module = GetModuleHandleA(moduleName);
    if (!module)
    {
        strcpy(moduleName + length, ".dll");
        module = GetModuleHandleA(moduleName);
    }
    return module;
}

// loads every .map file found in directory
void LoadMapFilesForDir(const char *directory)
{
    WIN32_FIND_DATAA found;
    char mapName[2048];
    char path[2048];
    char pattern[2048];

    if (*directory)
        sprintf(pattern, "%s\\*.map", directory);
    else
        strcpy(pattern, "*.map");
    HANDLE find = FindFirstFileA(pattern, &found);
    if (find == INVALID_HANDLE_VALUE)
        return;
    do
    {
        HMODULE module = GetModuleBase(found.cFileName);
        if (!module)
            continue;
        strcpy(mapName, found.cFileName);
        mapName[strlen(mapName) - 4] = 0;
        StrTable *loaded;
        for (loaded = g_mapModules; loaded; loaded = loaded->next)
        {
            if (!stricmp(loaded->moduleName, mapName))
                break;
        }
        if (loaded)
            goto next;
        if (*directory)
            sprintf(path, "%s\\%s", directory, found.cFileName);
        else
            strcpy(path, found.cFileName);
        FILE *file = fopen(path, "rb");
        if (!file)
            goto next;
#line 717
        StrTable *table = new StrTable;
        if (!table)
            OutOfMemory(__FILE__, __LINE__);
        if (ParseMapFile(table, file, (int)module))
        {
            table->moduleName = InternString(table, mapName);
            table->next = g_mapModules;
            g_mapModules = table;
        }
        else
        {
            table->freeAll();
            delete table;
        }
        fclose(file);
next:;
    } while (FindNextFileA(find, &found));
    FindClose(find);
}

#ifdef COD2RAD
#define LoadMapFiles() LoadMapFilesForDir("")
#else
void LoadMapFiles()
{
#ifdef COD2RADIANT
    char directory[1024];
    _getcwd(directory, sizeof(directory));
    _chdir(assertWorkingDirectory);
#endif
    LoadMapFilesForDir("");
#ifdef COD2RADIANT
    _chdir(directory);
#endif
}
#endif

// describes the code at addr as text in dest; sets *isTop at WinMain/main or an unknown function
static int DescribeCodeAddress(char *dest, unsigned int addr, char *isTop)
{
    char symbol[1024];
    const char *moduleName;
    const char *name;
    SymNode *function;
    LineNode *lineNode;

    *isTop = 0;
    function = 0;
    moduleName = "<unknown module>";
    lineNode = 0;
    StrTable *module = g_mapModules;
    while (module && (addr < module->base || addr >= module->end))
        module = module->next;
    if (module)
    {
        moduleName = module->moduleName;
        for (SymNode *node = module->noLines; node; node = node->next)
        {
            if (node->address <= addr && (!function || function->address < node->address))
                function = node;
        }
        for (LineNode *node = module->withLines; node; node = node->next)
        {
            if (node->address <= addr && (!lineNode || lineNode->address < node->address))
                lineNode = node;
        }
    }
    char *text = dest + sprintf(dest, "%s:\t", moduleName);
    if (function)
    {
        const char *raw = function->symbol;
        if (*raw == '_' || *raw == '?')
            ++raw;
        strcpy(symbol, raw);
        char *at = strchr(symbol, '@');
        if (at)
            *at = 0;
        name = symbol;
        if (!strcmp(name, "WinMain") || !strcmp(name, "main"))
            *isTop = 1;
    }
    else
    {
        name = "<unknown function>";
        *isTop = 1;
    }
    if (lineNode)
    {
        char *file = strrchr(lineNode->name, '\\');
        text += sprintf(text, "%s\t\t...%s, line %i", name, file ? file + 1 : lineNode->name, lineNode->line);
    }
    else if (function)
    {
        char *file = strrchr(function->name, '\\');
        text += sprintf(text, "%s\t\t...%s", name, file ? file + 1 : function->name);
    }
    else
        text += sprintf(text, "%s", name);
    return (text - dest) + sprintf(text, "\n");
}

// the original calls this, it is never inlined; walks count + skip stack frames
int DoStackTrace(char *dest, int count, int skip)
{
    unsigned int *frame, returnAddress;
    LoadMapFiles();
    __asm mov frame, ebp
    char isTop = 0;
    char *out = dest;
    for (int i = 0; i < count + skip; ++i)
    {
        __asm mov ecx, frame
        __asm mov eax, [ecx]
        __asm mov frame, eax
        __asm mov eax, [ecx + 4]
        __asm mov returnAddress, eax
        if (i >= skip)
        {
            out += DescribeCodeAddress(out, returnAddress - 5, &isTop);
            if (isTop)
                break;
        }
    }
    return out - dest;
}

extern "C" {

char assertMessage[4096];

#ifndef COD2RAD
// Empty; original name unknown.
void Assert_Stub() {}

void SetAssertHandler(void (*handler)(const char *msg))
{
    g_assertHandler = handler;
}
#endif

void CopyMessageToClipboard()
{
    if (OpenClipboard(GetDesktopWindow()))
    {
        EmptyClipboard();
        HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, strlen(assertMessage) + 1);
        if (memory)
        {
            char *dest = (char *)GlobalLock(memory);
            if (dest)
            {
                strcpy(dest, assertMessage);
                GlobalUnlock(memory);
                SetClipboardData(CF_TEXT, memory);
            }
        }
        CloseClipboard();
    }
}

}

// shows the assert box; returns 0 break, 1 continue, 2 ignore from now on
static int AssertNotify(int type, int flag)
{
    if (g_assertHandler)
        g_assertHandler(assertMessage);
    const char *caption;
    switch (type)
    {
    case 0:
        caption = "ASSERTION FAILURE... (this text is on the clipboard)";
        break;
    case 1:
        caption = "SANITY CHECK FAILURE... (this text is on the clipboard)";
        break;
    default:
        caption = "INTERNAL ERROR";
        break;
    }
#ifdef COD2RADIANT
    switch (MessageBoxA(NULL, assertMessage, caption, MB_TASKMODAL | MB_SETFOREGROUND | MB_ICONHAND | MB_DEFBUTTON2 | MB_ABORTRETRYIGNORE))
    {
    case IDABORT:
#else
    switch (MessageBoxA(NULL, assertMessage, caption, MB_TASKMODAL | MB_SETFOREGROUND | MB_ICONHAND | MB_OKCANCEL))
    {
    case IDOK:
#endif
        if (flag == 1)
            break;
        ExitProcess(-1);
#ifdef COD2RADIANT
    case IDIGNORE:
        return (GetAsyncKeyState(VK_SHIFT) & 0x8000) ? 2 : 1;
#endif
    }
    return 0;
}

char assertModuleName[260];

// builds the assert text
static void BuildAssertMessage(const char *expr, const char *file, char *dest, int line, int skip)
{
    char unknown[10] = "<unknown>";
    if (!file)
        file = unknown;
    if (!expr)
        expr = unknown;
    if (!GetModuleFileNameA(NULL, assertModuleName, sizeof(assertModuleName)))
        strcpy(assertModuleName, "<unknown application>");
    char *end = dest + sprintf(dest, "Expression:\n\t%s\n\nModule:\t%s\nFile:\t%s\nLine:\t%d\n\n", expr, assertModuleName, file, line);
    DoStackTrace(end, 0x20, skip + 1);
}

extern "C" int MyAssertHandler(const char *expr, const char *file, int line, int type, int skip)
{
    static int lastAssertType;
    if (g_assertRecursive)
    {
        CopyMessageToClipboard();
        AssertNotify(lastAssertType, 1);
        BuildAssertMessage(expr, file, assertMessage, line, skip);
        Com_Printf("ASSERTBEGIN - ( Recursive assert )---------------------------------------------\n");
        Com_Printf(assertMessage);
        Com_Printf("ASSERTEND - ( Recursive assert ) ----------------------------------------------\n\n");
        exit(-1);
    }
    lastAssertType = type;
    g_assertRecursive = true;
    BuildAssertMessage(expr, file, assertMessage, line, skip);
    Com_Printf("ASSERTBEGIN -------------------------------------------------------------------\n");
    Com_Printf(assertMessage);
    Com_Printf("ASSERTEND ---------------------------------------------------------------------\n");
    shouldQuitOnError = false;
    CopyMessageToClipboard();
    int result = AssertNotify(type, 0);
    g_assertRecursive = false;
    return result;
}

#ifndef COD2RAD
extern "C" {

void RefreshQuitOnErrorCondition()
{
    shouldQuitOnError = false;
}

bool QuitOnError()
{
    shouldQuitOnError = false;
    return false;
}

}
#endif

extern "C" void OutOfMemory(const char *file, int line)
{
    Com_Printf("Out of memory: filename '%s', line %d\n", file, line);
    exit(-1);
}
#else
#include <windows.h>
#include "../qcommon/qcommon.h"

#ifdef _WIN32
static int cl_decode_count = 0;
#endif
static bool shouldQuitOnError = false;

#ifdef _WIN32
static ALIGNED(8) HWND g_hwndGame[4];
static unsigned int g_hiddenCount;

void FixWindowsDesktop();
#endif
void RefreshQuitOnErrorCondition();
bool QuitOnError();

#ifdef _WIN32
static BOOL CALLBACK HideWindowCallback( HWND hwnd, LPARAM lParam )
{
	char caption[1024];
	LONG style;
	LONG styleEx;

#ifdef COD2SP
	if ( GetWindowTextA( hwnd, caption, sizeof( caption ) ) && strcmp( caption, "Call of Duty 2" ) )
#else // !COD2SP
	if ( GetWindowTextA( hwnd, caption, sizeof( caption ) ) && strcmp( caption, "Call of Duty 2 Multiplayer" ) )
#endif // COD2SP
		return TRUE;

	style = GetWindowLongA( hwnd, GWL_STYLE );
	styleEx = GetWindowLongA( hwnd, GWL_EXSTYLE );

	if ( style & WS_VISIBLE )
	{
		g_hwndGame[g_hiddenCount++] = hwnd;
		SetWindowLongA( hwnd, GWL_STYLE, style & ~WS_VISIBLE );
		SetWindowLongA( hwnd, GWL_EXSTYLE, styleEx & ~WS_EX_TOPMOST );
	}

	return TRUE;
}

/*
============
FixWindowsDesktop

Restores the desktop mode and a linear gamma ramp after a fatal error.
============
*/
void FixWindowsDesktop()
{
	HWND hwndDesktop;
	HDC hdc;
	unsigned short ramp[3 * 256];
	unsigned short i;

	ChangeDisplaySettingsA( NULL, 0 );
	EnumThreadWindows( GetCurrentThreadId(), HideWindowCallback, 0 );

	hwndDesktop = GetDesktopWindow();
	hdc = GetDC( hwndDesktop );

	for ( i = 0; i < 256; i++ )
	{
		ramp[i] = 257 * i;
		ramp[i + 256] = 257 * i;
		ramp[i + 512] = 257 * i;
	}

	SetDeviceGammaRamp( hdc, ramp );
	ReleaseDC( hwndDesktop, hdc );
}
#endif

/*
============
RefreshQuitOnErrorCondition
============
*/
void RefreshQuitOnErrorCondition()
{
	if ( Dvar_IsSystemActive() )
#ifdef COD2SP
		shouldQuitOnError = Dvar_GetBool("QuitOnError") || Dvar_GetInt("g_connectpaths") == 2 || Dvar_GetInt("r_vc_compile") == 2;
#else // !COD2SP
		shouldQuitOnError = Dvar_GetBool("QuitOnError") || Dvar_GetInt("r_vc_compile") == 2;
#endif // COD2SP
}

/*
============
QuitOnError
============
*/
bool QuitOnError()
{
	RefreshQuitOnErrorCondition();
	return shouldQuitOnError;
}
#endif

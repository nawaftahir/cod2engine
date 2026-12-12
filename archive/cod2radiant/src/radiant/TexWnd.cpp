#include "stdafx.h"
#include "refexport.h"
#include "PatchDialog.h"
#include "SurfaceDlg.h"
#include "PrefsDlg.h"
#include "TexWnd.h"
#include "FindTextureDlg.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdio.h>
#include <malloc.h>
#include "../src/universal/assertive.h"
#include "../src/universal/com_math.h"
#include "../libs/cmdlib/cmdlib.h"
#include "../src/universal/com_files.h"
#include "../src/universal/com_memory.h"

// retail level-1 assert without a message (same shape as brush.cpp)
#define assert1(expr)  { static bool s_assertDisable = false; if (!(expr) && !s_assertDisable) { switch (MyAssertHandler(#expr, __FILE__, __LINE__, 1, 1)) { case 0: DebugBreak(); break; case 2: s_assertDisable = true; break; } } }

#define ARRAY_COUNT(a) (sizeof(a) / sizeof((a)[0]))

// Usage and locale filters are filled from deffiles; entry 0 is preset
RadiantFilterEntry usageFilters[256] = { { "all", 0 } };
RadiantFilterEntry localeFilters[256] = { { "all", 0 } };
RadiantFilterEntry surfaceTypes[23] =
{
    {"all", 0x0},
    {"asphalt", 0x1600000},
    {"bark", 0x100000},
    {"brick", 0x200000},
    {"carpet", 0x300000},
    {"cloth", 0x400000},
    {"concrete", 0x500000},
    {"dirt", 0x600000},
    {"flesh", 0x700000},
    {"foliage", 0x800000},
    {"glass", 0x900000},
    {"grass", 0xa00000},
    {"gravel", 0xb00000},
    {"ice", 0xc00000},
    {"metal", 0xd00000},
    {"mud", 0xe00000},
    {"paper", 0xf00000},
    {"plaster", 0x1000000},
    {"rock", 0x1100000},
    {"sand", 0x1200000},
    {"snow", 0x1300000},
    {"water", 0x1400000},
    {"wood", 0x1500000}
};

struct MaterialNameRemap {
    const char *shaderName;     // +0x00
    const char *materialName;   // +0x04
    MaterialNameRemap *next;    // +0x08
};

struct TexWndGlobals_stub {
    int textureOffset;          // +0x00, Q3Radiant g_nTextureOffset
    int usageCount;             // +0x04, "texWndGlobals.usageCount" assert string
    int localeCount;            // +0x08
    unsigned char usageFilter;  // +0x0c
    unsigned char localeFilter; // +0x0d
    unsigned char surfaceTypeFilter; // +0x0e
    bool filterEnabled;         // +0x0f
    CString filter;             // +0x10
    int materialCount;            // +0x14
    radMat_t *sortedMaterials[0x4000]; // +0x18
    radMat_t *qtextures;
    int decalLocaleBit;
    MaterialNameRemap *materialNameRemap;
};
TexWndGlobals_stub texWndGlobals;

// Retail texture comparator: two 32-bit entries, name pointer at +4.
// Original table names/extents are still pending broader TexWnd reconstruction.
struct TextureNameEntry { void *metadata; const char *name; };



extern "C" int CompareTextureNames(const void *left, const void *right)
{
    TextureNameEntry *a = *(TextureNameEntry * const *)left;
    TextureNameEntry *b = *(TextureNameEntry * const *)right;
    return stricmp(a->name, b->name);
}

void SortTextures()
{
    qsort(texWndGlobals.sortedMaterials, texWndGlobals.materialCount,
          sizeof(texWndGlobals.sortedMaterials[0]), CompareTextureNames);
}

// What the renderer fills in for a material (44 B on the stack in the callers);
// the two scale fields are named by the assert text in 0x004406c0.
struct RadMtlInfo {
    int unknown00, unknown04, unknown08;
    unsigned char drawFlags;
    unsigned char unknown0d;
    unsigned short unknown0e, unknown10, unknown12;
    unsigned char unknown14;
    unsigned char usage;
    unsigned short materialFlags;
    int localeBits;
    unsigned short autoTexScaleWidth;   // +0x1c
    unsigned short autoTexScaleHeight;  // +0x1e
    int pad20;
    int contents;
    int surfaceFlags;
};




int TexWnd_GetDecalLocaleBit()
{
    return texWndGlobals.decalLocaleBit;
}



// 0x00440620 (160 B incl. the 4-entry jump table; the inventory says 159)
void Texture_SetMode(int iTexMenu)
{
    int mode;
    switch (iTexMenu)
    {
    case 0x80df:
        mode = 0;
        break;
    case 0x80e0:
        mode = 1;
        break;
    case 0x80e1:
        mode = 2;
        break;
    case 0x80e2:
        mode = 3;
        break;
    default:
#line 134
        assertFailMsg(1, "unhandled case");
        return;
    }

    g_qeglobals.d_savedinfo.iTexMenu = iTexMenu;
    char *cam = (char *)g_pParentWnd->GetCamera();
    if (*(int *)(cam + 0x78) != mode)
    {
        *(int *)(cam + 0x78) = mode;
        g_nUpdateBits |= 1;
    }
}

// 0x004406c0 (297 B)
radMat_t *Editor_AddRadiantMaterial(char *name, void *handle, RadMtlInfo *mtlInfo)
{
#line 151
    assert(mtlInfo->autoTexScaleWidth != 0 && mtlInfo->autoTexScaleHeight != 0);
    radMat_t *newRadMat = new radMat_t;
#line 154
    assert(newRadMat);
    memset(newRadMat, 0, sizeof(*newRadMat));
    newRadMat->handle = handle;
    newRadMat->name = AllocMaterialString(name);
    newRadMat->inuse = 1;
    newRadMat->usage = mtlInfo->usage;
    newRadMat->localeBits = mtlInfo->localeBits;
    newRadMat->materialFlags = mtlInfo->materialFlags;
    newRadMat->drawFlags = mtlInfo->drawFlags;
    newRadMat->size[0] = mtlInfo->autoTexScaleWidth;
    newRadMat->size[1] = mtlInfo->autoTexScaleHeight;
    newRadMat->contents = mtlInfo->contents;
    newRadMat->flags = mtlInfo->surfaceFlags;
    radMat_t **head = &texWndGlobals.qtextures;
    newRadMat->next = *head;
    *head = newRadMat;
    texWndGlobals.sortedMaterials[texWndGlobals.materialCount++] = newRadMat;
    return newRadMat;
}

// 0x004407f0 (77 B)
void RadMat_Free(radMat_t *radMat)
{
#line 179
    assert(radMat);
    delete radMat;
}

// 0x00440840 (320 B)
radMat_t *Texture_GetHandle(char *name)
{
    char lowercaseName[64];
    RadMtlInfo mtlInfo;

    if (strlen(name) >= 64)
        Error("texture name '%s' is too long", name);
    strcpy(lowercaseName, name);
    strlwr(lowercaseName);
#line 195
    assert(lowercaseName[0] != '(');
    for (radMat_t *q = texWndGlobals.qtextures; q; q = q->next)
    {
        if (!stricmp(lowercaseName, q->name))
        {
            q->inuse = 1;
            if (!q->handle)
                q->handle = re.Material_RegisterHandle(lowercaseName, 3, 0);
            return q;
        }
    }
    void *handle = re.Material_RegisterHandle(lowercaseName, 3, 0);
    if (re.Material_IsDefault(handle))
        Sys_Printf("\t\t\tWARNING: Could not find material '%s'\n", name);
    re.Material_GetInfo(handle, &mtlInfo);
    return Editor_AddRadiantMaterial(lowercaseName, handle, &mtlInfo);
}


// 0x00440980 (31 B)
void Editor_AddMaterialIfNew(char *name, RadMtlInfo *mtlInfo)
{
    if (!Editor_DoesMaterialExist(name))
        Editor_AddRadiantMaterial(name, 0, mtlInfo);
}

// 0x004409a0 (563 B)
void LoadMaterialNames(void)
{
    char *buffer;
    const char *p;

#line 235
    assert1(texWndGlobals.materialNameRemap == NULL);
    if (LoadFile("MaterialNames.csv", (void **)&buffer) < 0)
        return;
    Com_BeginParseSession("MaterialNames.csv");
    Com_SetCSV(1);
    p = buffer;
    for (;;)
    {
        char *token = Com_Parse(&p);
        if (!p)
            break;
        if (token[0] == '#' || token[0] == 0)
        {
            Com_SkipRestOfLine(&p);
            continue;
        }
        char *shaderName = AllocMaterialString(token);
        char *materialName = Com_ParseOnLine(&p);
        if (!materialName)
            Error("shader name '%s' doesn't have a matching material name in MaterialNames.csv", shaderName);
        materialName = AllocMaterialString(materialName);
        strlwr(materialName);
        MaterialNameRemap *remap = new MaterialNameRemap;
        remap->shaderName = shaderName;
        remap->materialName = materialName;
        remap->next = texWndGlobals.materialNameRemap;
        texWndGlobals.materialNameRemap = remap;
        Com_SkipRestOfLine(&p);
    }
    Com_EndParseSession();
    free(buffer);
}

// 0x00440be0 (48 B)
const char *RemapMaterialName(const char *name)
{
    for (MaterialNameRemap *remap = texWndGlobals.materialNameRemap; remap; remap = remap->next)
    {
        if (!stricmp(name, remap->shaderName))
            return remap->materialName;
    }
    return name;
}

// 0x00440c10 (92 B)
radMat_t *Texture_FindRemapped(int flag, char *name)
{
    const char *base = name;
    if (!flag)
    {
        const char *pathname = name;
        const char *last = pathname;
        while (*pathname)
        {
            if (*pathname == '/' || *pathname == '\\')
                last = pathname + 1;
            ++pathname;
        }
        base = last;
        for (MaterialNameRemap *remap = texWndGlobals.materialNameRemap; remap; remap = remap->next)
        {
            if (!stricmp(base, remap->shaderName))
            {
                base = remap->materialName;
                break;
            }
        }
    }
    return Texture_GetHandle((char *)base);
}

// 0x00440c70 (48 B)
radMat_t *Editor_DoesMaterialExist(const char *name)
{
    for (radMat_t *q = texWndGlobals.qtextures; q; q = q->next)
    {
        if (!stricmp(name, q->name))
            return q;
    }
    return NULL;
}

extern int com_fileAccessed;

// 0x00440ca0 (230 B), scan materials/ for material headers and register the new ones
void Load_Materials(void)
{
    char **files;
    int fileCount;
    int file;
    RadMtlInfo info;

    files = FS_ListFiles("materials", "", FS_LIST_PURE_ONLY, &fileCount, 10);
    for (int i = 0; i < fileCount; i++)
    {
        const char *path = va("materials/%s", files[i]);
        com_fileAccessed = 1;
        FS_FOpenFileRead_Internal(path, &file, 0, FS_THREAD_MAIN);
        if (file)
        {
            int got = FS_Read(&info, sizeof(info), file);
            FS_FCloseFile(file);
            if (got == sizeof(info) && info.usage && info.localeBits && info.autoTexScaleWidth && info.autoTexScaleHeight)
            {
                char *name = files[i];
                if (!Editor_DoesMaterialExist(name))
                    Editor_AddRadiantMaterial(name, 0, &info);
            }
        }
    }
    FS_FreeFileList(files, 10);
}

// 0x00440d90 (90 B)
BOOL AppendTextureFilterMenu(HMENU hMenu, LPCSTR lpNewItem,
                            const RadiantFilterEntry *array, int count, int idBase)
{
    HMENU sub = CreateMenu();
    for (int v5 = 0; v5 < count; ++v5)
    {
        const char *name = array[v5].name;
        if (!name)
        {
            AppendMenuA(sub, MF_SEPARATOR, (UINT_PTR)name, name);
        }
        else
        {
            AppendMenuA(sub, MF_STRING, v5 + idBase, name);
        }
    }
    return AppendMenuA(hMenu, MF_POPUP, (UINT_PTR)sub, lpNewItem);
}

// 0x00440df0 (420 B)
int LoadFilterFile(char *filename, RadiantFilterEntry *table, int count, int limit, int idBase)
{
    char line[1024];

    FILE *f = fopen(filename, "rb");
    if (!f)
        Error("missing file '%s'\n", filename);
    line[1023] = 0;
    while (fgets(line, 1024, f))
    {
        if (line[1023])
        {
            fclose(f);
            Error("line longer than %i characters in '%s'\n", 4, filename);
        }
        char *p = line;
        while (isspace(*p))
            ++p;
        if (strncmp(p, "//", 2))
        {
            size_t len = strlen(p);
            while (len && isspace(p[len - 1]))
                --len;
            if (len)
            {
                p[len] = 0;
                if (count == limit)
                {
                    fclose(f);
                    Error("%i string limit exceeded in '%s'\n", limit, filename);
                }
                if (!stricmp(p, "<separator>"))
                {
                    table[count].name = 0;
                    table[count].id = -1;
                }
                else
                {
                    table[count].name = AllocMaterialString(p);
                    table[count].id = idBase++;
                }
                ++count;
            }
        }
    }
    return count;
}


// 0x00440fa0 (347 B)
void FillTextureMenu()
{
    HMENU hMenu = GetSubMenu(GetMenu(g_qeglobals.d_hwndMain), 5);
    if (!texWndGlobals.usageCount && !texWndGlobals.localeCount)
    {
        texWndGlobals.usageCount = LoadFilterFile("../deffiles/materials/usage.txt", usageFilters, 1, 256, 1);
        texWndGlobals.localeCount = LoadFilterFile("../deffiles/materials/locale.txt", localeFilters, 1, 256, 0);
    }
    AppendTextureFilterMenu(hMenu, "Usage", usageFilters, texWndGlobals.usageCount, 60000);
    AppendTextureFilterMenu(hMenu, "Locale", localeFilters, texWndGlobals.localeCount, 60256);
    AppendTextureFilterMenu(hMenu, "Surface type", surfaceTypes, 23, 60512);
    texWndGlobals.usageFilter = 0;
    texWndGlobals.localeFilter = 0;
    texWndGlobals.surfaceTypeFilter = 0;
    for (int i = 0; i < texWndGlobals.localeCount; i++)
    {
        if (localeFilters[i].name && !stricmp(localeFilters[i].name, "decal"))
            texWndGlobals.decalLocaleBit = 1 << localeFilters[i].id;
    }
    CheckMenuItem(hMenu, texWndGlobals.usageFilter + 60000, MF_CHECKED);
    CheckMenuItem(hMenu, texWndGlobals.localeFilter + 60256, MF_CHECKED);
    CheckMenuItem(hMenu, texWndGlobals.surfaceTypeFilter + 60512, MF_CHECKED);
}

// 0x00441100 (252 B), index in ebx
void Texture_SetUsageFilter(int index)
{
    Texture_ShowAllAndUpdate();
#line 471
    assert(index >= 0 && index < texWndGlobals.usageCount);
    if (index != texWndGlobals.usageFilter)
    {
        HMENU hMenu = GetSubMenu(GetMenu(g_qeglobals.d_hwndMain), 5);
        CheckMenuItem(hMenu, texWndGlobals.usageFilter + 60000, MF_UNCHECKED);
        CheckMenuItem(hMenu, index + 60000, MF_CHECKED);
        texWndGlobals.usageFilter = index;
#line 480
        assert1(texWndGlobals.usageFilter == index);
        g_nUpdateBits |= 0x10;
    }
}

// 0x00441200 (252 B), index in ebx
void Texture_SetLocaleFilter(int index)
{
    Texture_ShowAllAndUpdate();
#line 491
    assert(index >= 0 && index < texWndGlobals.localeCount);
    if (index != texWndGlobals.localeFilter)
    {
        HMENU hMenu = GetSubMenu(GetMenu(g_qeglobals.d_hwndMain), 5);
        CheckMenuItem(hMenu, texWndGlobals.localeFilter + 60256, MF_UNCHECKED);
        CheckMenuItem(hMenu, index + 60256, MF_CHECKED);
        texWndGlobals.localeFilter = index;
#line 500
        assert1(texWndGlobals.localeFilter == index);
        g_nUpdateBits |= 0x10;
    }
}

// 0x00441300 (249 B), index in ebx
void Texture_SetSurfaceTypeFilter(int index)
{
    Texture_ShowAllAndUpdate();
#line 511
    assert(index >= 0 && index < ARRAY_COUNT( surfaceTypes ));
    if (index != texWndGlobals.surfaceTypeFilter)
    {
        HMENU hMenu = GetSubMenu(GetMenu(g_qeglobals.d_hwndMain), 5);
        CheckMenuItem(hMenu, texWndGlobals.surfaceTypeFilter + 60512, MF_UNCHECKED);
        CheckMenuItem(hMenu, index + 60512, MF_CHECKED);
        texWndGlobals.surfaceTypeFilter = index;
#line 520
        assert1(texWndGlobals.surfaceTypeFilter == index);
        g_nUpdateBits |= 0x10;
    }
}

// 0x00441400 (27 B)
void Texture_ClearInUse(void)
{
    for (radMat_t *q = texWndGlobals.qtextures; q; q = q->next)
    {
        q->inuse = 0;
    }
}


// 0x00441420 (23 B)
void Texture_ResetPosition(void)
{
    SelectTexture(16, 16);
    g_qeglobals.d_texturewin.originy = 0;
}

// 0x00441440 (27 B)
void Texture_ShowAll(void)
{
    for (radMat_t *q = texWndGlobals.qtextures; q; q = q->next)
    {
        q->inuse = 1;
    }
}

// 0x00441460 (53 B), out of line: retail 0x41ba70 is a plain jmp to it
void Texture_ShowAllAndUpdate(void)
{
    Texture_ShowAll();




    Sys_Printf("Showing all textures...\n");
    g_nUpdateBits |= 0x10;
}


// Layout projections for BrushList_MarkTexturesInUse (offsets from retail).
typedef radMat_t radMat_t;

// 0x004414a0 (351 B)
void BrushList_MarkTexturesInUse(brush_t *head)
{
    for (brush_t *b = head->next; b && b != head; b = b->next)
    {
        brushdef_t *def = b->def;
        if (def->owner->eclass->fixedsize)
        {
            if (b->owner->prefab)
                BrushList_MarkTexturesInUse(&b->owner->prefab->brushes);
        }
        else if (def->patch)
        {
#line 575
            assert(def->patch->radMat);
            def->patch->radMat[g_qeglobals.activeMaterial]->inuse = 1;
        }
        else
        {
            for (int i = 0; i < def->faceCount; i++)
            {
                face_t *f = &def->faces[i];
#line 583
                assert(f->texdef[g_qeglobals.activeMaterial].radMat);
                f->texdef[g_qeglobals.activeMaterial].radMat->inuse = 1;
            }
        }
    }
}


// 0x00441600 (163 B)
void Texture_ShowInuse(void)
{
    g_qeglobals.d_texturewin.originy = 0;
    texWndGlobals.localeFilter = 0;
    texWndGlobals.usageFilter = 0;
    texWndGlobals.surfaceTypeFilter = 0;
    for (radMat_t *q = texWndGlobals.qtextures; q; q = q->next)
    {
        q->inuse = 0;
    }
    SendMessage(g_qeglobals.d_hwndStatus, 0x401, 0, (LPARAM)"Selecting active textures\n");
    BrushList_MarkTexturesInUse((brush_t *)&active_brushes);
    BrushList_MarkTexturesInUse((brush_t *)&selected_brushes);
    SortTextures();
    g_nUpdateBits |= 0x10;
    int count = 0;
    for (radMat_t *q = texWndGlobals.qtextures; q; q = q->next)
    {
        if (q->inuse)
            count++;
    }
    Sys_Printf("%d textures in use\n", count);
}


class CMainFrame;


// 0x004416b0 (152 B), texture in eax
void Texture_SetActiveLayer(radMat_t *tex)
{
    if (tex != (radMat_t *)g_qeglobals.activeMaterial || tex != (radMat_t *)g_qeglobals.activeTexdef)
    {
        g_qeglobals.activeMaterial = (int)tex;
        g_qeglobals.activeTexdef = (int)tex;
        g_qeglobals.d_texelScale = 0.25f;
        if (tex)
            g_qeglobals.d_texelScale = 16.0f;
        Surf_UpdateInspector();







        BrushList_Rebuild(&active_brushes);
        BrushList_Rebuild(&selected_brushes);
        BrushList_Rebuild(&filtered_brushes);
        SelectedFaces_SyncVersions();
        g_nUpdateBits |= 3;
    }
}

// Texture window walk state: retail passes a pointer in esi to the two functions below.
// Offsets +0x08..+0x28 are pinned by the retail loads and stores, the names are not known.
struct TexIter
{
    radMat_t *radMat;     // +0x00, "iter.radMat"
    int sortedIndex;        // +0x04, "iter->sortedIndex"
    int x;           // output x
    int y;           // output y
    int nextX;           // next x
    int nextY;           // next y
    int width;           // scaled width
    int height;           // scaled height
    int rowHeight;           // tallest entry of the current row
    int textHeight;           // value returned by the renderer call in StartPos
    float scale;         // texture scale / 100
};



// 0x00441750 (145 B), iter in esi and one stack argument
void TexWnd_SetupIter(TexIter *iter, void *font)
{
#line 678
    assert(iter);
    iter->nextX = 8;
    iter->nextY = 8;
    iter->sortedIndex = -1;
    iter->scale = (float)g_PrefsDlg.m_nTextureScale / 100.0f;
    iter->y = 0;
    iter->rowHeight = 0;
    iter->textHeight = re.R_TextHeight(font);
}

// 0x004417f0 (590 B), iter in esi
bool TexWnd_NextTexture(TexIter *iter)
{
#line 694
    assert(iter);
    for (int index = iter->sortedIndex + 1; iter->sortedIndex = index, iter->sortedIndex != texWndGlobals.materialCount; index = iter->sortedIndex + 1)
    {
#line 702
        assert(iter->sortedIndex >= 0 && iter->sortedIndex < texWndGlobals.materialCount);
        radMat_t *q = texWndGlobals.sortedMaterials[iter->sortedIndex];
        iter->radMat = q;
        if (!q->usage)
            continue;
        if (texWndGlobals.usageFilter && q->usage != usageFilters[texWndGlobals.usageFilter].id)
            continue;
        if (texWndGlobals.localeFilter && !(q->localeBits & (1 << localeFilters[texWndGlobals.localeFilter].id)))
            continue;
        if (texWndGlobals.surfaceTypeFilter && surfaceTypes[texWndGlobals.surfaceTypeFilter].id != (q->contents & 0x1f00000))
            continue;
        if (texWndGlobals.filterEnabled)
        {
            if (strnicmp(texWndGlobals.filter.GetBuffer(0), q->name, texWndGlobals.filter.GetLength()))
                continue;
        }
        else if (!q->inuse)
            continue;
        iter->width = I_fround((float)q->size[0] * iter->scale);
        iter->height = I_fround((float)q->size[1] * iter->scale);
        if (iter->nextX + iter->width > g_qeglobals.d_texturewin.width - 8 && iter->rowHeight > 0)
        {
            iter->nextX = 8;
            iter->nextY += iter->rowHeight + iter->textHeight + 4;
            iter->rowHeight = 0;
        }
        iter->x = iter->nextX;
        iter->y = iter->nextY;
        if (iter->rowHeight < iter->height)
            iter->rowHeight = iter->height;
        iter->nextX = iter->x + (iter->width < 64 ? 64 : iter->width) + 8;
        return true;
    }
    return false;
}


// 0x00441a40 (517 B), patch in eax, tex on the stack
void Texture_SetTexture(patchMesh_t *patch, texdef_t *tex)
{
    if (!tex->radMat->handle)
        tex->radMat->handle = re.Material_RegisterHandle(tex->radMat->name, 3, 0);
    g_qeglobals.d_texturewin.texdef = *tex;
    if (patch)
    {
        g_qeglobals.patchCopied = 1;
        g_qeglobals.patchWidth = patch->width;
        g_qeglobals.patchHeight = patch->height;
        for (int i = 0; i < patch->width; i++)
        {
            for (int j = 0; j < patch->height; j++)
                Vector2Copy(patch->ctrl[i][j].st[g_qeglobals.activeTexdef], g_qeglobals.patchSt[i][j]);
        }
    }
    else
        g_qeglobals.patchCopied = 0;
    g_nUpdateBits |= 0x10;
    const char *name = tex->radMat->name;
    CFindTextureDlg::updateTextures(name);
    if (!CFindTextureDlg::isOpen())
        Brush_SetTexture((const texdef_t *)tex, 1);
    TexIter iter;
    TexWnd_SetupIter(&iter, g_qeglobals.d_font_list);
    while (TexWnd_NextTexture(&iter))
    {
#line 808
        assert(iter.radMat);
        if (!stricmp(name, iter.radMat->name))
        {
            int pos = g_qeglobals.d_texturewin.originy;
            if (iter.y + iter.height + iter.textHeight + 8 > g_qeglobals.d_texturewin.height + pos)
                pos = iter.textHeight - g_qeglobals.d_texturewin.height + iter.height + iter.y + 8;
            if (iter.y < pos)
                pos = iter.y;
            CheckScroll(pos);
            return;
        }
    }
}

// 0x00441c50 (66 B), material name in ecx
void Trigger_SetCurrentDefaultMaterial(char *name)
{
    texdef_t tex;
    memset(&tex, 0, sizeof(tex));
    tex.scale[0] = 64.0f;
    tex.scale[1] = 64.0f;
    tex.radMat = Texture_GetHandle(name);
    Texture_SetTexture(0, &tex);
}

// 0x00441ca0 (63 B)
HWND FindEditPadWindow(void)
{
    HWND editPad = FindWindowA("TEditPadForm", NULL);
    HWND result = NULL;
    if (editPad)
    {
        HWND tabs = FindWindowExA(editPad, NULL, "TTabControl", NULL);
        if (tabs)
            result = FindWindowExA(tabs, NULL, "TRicherEdit", NULL);
    }
    return result;
}

// 0x00441ce0 (118 B)
void Delay(float seconds)
{
    MSG msg;
    DWORD end = (DWORD)(seconds * 1000.0f + (float)GetTickCount());
    while (GetTickCount() < end)
    {
        if (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
    }
}


// 0x00441d60 (540 B), open a shader file in the external editor at the first match
void ViewShader(const char *filename, const char *needle)
{
    CString text;
    char *buffer;
    int len = FS_ReadFile(filename, (void **)&buffer);
    if (len > 0)
        text = buffer;
    int selPos = 0;
    if (text.GetLength() > 0)
    {
        CString pattern(needle);
        CString lowerText(text);
        lowerText.MakeLower();
        pattern.MakeLower();
        int found = lowerText.Find(pattern);
        if (found >= 0)
            selPos = found;
    }
    CString command("editpad ");
    command += buffer;
    WinExec(command, SW_SHOWNORMAL);
    FS_FreeFile(buffer);
    Delay(1.5f);
    HWND hEdit = FindEditPadWindow();
    if (hEdit)
        PostMessage(hEdit, EM_SETSEL, selPos, selPos);
    else
        Sys_Printf("Unable to load shader editor.\n");
}



// 0x00441f80 (438 B), x and y come in registers
void SelectTexture(int mx, int my)
{
    TexIter iter;
    my += g_qeglobals.d_texturewin.originy;
    TexWnd_SetupIter(&iter, g_qeglobals.d_font_list);
    while (TexWnd_NextTexture(&iter))
    {
#line 920
        assert(iter.radMat);
        if (mx >= iter.x && mx < iter.x + iter.width
            && my >= iter.y && my <= iter.y + iter.height + iter.textHeight)
        {
            texdef_t tex;
            memset(&tex, 0, sizeof(tex));
            tex.radMat = iter.radMat;
            tex.scale[0] = (float)iter.radMat->size[0] * g_qeglobals.d_texelScale;
            tex.scale[1] = (float)iter.radMat->size[1] * g_qeglobals.d_texelScale;
            Texture_SetTexture(0, &tex);
            CString strTex;
            strTex.Format("%s W: %i H: %i", iter.radMat->name, iter.radMat->size[0], iter.radMat->size[1]);
            g_pParentWnd->SetStatusText(3, strTex);
            return;
        }
    }
    SendMessage(g_qeglobals.d_hwndStatus, 0x401, 0, (LPARAM)"Did not select a texture\n");
}


// 0x00442140 (94 B), position in eax
void CheckScroll(int pos)
{
    if (pos > g_qeglobals.d_texturewin.m_nTotalHeight - g_qeglobals.d_texturewin.height + 16)
        pos = g_qeglobals.d_texturewin.m_nTotalHeight - g_qeglobals.d_texturewin.height + 16;
    if (pos < 0)
        pos = 0;
    if (pos != g_qeglobals.d_texturewin.originy)
    {
        SetScrollPos(g_qeglobals.d_hwndTexture, SB_VERT, pos, TRUE);
        g_qeglobals.d_texturewin.originy = pos;
        InvalidateRect(g_qeglobals.d_hwndTexture, NULL, FALSE);
        UpdateWindow(g_qeglobals.d_hwndTexture);
    }
}

// 0x004421a0 (94 B)
void UpdateScrollRange(void)
{
    SCROLLINFO si;
    si.cbSize = sizeof(si);
    si.fMask = SIF_RANGE | SIF_PAGE;
    si.nMin = 0;
    si.nMax = g_qeglobals.d_texturewin.m_nTotalHeight + 16;
    si.nPage = g_qeglobals.d_texturewin.height;
    SetScrollInfo(g_qeglobals.d_hwndTexture, SB_VERT, &si, TRUE);
    if (g_qeglobals.d_texturewin.originy > si.nMax - si.nPage)
        CheckScroll(si.nMax - si.nPage);
}

int textures_cursorx;
int textures_cursory;

// 0x00442200 (135 B), flags in esi
void Texture_MouseDown(int flags, int x, int y)
{
    POINT pt;
    GetCursorPos(&pt);
    textures_cursorx = pt.x;
    textures_cursory = pt.y;
    if (flags == 1 || flags == 5 || flags == 9)
    {
        SelectTexture(x, y);
        Surf_UpdateInspector();
        UpdatePatchInspector();








    }
}

// Retail one-byte RET, existing accepted source.
extern "C" void Texture_MouseUp() {}

// 0x004422a0 (92 B)
void Texture_MouseMoved(int flags)
{
    int scale = 2;
    if (flags & MK_SHIFT)
        scale = 5;
    if (flags & MK_RBUTTON)
    {
        POINT pt;
        GetCursorPos(&pt);
        if (pt.y != textures_cursory)
        {
            CheckScroll(g_qeglobals.d_texturewin.originy - (pt.y - textures_cursory) * scale);
            SetCursorPos(textures_cursorx, textures_cursory);
        }
    }
}



struct TexLineVert { float x, y, z; unsigned char color[4]; };

// 0x00442300 (942 B), draw the texture tiles; the selected one gets a rectangle
void Texture_Draw2()
{
    TexIter iter;
    void *ctx = g_qeglobals.d_font_list;

    TexWnd_SetupIter(&iter, ctx);
    while (TexWnd_NextTexture(&iter))
    {
#line 1045
        assert(iter.radMat);
        int y = iter.y - g_qeglobals.d_texturewin.originy;
        if (y >= -(iter.height + iter.textHeight) && y < g_qeglobals.d_texturewin.height)
        {
            if (!iter.radMat->handle)
            {
                radMat_t *rv = Texture_GetHandle((char *)iter.radMat->name);
#line 1055
                assert(rv == iter.radMat);
#line 1056
                assert(iter.radMat->handle);
            }
            int top = y + iter.textHeight;
            re.R_AddCmdDrawStretchPic((float)iter.x, (float)top, (float)iter.width, (float)iter.height, 0.0f, 0.0f, 1.0f, 1.0f,
                        colorWhite, iter.radMat->handle);
            if (!stricmp(g_qeglobals.d_texturewin.texdef.radMat->name, iter.radMat->name))
            {
                int x0 = iter.x - 1;
                int x1 = x0 + iter.width + 2;
                int y0 = top - 1;
                int y1 = y0 + iter.height + 2;
                unsigned char color[4];
                re.ColorToBytes(g_qeglobals.d_savedinfo.colors[10], color);
                TexLineVert v[8];
                v[0].x = (float)x0; v[0].y = (float)y0; v[0].z = 0.0f; *(unsigned *)v[0].color = *(unsigned *)color;
                v[2].x = (float)x1; v[2].y = (float)y0; v[2].z = 0.0f; *(unsigned *)v[2].color = *(unsigned *)color;
                v[4].x = (float)x1; v[4].y = (float)y1; v[4].z = 0.0f; *(unsigned *)v[4].color = *(unsigned *)color;
                v[6].x = (float)x0; v[6].y = (float)y1; v[6].z = 0.0f; *(unsigned *)v[6].color = *(unsigned *)color;
                v[1] = v[2];
                v[3] = v[4];
                v[5] = v[6];
                v[7] = v[0];
                re.AddLines(4, 1, v);
            }
            re.R_DrawText(iter.radMat->name, 0x7fffffff, ctx, (float)iter.x, (float)top, 1.0f, 1.0f, g_qeglobals.d_savedinfo.colors[8], 0);
        }
    }
    g_qeglobals.d_texturewin.m_nTotalHeight = iter.rowHeight + iter.y;
}

// 0x004426b0 (47 B)
void Texture_Init(void)
{
    LoadMaterialNames();
    g_qeglobals.activeMaterial = 0;
    g_qeglobals.activeTexdef = 0;
    g_qeglobals.d_texelScale = 0.25f;
    g_qeglobals.d_texturewin.texdef.radMat = Texture_GetHandle((char *)"$default");
    Load_Materials();
}

// 0x004426e0 (372 B), free the filter menus' strings, every material and the name remaps
void Texture_FreeAll(void)
{
    int i;
    for (i = 1; i < texWndGlobals.usageCount; i++)
        delete[] usageFilters[i].name;
    texWndGlobals.usageCount = 0;
    for (i = 1; i < texWndGlobals.localeCount; i++)
        delete[] localeFilters[i].name;
    texWndGlobals.localeCount = 0;
    for (int materialIndex = 0; materialIndex < texWndGlobals.materialCount; materialIndex++)
    {
#line 1131
        assert(texWndGlobals.sortedMaterials[materialIndex]);
        delete[] texWndGlobals.sortedMaterials[materialIndex]->name;
        RadMat_Free(texWndGlobals.sortedMaterials[materialIndex]);
    }
    texWndGlobals.materialCount = 0;
    texWndGlobals.qtextures = NULL;
    if (re.Editor_FreeVertexBuffers)
        re.Editor_FreeVertexBuffers();
    while (texWndGlobals.materialNameRemap)
    {
        MaterialNameRemap *remap = texWndGlobals.materialNameRemap;
        texWndGlobals.materialNameRemap = remap->next;
        delete[] remap->shaderName;
        delete[] remap->materialName;
        delete remap;
    }
}

// Layout projection of the preferences object at 0x1233b64 (retail loads at 0x442c70, 0x442c90).








// Names follow Q3Radiant TexWnd.cpp (same shape, same globals).
// Q3 TexWnd.cpp
int g_nLastLen = 0;
int g_nTimerHandle = -1;
char g_cLastChar;

IMPLEMENT_DYNCREATE(CTexWnd, CWnd)

CTexWnd::CTexWnd()
{
    m_bNeedRange = true;
}

CTexWnd::~CTexWnd() { }

BEGIN_MESSAGE_MAP(CTexWnd, CWnd)
    ON_WM_CREATE()
    ON_WM_SIZE()
    ON_WM_PARENTNOTIFY()
    ON_WM_TIMER()
    ON_WM_KEYDOWN()
    ON_WM_KEYUP()
    ON_WM_PAINT()
    ON_WM_VSCROLL()
    ON_WM_MOUSEWHEEL()
END_MESSAGE_MAP()



// 0x004429f0 (293 B), the texture window procedure
LRESULT CALLBACK TexWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    RECT rect;
    GetClientRect(hwnd, &rect);
    switch (msg)
    {
    case WM_CREATE:
        g_qeglobals.d_hwndTexture = hwnd;
        return 0;
    case WM_DESTROY:
        return 0;
    case WM_MOUSEMOVE:
        Texture_MouseMoved(wParam);
        return 0;
    case WM_LBUTTONDOWN:
    case WM_RBUTTONDOWN:
    case WM_MBUTTONDOWN:
        SetCapture(g_qeglobals.d_hwndTexture);
        Texture_MouseDown(wParam, (short)LOWORD(lParam), (short)HIWORD(lParam) - texWndGlobals.textureOffset);
        return 0;
    case WM_LBUTTONUP:
    case WM_RBUTTONUP:
    case WM_MBUTTONUP:
        if (!(wParam & (MK_LBUTTON | MK_RBUTTON | MK_MBUTTON)))
            ReleaseCapture();
        return 0;
    case WM_MOUSEWHEEL:
        return g_pParentWnd->OnMouseWheel(LOWORD(wParam), HIWORD(wParam), CPoint(LOWORD(lParam), HIWORD(lParam)));
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

#define QE3_STYLE (WS_OVERLAPPED | WS_CLIPCHILDREN | WS_CLIPSIBLINGS | WS_VISIBLE | WS_CHILD)
#define QE3_CHILDSTYLE (QE3_STYLE | WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX)
#define QE3_SPLITTER_STYLE (WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_CLIPCHILDREN | WS_CLIPSIBLINGS)

// 0x00442b20 (189 B)
BOOL CTexWnd::PreCreateWindow(CREATESTRUCT &cs)
{
    WNDCLASS wc;
    HINSTANCE hInstance = AfxGetInstanceHandle();
    if (::GetClassInfo(hInstance, "QTEX", &wc) == FALSE)
    {
        memset(&wc, 0, sizeof(wc));
        wc.style = CS_NOCLOSE;
        wc.lpszClassName = "QTEX";
        wc.hCursor = LoadCursor(NULL, IDC_ARROW);
        wc.lpfnWndProc = TexWndProc;
        if (AfxRegisterClass(&wc) == FALSE)
            QE_Error("CZWnd RegisterClass: failed");
    }
    cs.lpszClass = "QTEX";
    cs.lpszName = "TEX";
    if (cs.style != QE3_CHILDSTYLE && cs.style != QE3_SPLITTER_STYLE)
        cs.style = QE3_STYLE;
    return CWnd::PreCreateWindow(cs);
}

// 0x00442be0 (212 B)
int CTexWnd::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    if (CWnd::OnCreate(lpCreateStruct) == -1)
        return -1;
    CRect rctEdit(8, 5, 20, 20);
    texWndGlobals.textureOffset = 0;
    rctEdit.SetRect(8, 0, 20, 20);
    m_wndFilter.Create(WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, rctEdit, this, 1201);
    m_wndFilter.ModifyStyleEx(0, WS_EX_CLIENTEDGE, 0);
    m_wndFilter.SetTexWnd(this);
    texWndGlobals.textureOffset += 25;
    if (!g_PrefsDlg.m_bTextureWindow)
    {
        m_wndFilter.ShowWindow(SW_HIDE);
        texWndGlobals.textureOffset -= 25;
    }
    ShowScrollBar(SB_VERT, g_PrefsDlg.m_bTextureScrollbar);
    m_bNeedRange = true;
    return 0;
}

// 0x00442cc0 (131 B)
void CTexWnd::OnSize(UINT nType, int cx, int cy)
{
    Default();
    CRect rctClient;
    GetClientRect(rctClient);
    m_wndFilter.SetWindowPos(NULL, rctClient.left + 8, rctClient.top + 25, rctClient.right - 16, 20, 0);
    m_bNeedRange = true;
    g_qeglobals.d_texturewin.width = cx;
    g_qeglobals.d_texturewin.height = cy;
    if (re.ResizeWindow)
        re.ResizeWindow(g_qeglobals.d_hwndTexture, cx, cy);
    InvalidateRect(NULL, FALSE);
}

// 0x00442d50 (9 B)
void CTexWnd::OnParentNotify(UINT message, LPARAM lParam)
{
    CWnd::OnParentNotify(message, lParam);
}

// 0x00442d60 (242 B)
void CTexWnd::UpdateFilter(const char *pFilter)
{
    if (g_nTimerHandle > 0)
        KillTimer(1);
    texWndGlobals.filterEnabled = false;
    if (pFilter)
    {
        texWndGlobals.filter = pFilter;
        if (texWndGlobals.filter.GetLength() > 0)
        {
            texWndGlobals.filterEnabled = true;
            int style = g_pParentWnd->CurrentStyle();
            if (style == 1 || style == 2)
            {
                if (texWndGlobals.filter.GetLength() > g_nLastLen)
                {
                    g_cLastChar = toupper(texWndGlobals.filter.GetAt(texWndGlobals.filter.GetLength() - 1));
                    if (g_cLastChar == 'N' || g_cLastChar == 'O')
                        g_nTimerHandle = SetTimer(1, 800, NULL);
                }
            }
        }
        g_nLastLen = texWndGlobals.filter.GetLength();
        SortTextures();
    }
    g_nUpdateBits |= 0x10;
}

// 0x00442e60 (111 B)
void CTexWnd::UpdatePrefs()
{
    if (!g_PrefsDlg.m_bTextureWindow)
    {
        m_wndFilter.ShowWindow(SW_HIDE);
        texWndGlobals.textureOffset = 0;
    }
    else
    {
        m_wndFilter.ShowWindow(SW_SHOW);
        texWndGlobals.textureOffset = 25;
    }
    ShowScrollBar(SB_VERT, g_PrefsDlg.m_bTextureScrollbar);
    m_bNeedRange = true;
    Invalidate();
    UpdateWindow();
}

// 0x00442ed0 (23 B)
void CTexWnd::FocusEdit()
{
    if (m_wndFilter.IsWindowVisible())
        m_wndFilter.SetFocus();
}

// 0x00442ef0 (75 B)
void CTexWnd::OnTimer(UINT nIDEvent)
{
    KillTimer(1);
    g_nLastLen = 0;
    g_nTimerHandle = -1;
    ::SetFocus(g_qeglobals.d_hwndEntity);
    ::PostMessage(g_qeglobals.d_hwndEntity, WM_CHAR, g_cLastChar, 0);
}

// 0x00442f40 (15 B)
void CTexWnd::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
    g_pParentWnd->OnKeyDown(nChar, nRepCnt, nFlags);
}

// 0x00442f50 (23 B)
void CTexWnd::OnKeyUp(UINT nChar, UINT nRepCnt, UINT nFlags)
{
    g_pParentWnd->HandleKey(nChar, nRepCnt, nFlags, false);
}





// 0x00442f70 (224 B)
void CTexWnd::OnPaint()
{
    PAINTSTRUCT ps;
    if (re.BeginWindow && re.BeginWindow(g_qeglobals.d_hwndTexture))
    {
        CDC::FromHandle(::BeginPaint(m_hWnd, &ps));
        int nOld = g_qeglobals.d_texturewin.m_nTotalHeight;
        re.BeginScene();
        re.ClearScreen(7, g_qeglobals.d_savedinfo.colors[0], 1.0f, 0);
        Texture_Draw2();
        re.EndScene();
        re.EndWindow(g_qeglobals.d_hwndTexture);
        Hunk_ClearTempMemoryInternal();

        if (g_PrefsDlg.m_bTextureScrollbar && (m_bNeedRange || g_qeglobals.d_texturewin.m_nTotalHeight != nOld))
        {
            UpdateScrollRange();
            m_bNeedRange = false;
        }
        ::EndPaint(m_hWnd, &ps);
    }
}

// 0x00443050 (229 B)
void CTexWnd::OnVScroll(UINT nSBCode, UINT nPos, CScrollBar *pScrollBar)
{
    CWnd::OnVScroll(nSBCode, nPos, pScrollBar);
    SCROLLINFO si;
    memset(&si, 0, sizeof(si));
    si.cbSize = sizeof(si);
    si.fMask = SIF_ALL;
    GetScrollInfo(SB_VERT, &si, SIF_ALL);
    int n = si.nPos;
    int next;
    switch (nSBCode)
    {
    case SB_LINEUP:
        n -= 15;
        n = n > 0 ? n : 0;
        break;
    case SB_LINEDOWN:
        next = n + 15;
        if (next < g_qeglobals.d_texturewin.m_nTotalHeight)
            n = next;
        break;
    case SB_PAGEUP:
        n -= g_qeglobals.d_texturewin.height;
        n = n > 0 ? n : 0;
        break;
    case SB_PAGEDOWN:
        next = n + g_qeglobals.d_texturewin.height;
        if (next < g_qeglobals.d_texturewin.m_nTotalHeight)
            n = next;
        break;
    case SB_THUMBPOSITION:
    case SB_THUMBTRACK:
        n = si.nTrackPos;
        break;
    }
    CheckScroll(n);
}

// 0x00443140 (34 B)
BOOL CTexWnd::OnMouseWheel(UINT nFlags, short zDelta, CPoint pt)
{
    return g_pParentWnd->OnMouseWheel(nFlags, zDelta, pt);
}


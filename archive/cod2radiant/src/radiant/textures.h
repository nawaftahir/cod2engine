#pragma once

// materials of the texture window (Q3Radiant TEXTURES.H)

struct RadiantFilterEntry {
    const char *name;
    int id;
};

struct TexCell { float st[2]; };

extern RadiantFilterEntry usageFilters[256];
extern RadiantFilterEntry localeFilters[256];
extern RadiantFilterEntry surfaceTypes[23];

int TexWnd_GetDecalLocaleBit();
void Texture_SetMode(int iTexMenu);
radMat_t *Texture_GetHandle(char *name);
void LoadMaterialNames();
radMat_t *Texture_FindRemapped(int flag, char *name);
radMat_t *Editor_DoesMaterialExist(const char *name);
void Load_Materials();
void FillTextureMenu();
void Texture_SetUsageFilter(int index);
void Texture_SetLocaleFilter(int index);
void Texture_SetSurfaceTypeFilter(int index);
void Texture_ClearInUse();
void Texture_ResetPosition();
void Texture_ShowAllAndUpdate();
void Texture_ShowInuse();
void Texture_SetActiveLayer(radMat_t *tex);
void Texture_SetTexture(patchMesh_t *patch, texdef_t *tex);
void Trigger_SetCurrentDefaultMaterial(char *name);
void SelectTexture(int mx, int my);
void CheckScroll(int pos);
void Texture_FreeAll();

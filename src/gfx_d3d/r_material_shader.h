#pragma once


union MaterialShaderPtr
{
    IDirect3DVertexShader9 *vs;
    IDirect3DPixelShader9 *ps;
};


struct MaterialShader
{
    const char *name;
    const DWORD *program;
    unsigned short programLen;
    unsigned char shaderType;
    unsigned char shaderVersion;
    MaterialShaderPtr u;
};

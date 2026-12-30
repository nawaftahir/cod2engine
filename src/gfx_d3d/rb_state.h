// some original names unknown
#pragma once
void RB_ChangeStreamSource(int streamIndex, IDirect3DVertexBuffer9 *vb, int vertexOffset, int vertexStride);
#ifdef GFX_TOOLS
void RB_ChangeState_0(int stateBits);
void RB_ChangeState_1(int stateBits);
void RB_ChangeGenTexCoords(int samplerIndex, byte genTexCoords);
void RB_ChangeColorStageState(int stageIndex, int bits);
void RB_ChangeAlphaStageState(int stageIndex, int bits);

__forceinline void RB_SetStateBits(const int *stateBits)
{
	if (stateBits[0] != dxState.refStateBits[0])
	{
		dxState.allowed.RB_ChangeState = true;
		RB_ChangeState_0(stateBits[0]);
		dxState.allowed.RB_ChangeState = false;
		dxState.refStateBits[0] = stateBits[0];
	}
	if (stateBits[1] != dxState.refStateBits[1])
	{
		dxState.allowed.RB_ChangeState = true;
		RB_ChangeState_1(stateBits[1]);
		dxState.allowed.RB_ChangeState = false;
		dxState.refStateBits[1] = stateBits[1];
	}
}

inline void RB_SetGenTexCoords(int samplerIndex, byte genTexCoords)
{
	if (dxState.genTexCoords[samplerIndex] != genTexCoords || genTexCoords == GFX_DX7_GEN_TC_TEX_SCROLL)
	{
		dxState.allowed.RB_ChangeGenTexCoords = true;
		RB_ChangeGenTexCoords(samplerIndex, genTexCoords);
		dxState.allowed.RB_ChangeGenTexCoords = false;
	}
}

inline void RB_SetColorStageState(int stageIndex, int bits)
{
	if (dxState.refColorStageBits[stageIndex] != bits)
	{
		dxState.refColorStageBits[stageIndex] = bits;
		dxState.allowed.RB_ChangeColorStageState = true;
		RB_ChangeColorStageState(stageIndex, bits);
		dxState.allowed.RB_ChangeColorStageState = false;
	}
}

inline void RB_SetAlphaStageState(int stageIndex, int bits)
{
	if (dxState.refAlphaStageBits[stageIndex] != bits)
	{
		dxState.refAlphaStageBits[stageIndex] = bits;
		dxState.allowed.RB_ChangeAlphaStageState = true;
		RB_ChangeAlphaStageState(stageIndex, bits);
		dxState.allowed.RB_ChangeAlphaStageState = false;
	}
}



























































































































































#endif

inline void RB_SetStreamSource(int streamIndex, IDirect3DVertexBuffer9 *vb, int vertexOffset, int vertexStride) // original name unknown
{
	assertInt( streamIndex >= 0 && streamIndex < 1, streamIndex );
	if (dxState.streams[streamIndex].vb != vb || dxState.streams[streamIndex].offset != vertexOffset || dxState.streams[streamIndex].stride != vertexStride)
		RB_ChangeStreamSource(streamIndex, vb, vertexOffset, vertexStride);
}

#ifdef GFX_TOOLS

inline void RB_ChangePixelShader(IDirect3DPixelShader9 *shader)
{
	if (dxState.pixelShader != shader)
	{
		assert( dx.device );
		R_DX_CALL(dx.device->SetPixelShader( shader ));
		dxState.pixelShader = shader;
	}
}




inline void RB_ChangeVertexShader(IDirect3DVertexShader9 *shader)
{
	if (dxState.vertexShader != shader)
	{
		assert( dx.device );
		R_DX_CALL(dx.device->SetVertexShader( shader ));
		dxState.vertexShader = shader;
	}
}



inline void RB_ChangeVertexDeclaration(IDirect3DVertexDeclaration9 *decl)
{
	assert( decl );
	sanity( dxState.vertexDecl == NULL || dxState.fvf == 0 );

	if (dxState.vertexDecl != decl)
	{

		assert( dx.device );
		R_DX_CALL(dx.device->SetVertexDeclaration( decl ));
		dxState.vertexDecl = decl;
		dxState.fvf = 0;
	}
}



inline void RB_SetFVF(DWORD fvf)
{
	sanity( dxState.vertexDecl == NULL || dxState.fvf == 0 );
	if (dxState.vertexDecl || dxState.fvf != fvf)
	{

		assert( dx.device );
		R_DX_CALL(dx.device->SetFVF( fvf ));
		dxState.fvf = fvf;
		dxState.vertexDecl = NULL;
	}
}
#endif

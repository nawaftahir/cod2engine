#include "r_local.h"
#include "gfx.h"
#include "rb_backend.h"
#include "rb_fog.h"




GfxFogOffset RB_FogOffset()
{
	const GfxFog *fog;
	assert( r_fog );
	if (!r_fog->current.enabled)
		return FOG_OFFSET_NONE;

	assert( backEndData );
	fog = &FOG_SETTINGS;
	assertInt( fog->techniqueOffset == FOG_OFFSET_NONE || fog->techniqueOffset == FOG_OFFSET_LINEAR || fog->techniqueOffset == FOG_OFFSET_EXP, fog->techniqueOffset );
	return fog->techniqueOffset;
}






















void RB_SetIteratorFog()
{
	const GfxFog *fog;
	float end;
	float inverseRange;

	if (tess.techType == TECHNIQUE_UNLIT)
		return;
	assert( backEndData );
	fog = &FOG_SETTINGS;
	assertInt( fog->techniqueOffset == FOG_OFFSET_NONE || fog->techniqueOffset == FOG_OFFSET_LINEAR || fog->techniqueOffset == FOG_OFFSET_EXP, fog->techniqueOffset );
	if (!fog->techniqueOffset)
		return;
	if (!fog->registered)
		return;



	assert( fog->fogStart < fog->fogEnd );
	assert( fog->density );
	assertInt( fog->techniqueOffset == FOG_OFFSET_LINEAR || fog->techniqueOffset == FOG_OFFSET_EXP, fog->techniqueOffset );
	backEnd.fogColor = fog->color.packed;
	RB_UpdateFogColor(FOG_COLOR_SRC_UNSPECIFIED);
	{
		vec4_t color;
		Byte4UnpackBgra(fog->color.array, color);
		RB_SetCodeConstantVec4(157, color);
	}
	end = r_zfar->current.value != 0.0f ? r_zfar->current.value : fog->fogEnd;
	inverseRange = 1.0f / (end - fog->fogStart);
	{
		vec4_t parameters;
		Vector4Set(parameters, -inverseRange, inverseRange * end, -fog->density, 0.0f);
		RB_SetCodeConstantVec4(156, parameters);
	}
	if (r_rendererInUse->current.integer != GFX_RENDERER_DX7)
		return;
	if (fog->techniqueOffset == FOG_OFFSET_LINEAR)
	{
		if (dxState.fog.mode != D3DFOG_LINEAR)
		{





			R_DX_CALL( dx.device->SetRenderState( D3DRS_FOGVERTEXMODE, D3DFOG_LINEAR ) );
			dxState.fog.mode = D3DFOG_LINEAR;
		}
		if (dxState.fog.start != fog->fogStart)
		{
			R_DX_CALL( dx.device->SetRenderState( D3DRS_FOGSTART, FloatAsInt( &fog->fogStart ) ) );
			dxState.fog.start = fog->fogStart;
		}
		if (dxState.fog.end != end)
		{
			R_DX_CALL( dx.device->SetRenderState( D3DRS_FOGEND, FloatAsInt( &end ) ) );
			dxState.fog.end = end;
		}
	}
	else
	{
		assertInt( fog->techniqueOffset == FOG_OFFSET_EXP, fog->techniqueOffset );
		if (dxState.fog.mode != D3DFOG_EXP)
		{

			R_DX_CALL( dx.device->SetRenderState( D3DRS_FOGVERTEXMODE, D3DFOG_EXP ) );
			dxState.fog.mode = D3DFOG_EXP;
		}
		if (dxState.fog.density != fog->density)
		{
			R_DX_CALL( dx.device->SetRenderState( D3DRS_FOGDENSITY, FloatAsInt( &fog->density ) ) );
			dxState.fog.density = fog->density;
		}
	}
}





































void RB_UpdateFogColor(FogColorSrcEnum fogColorSrc)
{
	GfxColor fogColor;

	if (!rg.fogIndex)
		return;
	if (fogColorSrc == FOG_COLOR_SRC_UNSPECIFIED)
	{
		if ((dxState.refStateBits[0] & 0xf0) == 0x20)
			fogColorSrc = FOG_COLOR_SRC_BLACK;
		else
			fogColorSrc = FOG_COLOR_SRC_STANDARD;
	}
	if (fogColorSrc == FOG_COLOR_SRC_BLACK)
	{
		fogColor.packed = 0;
	}
	else
	{
		assertInt( fogColorSrc == FOG_COLOR_SRC_STANDARD, fogColorSrc );
		fogColor.packed = backEnd.fogColor;
	}
	fogColor.array[3] = 255;
	if (dxState.fog.color.packed != fogColor.packed)
	{

		R_DX_CALL( dx.device->SetRenderState( D3DRS_FOGCOLOR, fogColor.packed ) );
		dxState.fog.color.packed = fogColor.packed;
	}
}

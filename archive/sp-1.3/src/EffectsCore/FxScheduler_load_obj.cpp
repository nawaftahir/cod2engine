#include "../qcommon/qcommon.h"
#include "../universal/com_memory.h"
#include "../universal/com_files.h"
#include "../universal/dvar.h"
#ifdef __linux__
#include "../unix/linux_local.h"
#endif
#include "FxScheduler.h"
#include "FxUtil.h"

#ifdef EFFECTSED
int Media_Register( const char *name, int type );
const char *Media_GetName( unsigned int handle );
#endif

FxScheduler *theFxScheduler = NULL;
EffectTemplate *defaultEffect = NULL;
int marker_FxScheduler_load_obj;

#ifdef EFFECTSED
// Editor allocation wrappers; names unknown.
void *FX_AllocMem( int size )
{
	return Z_Malloc(size);
}

void FX_FreeMem( void *ptr )
{
	Z_Free(ptr);
}
#else
// Original name unknown.
static void *FX_AllocMem( int size )
{
	return Hunk_AllocAlignInternal(size, 4);
}
#endif

void FX_CleanTemplate( EffectTemplate *fx )
{
	int j;

	for ( j = 0; j < fx->mPrimitiveCount; ++j )
	{
		fx->mPrimitives[j]->Shutdown();
#ifdef EFFECTSED
		Z_Free( fx->mPrimitives[j] );
#endif
	}
#ifdef EFFECTSED
	Z_Free( (void *)fx->mEffectName );
	Z_Free( fx );
#endif
}

// Original name unknown.
static bool FX_LoadEffectFile( GenericParser2 *parser, const char *strippedFileName )
{
	int fileLength;
	fileHandle_t fileHandle;
	char *bufParse;
	char fileName[64];
	char *text;

#line 78
	assert( parser );
	assert( strippedFileName );
	sprintf(fileName, "fx/%s.efx", strippedFileName);
	fileLength = FS_FOpenFileByMode(fileName, &fileHandle, FS_READ);
	if ( fileLength < 0 )
	{
		FX_Print("Effect file load failed: %s: file not found\n", fileName);
		return false;
	}
	bufParse = (char *)Hunk_AllocateTempMemoryInternal(fileLength + 1);
	FS_Read(bufParse, fileLength, fileHandle);
	FS_FCloseFile(fileHandle);
	bufParse[fileLength] = 0;
	text = bufParse;
	parser->Parse(&text, true, false);
	Hunk_FreeTempMemory(bufParse);
	return true;
}

// Empty in the editor; its name is not known.
#ifdef EFFECTSED
void FX_EmptyStub()
{
}
#else
void FX_CreateDefaultEffect()
{
	defaultEffect = FX_TryRegisterEffect("misc/missing_fx");
	if ( !defaultEffect )
		Com_Error(ERR_DROP, "^1ERROR: could not load default effect file '%s'", "misc/missing_fx");
}
#endif

#ifndef EFFECTSED
void FX_StripExtensionLower( const char *fileName, char *strippedFileName );

EffectTemplate *FX_RegisterEffect( const char *fileName )
{
	EffectTemplate *registeredEffect;
	char strippedFileName[64];

#line 134
	assert( fileName );
	if ( *fileName == '/' || *fileName == '\\' )
		fileName++;
	if ( !strnicmp( fileName, "fx/", 3 ) )
	{
		fileName += 3;
		FX_StripExtensionLower( fileName, strippedFileName );
		registeredEffect = FX_TryRegisterEffect( strippedFileName );
		if ( registeredEffect )
			return registeredEffect;
	}
	else
	{
		FX_Print( "Effect file '%s' must start with fx/.\n", fileName );
		registeredEffect = NULL;
	}
	registeredEffect = defaultEffect;
	return registeredEffect;
}
#endif

// Original name unknown.
static void FX_AddPrimitiveToEffect( EffectTemplate *fx, PrimitiveTemplate *primTemp )
{
	int count;

	count = fx->mPrimitiveCount;
	if ( count >= 24 )
	{
		FX_Print("FxScheduler:  Error--too many primitives in an effect\n");
		return;
	}
	fx->mPrimitives[count] = primTemp;
	fx->mPrimitiveCount++;
}

#ifdef EFFECTSED
// Editor functions, names unknown.
void FxScheduler::AddEditorSegments( EffectTemplate *fx )
{
	int i;

	if ( !fx )
		return;
	for ( i = 0; i < fx->mPrimitiveCount; i++ )
		CEffectSegment_Create( fx->mPrimitives[i] );
}

void FxScheduler::AddPrimitive( EffectTemplate *fx, PrimType type )
{
	PrimitiveTemplate *primTemp;

	if ( !fx )
		return;
	primTemp = (PrimitiveTemplate *)Z_Malloc(sizeof(PrimitiveTemplate));
	primTemp->Init();
	primTemp->mType = type;
	FX_AddPrimitiveToEffect(fx, primTemp);
	CEffectSegment_Create( primTemp );
}

void FxScheduler::SyncDepthHack( EffectTemplate *fx )
{
	bool flag;
	int i;

#line 419
	assert( fx );
	flag = false;
	for ( i = 0; i < fx->mPrimitiveCount; i++ )
	{
#line 425
		assert( fx->mPrimitives[i] != NULL );
		flag = flag || ( fx->mPrimitives[i]->mAttributeFlags & 1 );
	}
	for ( i = 0; i < fx->mPrimitiveCount; i++ )
	{
		fx->mPrimitives[i]->mAttributeFlags &= ~1;
		fx->mPrimitives[i]->mAttributeFlags |= flag ? 1 : 0;
	}
}

bool FxScheduler::HasDepthHack( EffectTemplate *fx )
{
	bool flag;
	int i;

#line 441
	assert( fx );
	flag = false;
	for ( i = 0; i < fx->mPrimitiveCount; i++ )
	{
#line 447
		assert( fx->mPrimitives[i] != NULL );
		flag = flag || ( fx->mPrimitives[i]->mAttributeFlags & 1 );
	}
	return flag;
}

void FxScheduler::SetDepthHack( EffectTemplate *fx, bool flag )
{
	int i;

#line 458
	assert( fx );
	for ( i = 0; i < fx->mPrimitiveCount; i++ )
	{
#line 462
		assert( fx->mPrimitives[i] != NULL );
		fx->mPrimitives[i]->mAttributeFlags &= ~1;
		fx->mPrimitives[i]->mAttributeFlags |= flag ? 1 : 0;
	}
}
#endif

#ifndef EFFECTSED
// Original name unknown.
static bool FX_HasMaterials( const PrimitiveTemplate *primTemplate )
{
	if ( !g_rendererExists )
		return true;
	if ( !primTemplate->mMediaHandles.mMediaList.size )
		return false;
	return true;
}
#endif

// Original name unknown.
static bool FX_ValidatePrimitive( const PrimitiveTemplate *primTemplate )
{
#line 492
	assert( primTemplate );
#ifndef EFFECTSED
	if ( ( primTemplate->mType == PT_PARTICLE || primTemplate->mType == PT_ORIENTEDPARTICLE || primTemplate->mType == PT_TAIL ) && !FX_HasMaterials(primTemplate) )
	{
		FX_Print("^1FX Error, no materials defined for primitive template of type '%i'\n", primTemplate->mType);
		return false;
	}
#endif
	return true;
}

EffectTemplate *FX_ParseEffect( GenericParser2 *parser, const char *name )
{
	GPGroup *primitiveGroup;
	PrimitiveTemplate *primTemplate;
	const char *grpName;
	EffectTemplate *effect;
	PrimType type;
	int len;
	GPGroup *base;
	int currentPrimitiveIndex;

#line 532
	assert( parser );
	if ( !FX_LoadEffectFile(parser, name) )
		return NULL;
	base = parser->GetBaseParseGroup();
	effect = (EffectTemplate *)FX_AllocMem(sizeof(EffectTemplate));
	len = strlen(name) + 1;
	effect->mEffectName = (char *)FX_AllocMem(len);
	strcpy((char *)effect->mEffectName, name);
	primitiveGroup = base->GetSubGroups();
	currentPrimitiveIndex = 0;
	while ( primitiveGroup )
	{
		grpName = primitiveGroup->GetName();
		if ( !strcasecmp(grpName, "particle") )
			type = PT_PARTICLE;
		else if ( !strcasecmp(grpName, "line") )
			type = PT_LINE;
		else if ( !strcasecmp(grpName, "tail") )
			type = PT_TAIL;
		else if ( !strcasecmp(grpName, "cylinder") )
			type = PT_CYLINDER;
		else if ( !strcasecmp(grpName, "emitter") )
			type = PT_EMITTER;
		else if ( !strcasecmp(grpName, "decal") )
			type = PT_DECAL;
		else if ( !strcasecmp(grpName, "orientedparticle") )
			type = PT_ORIENTEDPARTICLE;
		else if ( !strcasecmp(grpName, "fxrunner") )
			type = PT_FXRUNNER;
		else if ( !strcasecmp(grpName, "light") )
			type = PT_LIGHT;
		else if ( !strcasecmp(grpName, "cameraShake") )
			type = PT_CAMERASHAKE;
		else if ( !strcasecmp(grpName, "flash") )
			type = PT_SCREENFLASH;
		else if ( !strcasecmp(grpName, "cloud") )
			type = PT_CLOUD;
		else
			type = PT_NONE;
		if ( type )
		{
			primTemplate = (PrimitiveTemplate *)FX_AllocMem(sizeof(PrimitiveTemplate));
			primTemplate->Init();
			primTemplate->mType = type;
			primTemplate->mParentPrimIndex = currentPrimitiveIndex;
			if ( !primTemplate->ParsePrimitive(primitiveGroup) )
			{
				primTemplate->Shutdown();
				FX_CleanTemplate(effect);
				FX_Print("^1FX Error while parsing segment type '%s'\n", primitiveGroup->GetName());
				return NULL;
			}
			if ( !FX_ValidatePrimitive(primTemplate) )
			{
#ifndef EFFECTSED
				primTemplate->Shutdown();
				FX_CleanTemplate(effect);
				FX_Print("^1FX Error, invalid primitive template for effect '%s'\n", name);
#endif
				return NULL;
			}
			FX_AddPrimitiveToEffect(effect, primTemplate);
		}
		primitiveGroup = primitiveGroup->GetNext();
		++currentPrimitiveIndex;
	}
	return effect;
}

void MediaHandles::Shutdown()
{
	if ( !mMediaList.elements )
		return;
	Z_FreeInternal(mMediaList.elements);
	mMediaList.elements = NULL;
	mMediaList.size = 0;
	mMediaList.maxSize = 0;
}

void MediaHandles::AddHandle( TMediaElement item )
{
	TMediaElement *newElements;

#line 635
	assert( mMediaList.size <= mMediaList.maxSize );
	if ( mMediaList.size == mMediaList.maxSize )
	{
		if ( mMediaList.maxSize )
			mMediaList.maxSize *= 2;
		else
			mMediaList.maxSize = 4;
		newElements = (TMediaElement *)Z_MallocInternal(mMediaList.maxSize * sizeof(TMediaElement));
		if ( mMediaList.elements )
		{
			memcpy(newElements, mMediaList.elements, mMediaList.size * sizeof(TMediaElement));
			Z_FreeInternal(mMediaList.elements);
		}
		mMediaList.elements = newElements;
	}
	mMediaList.elements[mMediaList.size] = item;
	mMediaList.size++;
}

void MediaHandles::AddEffect( EffectTemplate *fx )
{
	TMediaElement item;

	item.u.fx = fx;
	AddHandle(item);
}

// Original name unknown.
void FX_StripExtensionLower( const char *fileName, char *strippedFileName )
{
#line 682
	assert( fileName );
	assert( strippedFileName );
	Com_StripExtension( fileName, strippedFileName );
	strlwr( strippedFileName );
}

#ifdef EFFECTSED
// the editor has no default effect; its version comes this late in the object
EffectTemplate *FX_RegisterEffect( const char *fileName )
{
	char strippedFileName[64];

#line 134
	assert( fileName );
	if ( *fileName == '/' || *fileName == '\\' )
		fileName++;
	if ( !strnicmp( fileName, "fx/", 3 ) )
	{
		FX_StripExtensionLower( fileName + 3, strippedFileName );
		return FX_TryRegisterEffect( strippedFileName );
	}
	FX_Print( "Effect file '%s' must start with fx/.\n", fileName );
	return NULL;
}
#endif

#ifdef EFFECTSED
void MediaHandles::Reload( int mediaType )
{
	unsigned int i;
	TMediaElement item;

	Shutdown();
	for ( i = 0; i < mNames.size(); i++ )
	{
		if ( mediaType == 2 )
		{
			item.u.fx = FX_RegisterEffect( mNames[i].c_str() );
			if ( item.u.fx )
				AddHandle( item );
		}
		else
		{
			item.data = (void *)Media_Register( mNames[i].c_str(), mediaType );
			if ( item.data )
				AddHandle( item );
		}
	}
}

void MediaHandles::SaveNames( int mediaType )
{
	int i;

	mNames.clear();
	for ( i = 0; i < mMediaList.size; i++ )
	{
		if ( mediaType == 2 )
			mNames.push_back( std::string( mMediaList.elements[i].u.fx->mEffectName ) );
		else
			mNames.push_back( std::string( Media_GetName( (unsigned int)mMediaList.elements[i].data ) ) );
	}
}

void FxScheduler::RemovePrimitive( EffectTemplate *fx, PrimitiveTemplate *prim )
{
	int i;
	ScheduledEffect **link;
	ScheduledEffect *sfx;

	if ( !fx )
		return;
	for ( i = 0; i < fx->mPrimitiveCount; i++ )
	{
		if ( prim == fx->mPrimitives[i] )
		{
			fx->mPrimitiveCount--;
			for ( ; i < fx->mPrimitiveCount; i++ )
				fx->mPrimitives[i] = fx->mPrimitives[i + 1];
			break;
		}
	}
	link = &mScheduledHead;
	while ( ( sfx = *link ) != NULL )
	{
		if ( sfx->mFx->mPrimitives[sfx->mPrimIndex] == prim )
		{
			*link = sfx->mScheduledNext;
			delete sfx;
		}
		else
			link = &sfx->mScheduledNext;
	}
	prim->Shutdown();
	Z_Free( prim );
}

void FxScheduler::ReloadMedia( EffectTemplate *fx )
{
	int i;
	PrimitiveTemplate *prim;

	if ( !fx )
		return;
	for ( i = 0; i < fx->mPrimitiveCount; i++ )
	{
		prim = fx->mPrimitives[i];
		int type = 0;
		if ( prim->mType == PT_EMITTER )
			type = 1;
		prim->mMediaHandles.Reload( type );
		prim->mImpactFxHandles.Reload( 2 );
		prim->mDeathFxHandles.Reload( 2 );
		prim->mEmitterFxHandles.Reload( 2 );
		prim->mPlayFxHandles.Reload( 2 );
	}
}

void FxScheduler::SaveMediaNames( EffectTemplate *fx )
{
	int i;
	PrimitiveTemplate *prim;

	if ( !fx )
	{
		Clean( true, NULL );
		return;
	}
	for ( i = 0; i < fx->mPrimitiveCount; i++ )
	{
		prim = fx->mPrimitives[i];
		int type = 0;
		if ( prim->mType == PT_EMITTER )
			type = 1;
		prim->mMediaHandles.SaveNames( type );
		prim->mImpactFxHandles.SaveNames( 2 );
		prim->mDeathFxHandles.SaveNames( 2 );
		prim->mEmitterFxHandles.SaveNames( 2 );
		prim->mPlayFxHandles.SaveNames( 2 );
	}
	Clean( true, fx );
}
#endif

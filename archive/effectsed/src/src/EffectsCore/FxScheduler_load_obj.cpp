#include "../qcommon/qcommon.h"
#include "../universal/com_memory.h"
#include "../universal/dvar.h"
#include "../universal/com_files.h"
#include "FxScheduler.h"

int Media_Register( const char *name, int type );
const char *Media_GetName( unsigned int handle );
EffectTemplate *FX_RegisterEffect( const char *fileName );

#include "FxTemplate.h"
#include "FxUtil.h"
int fxSchedulerLoad_unreferenced = 0; // unreferenced; its name is not known

FxScheduler *theFxScheduler = NULL;
EffectTemplate *defaultEffect = NULL;
// Editor allocation wrappers; names unknown.
void *FX_AllocMem( int size )
{
	return Z_Malloc(size);
}

void FX_FreeMem( void *ptr )
{
	Z_Free(ptr);
}

void FX_CleanTemplate( EffectTemplate *fx )
{
	int j;

	for ( j = 0; j < fx->mPrimitiveCount; ++j )
	{
		fx->mPrimitives[j]->Shutdown();
		Z_Free( fx->mPrimitives[j] );
	}
	Z_Free( (void *)fx->mEffectName );
	Z_Free( fx );
}

// Original name unknown.
static bool FX_LoadEffectFile( GenericParser2 *parser, const char *strippedFileName )
{
	int len;
	fileHandle_t f;
	char *buf;
	char path[64];
	char *text;

#line 78
	assert( parser );
	assert( strippedFileName );
	sprintf(path, "fx/%s.efx", strippedFileName);
	len = FS_FOpenFileByMode(path, &f, FS_READ);
	if ( len < 0 )
	{
		FX_Print("Effect file load failed: %s: file not found\n", path);
		return false;
	}
	buf = (char *)Hunk_AllocateTempMemoryInternal(len + 1);
	FS_Read(buf, len, f);
	FS_FCloseFile(f);
	buf[len] = 0;
	text = buf;
	parser->Parse(&text, true, false);
	Hunk_FreeTempMemory(buf);
	return true;
}

// empty in the original; its name is not known
void FX_EmptyStub()
{
}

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

static bool FX_ValidatePrimitive( const PrimitiveTemplate *primTemplate )
{
#line 492
	assert( primTemplate );
	return true;
}

EffectTemplate *FX_ParseEffect( GenericParser2 *parser, const char *name )
{
	GPGroup *primitiveGroup;
	PrimitiveTemplate *primTemplate;
	const char *grpName;
	EffectTemplate *effect;
	PrimType type;
	int currentPrimitiveIndex;

#line 532
	assert( parser );
	if ( !FX_LoadEffectFile(parser, name) )
		return NULL;
	effect = (EffectTemplate *)Z_Malloc(sizeof(EffectTemplate));
	effect->mEffectName = (char *)Z_Malloc(strlen(name) + 1);
	strcpy((char *)effect->mEffectName, name);
	currentPrimitiveIndex = 0;
	for ( primitiveGroup = parser->GetBaseParseGroup()->GetSubGroups(); primitiveGroup; primitiveGroup = primitiveGroup->GetNext() )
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
			primTemplate = (PrimitiveTemplate *)Z_Malloc(sizeof(PrimitiveTemplate));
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
				return NULL;
			FX_AddPrimitiveToEffect(effect, primTemplate);
		}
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

	item.effect = fx;
	AddHandle(item);
}

// Original name unknown; unreferenced in retail.
void FX_StripExtensionLower( const char *fileName, char *strippedFileName )
{
#line 682
	assert( fileName );
	assert( strippedFileName );
	Com_StripExtension( fileName, strippedFileName );
	strlwr( strippedFileName );
}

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

void MediaHandles::Reload( int mediaType )
{
	unsigned int i;
	TMediaElement item;

	Shutdown();
	for ( i = 0; i < mNames.size(); i++ )
	{
		if ( mediaType == 2 )
		{
			item.effect = FX_RegisterEffect( mNames[i].c_str() );
			if ( item.effect )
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
			mNames.push_back( std::string( mMediaList.elements[i].effect->mEffectName ) );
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

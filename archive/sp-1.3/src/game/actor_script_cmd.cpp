#include "g_local.h"

static const float MAYMOVE_CLOSE_DIST_SQRD = 100.0f;
static const float MAYMOVE_FAR_DIST_SQRD = 16384.0f;
static const float MAYMOVE_TRACE_HEIGHT = 128.0f;

static actor_t *__fastcall Actor_Get( scr_entref_t entref )
{
	if ( entref.classnum == 0 && g_entities[entref.entnum].actor )
	{
		return g_entities[entref.entnum].actor;
	}

	Scr_ObjectError( "not an actor" );
	return NULL;
}

static void ActorCmd_StartScriptedAnim( scr_entref_t entref )
{
	Actor_Get( entref );

	if ( Scr_GetNumParam() > 6 )
	{
		Scr_Error( "too many parameters" );
	}

	ScrCmd_animscriptedInternal( entref, qfalse );
}

static void ActorCmd_Shoot( scr_entref_t entref )
{
	actor_t *self;
	float accMod;
	vec3_t shootOverride;

	self = Actor_Get( entref );
	accMod = 1.0f;

	if ( Scr_GetNumParam() == 1 )
	{
		accMod = Scr_GetFloat( 0 );

		if ( accMod < 0.0f )
		{
			Scr_ParamError( 0, "accuracy mod must be nonnegative" );
		}
	}

	if ( Scr_GetNumParam() < 2 )
	{
		Actor_Shoot( self, accMod, NULL, qtrue );
	}
	else
	{
		Scr_GetVector( 1, shootOverride );
		Actor_Shoot( self, accMod, &shootOverride, qtrue );
	}
}

static void ActorCmd_Melee( scr_entref_t entref )
{
	actor_t *self;

	self = Actor_Get( entref );
	Actor_Melee( self );
}

static void ActorCmd_FindCoverNode( scr_entref_t entref )
{
	actor_t *self;

	self = Actor_Get( entref );
	Actor_Cover_FindCoverNode( self );
}

static void ActorCmd_FindBestCoverNode( scr_entref_t entref )
{
	actor_t *self;
	pathnode_t *node;
	pathnode_t *ignoreNode;
	pathnode_t *preferNode;
	pathnode_t *betterThenNode;
	unsigned int meaning;

	self = Actor_Get( entref );
	ignoreNode = NULL;
	preferNode = NULL;
	betterThenNode = NULL;

	switch ( Scr_GetNumParam() )
	{
	case 0:
		break;

	case 2:
		meaning = Scr_GetConstString( 0 );

		if ( meaning == scr_const.prefer )
		{
			preferNode = Scr_GetPathnode( 1 );
		}
		else if ( meaning == scr_const.ignore )
		{
			ignoreNode = Scr_GetPathnode( 1 );
		}
		else if ( meaning == scr_const.better )
		{
			betterThenNode = Scr_GetPathnode( 1 );
		}
		else
		{
			Scr_Error( "illegal call to findbestcovernode()\n" );
		}
		break;

	case 1:
		Scr_Error( "illegal call to findbestcovernode()\n" );
		return;

	default:
		Scr_Error( "illegal call to findbestcovernode()\n" );
		return;
	}

	node = Actor_Cover_FindBestCover( self, ignoreNode, preferNode, betterThenNode );

	if ( node )
	{
		Scr_AddPathnode( node );
	}
}

static void ActorCmd_GetCoverNode( scr_entref_t entref )
{
	actor_t *self;
	pathnode_t *pNode;

	self = Actor_Get( entref );
	pNode = Actor_Cover_GetCoverNode( self );

	if ( pNode )
	{
		Scr_AddPathnode( pNode );
	}
}

static void ActorCmd_UseCoverNode( scr_entref_t entref )
{
	actor_t *self;

	self = Actor_Get( entref );

	if ( Actor_KeepClaimedNode( self ) )
	{
		Scr_Error( "cannot change node when keepclaimednode is set" );
	}

	Scr_AddBool( Actor_Cover_UseCoverNode( self, Scr_GetPathnode( 0 ) ) );
}

static void ActorCmd_ReacquireStep( scr_entref_t entref )
{
	actor_t *self;

	self = Actor_Get( entref );
	Scr_AddBool( Actor_Exposed_ReacquireStep( self, Scr_GetFloat( 0 ) ) );
}

static void ActorCmd_FindReacquireNode( scr_entref_t entref )
{
	actor_t *self;

	self = Actor_Get( entref );
	Actor_Exposed_FindReacquireNode( self );
}

static void ActorCmd_GetReacquireNode( scr_entref_t entref )
{
	actor_t *self;
	pathnode_t *pNode;

	self = Actor_Get( entref );
	pNode = Actor_Exposed_GetReacquireNode( self );

	if ( pNode )
	{
		Scr_AddPathnode( pNode );
	}
}

static void ActorCmd_UseReacquireNode( scr_entref_t entref )
{
	actor_t *self;

	self = Actor_Get( entref );

	if ( Actor_KeepClaimedNode( self ) )
	{
		Scr_Error( "cannot change node when keepclaimednode is set" );
	}

	Scr_AddBool( Actor_Exposed_UseReacquireNode( self, Scr_GetPathnode( 0 ) ) );
}

static void ActorCmd_FindReacquireDirectPath( scr_entref_t entref )
{
	actor_t *self;

	self = Actor_Get( entref );
	Actor_Exposed_FindReacquireDirectPath( self );
}

static void ActorCmd_TrimPathToAttack( scr_entref_t entref )
{
	actor_t *self;

	self = Actor_Get( entref );
	Scr_AddBool( Actor_TrimPathToAttack( self ) );
}

static void ActorCmd_ReacquireMove( scr_entref_t entref )
{
	actor_t *self;

	self = Actor_Get( entref );
	Scr_AddBool( Actor_Exposed_ReacquireMove( self ) );
}

static void ActorCmd_FindReacquireProximatePath( scr_entref_t entref )
{
	actor_t *self;

	self = Actor_Get( entref );
	Actor_Exposed_FindReacquireProximatePath( self );
}

static void ActorCmd_FlagEnemyUnattackable( scr_entref_t entref )
{
	actor_t *self;

	self = Actor_Get( entref );
	Actor_FlagEnemyUnattackable( self );
}

static void ActorCmd_SetAimAnims( scr_entref_t entref )
{
	XAnimTree_s *tree;
	actor_t *self;

	self = Actor_Get( entref );
	tree = G_GetActorAnimTree( self );
	self->aimLow = Scr_GetAnim( 0, tree ).index;
	self->aimLevel = Scr_GetAnim( 1, tree ).index;
	self->aimHigh = Scr_GetAnim( 2, tree ).index;
	self->shootLow = Scr_GetAnim( 3, tree ).index;
	self->shootLevel = Scr_GetAnim( 4, tree ).index;
	self->shootHigh = Scr_GetAnim( 5, tree ).index;
}

static void ActorCmd_AimAtPos( scr_entref_t entref )
{
	actor_t *self;
	vec3_t t;
	vec3_t pos;
	vec3_t dir;
	float low;
	float level;
	float high;
	float fact;
	XAnimTree_s *pAnimTree;

	self = Actor_Get( entref );
	low = 0.0f;
	high = 0.0f;
	Scr_GetVector( 0, t );
	Sentient_GetEyePosition( self->sentient, pos );
	VectorSubtract( t, pos, dir );
	Vec3Normalize( dir );
	fact = -dir[2];

	if ( fact < 0.0f )
	{
		high = -fact;
		level = 1.0f - high;
	}
	else
	{
		low = fact;
		level = 1.0f - fact;
	}

	pAnimTree = G_GetActorAnimTree( self );
	XAnimSetCompleteGoalWeight( pAnimTree, self->aimLow, low, 0.1f, 1.0f, 0, 0, qfalse );
	XAnimSetCompleteGoalWeight( pAnimTree, self->aimLevel, level, 0.1f, 1.0f, 0, 0, qfalse );
	XAnimSetCompleteGoalWeight( pAnimTree, self->aimHigh, high, 0.1f, 1.0f, 0, 0, qfalse );
	XAnimSetGoalWeight( pAnimTree, self->shootLow, low, 0.1f, 1.0f, 0, 0, qfalse );
	XAnimSetGoalWeight( pAnimTree, self->shootLevel, level, 0.1f, 1.0f, 0, 0, qfalse );
	XAnimSetGoalWeight( pAnimTree, self->shootHigh, high, 0.1f, 1.0f, 0, 0, qfalse );
	Scr_AddFloat( 0.1f );
}

static void ActorCmd_EnterProne( scr_entref_t entref )
{
	actor_t *self;

	self = Actor_Get( entref );

	if ( ( self->fInvProneAnimLowPitch == 0.0f && self->fInvProneAnimHighPitch == 0.0f )
		|| !self->animProneLow || !self->animProneLevel || !self->animProneHigh )
	{
		Scr_Error( "Must call SetProneAnimNodes before calling EnterProne" );
	}

	G_ActorEnterProne( self, (int)( Scr_GetFloat( 0 ) * 1000.0f ) );
}

static void ActorCmd_ExitProne( scr_entref_t entref )
{
	actor_t *self;
	int iTransTime;

	self = Actor_Get( entref );
	iTransTime = (int)( Scr_GetFloat( 0 ) * 1000.0f );
	G_ActorExitProne( self, iTransTime );
}

static void ActorCmd_SetProneAnimNodes( scr_entref_t entref )
{
	XAnimTree_s *tree;
	float upAngle;
	float downAngle;
	actor_t *self;

	downAngle = Scr_GetFloat( 0 );
	upAngle = Scr_GetFloat( 1 );
	self = Actor_Get( entref );
	tree = G_GetActorAnimTree( self );

	if ( downAngle >= 0.0f )
	{
		Scr_Error( "Down angle (parameter 1) must be set to be less than 0." );
	}

	if ( upAngle <= 0.0f )
	{
		Scr_Error( "Up angle (parameter 2) must be set to be greater than 0." );
	}

	self->fInvProneAnimLowPitch = 1.0f / downAngle;
	self->fInvProneAnimHighPitch = 1.0f / upAngle;
	self->animProneLow = Scr_GetAnim( 2, tree ).index;
	self->animProneLevel = Scr_GetAnim( 3, tree ).index;
	self->animProneHigh = Scr_GetAnim( 4, tree ).index;
}

static void ActorCmd_UpdateProne( scr_entref_t entref )
{
	unsigned int animA;
	unsigned int animB;
	float goalWeight;
	float goalTime;
	float rate;
	XAnimTree_s *tree;
	actor_t *self;

	self = Actor_Get( entref );

	if ( !BG_ActorIsProne( &self->ProneInfo, level.time ) )
	{
		return;
	}

	tree = G_GetActorAnimTree( self );
	animA = Scr_GetAnim( 0, tree ).index;
	animB = Scr_GetAnim( 1, tree ).index;
	goalWeight = Scr_GetFloat( 2 );
	goalTime = Scr_GetFloat( 3 );
	rate = Scr_GetFloat( 4 );
	XAnimSetCompleteGoalWeight( tree, animA, goalWeight, goalTime, rate, 0, 0, qfalse );
	XAnimSetCompleteGoalWeight( tree, animB, goalWeight, goalTime, rate, 0, 0, qfalse );
	Actor_UpdateProneInformation( self, qfalse );
}

static void ActorCmd_SetLookAtAnimNodes( scr_entref_t entref )
{
	XAnimTree_s *tree;
	unsigned short animStraight;
	unsigned short animLeft;
	actor_t *self;

	self = Actor_Get( entref );
	tree = G_GetActorAnimTree( self );
	animStraight = Scr_GetAnim( 0, tree ).index;
	animLeft = Scr_GetAnim( 1, tree ).index;
	Actor_SetLookAtAnimNodes( self, animStraight, animLeft, Scr_GetAnim( 2, tree ).index );
}

static void ActorCmd_SetLookAt( scr_entref_t entref )
{
	vec3_t pfPosition;
	float fTurnAccel;
	actor_t *self;

	fTurnAccel = 0.0f;
	self = Actor_Get( entref );

	if ( !self->bLookAtSetup )
	{
		Scr_Error( "LookAt Called without setLookAtAnimNodes being called first." );
	}

	Scr_GetVector( 0, pfPosition );

	if ( Scr_GetNumParam() > 1 )
	{
		fTurnAccel = Scr_GetFloat( 1 );
	}

	Actor_SetLookAt( self, pfPosition, fTurnAccel );
}

static void ActorCmd_SetLookAtYawLimits( scr_entref_t entref )
{
	actor_t *self;

	self = Actor_Get( entref );
	Actor_SetLookAtYawLimits( self, Scr_GetFloat( 0 ), Scr_GetFloat( 1 ), Scr_GetFloat( 2 ) );
}

static void ActorCmd_StopLookAt( scr_entref_t entref )
{
	float fTurnAccel = 0.0f;
	actor_t *self = Actor_Get( entref );

	if ( Scr_GetNumParam() )
	{
		fTurnAccel = Scr_GetFloat( 0 );
	}

	Actor_StopLookAt( self, fTurnAccel );
}

static void ActorCmd_CanShoot( scr_entref_t entref )
{
	actor_t *self;
	vec3_t offset;
	vec3_t vTarget;
	bool canShoot;
	vec3_t vMuzzle;

	self = Actor_Get( entref );
	Scr_GetVector( 0, vTarget );

	if ( !Actor_GetMuzzleInfo( self, vMuzzle, NULL ) )
	{
		Scr_Error( va( "Couldn't find %s in entity %d", "tag_flash", self->ent->s.number ) );
	}

	if ( Scr_GetNumParam() > 1 )
	{
		Scr_GetVector( 1, offset );
		VectorAdd( vMuzzle, offset, vMuzzle );
	}

	canShoot = Actor_CanShootFrom( self, vTarget, vMuzzle );

	if ( ai_ShowCanshootChecks->current.boolean )
	{
		if ( canShoot )
		{
			G_DebugLine( vTarget, vMuzzle, colorGreen, qfalse, 30 );
		}
		else
		{
			G_DebugLine( vTarget, vMuzzle, colorRed, qfalse, 30 );
		}
	}

	Scr_AddInt( canShoot );
}

static void ActorCmd_CanSee( scr_entref_t entref )
{
	actor_t *self;
	bool bVisible;
	int iLatency;
	gentity_t *pOther;

	self = Actor_Get( entref );
	pOther = Scr_GetEntity( 0 );

	if ( pOther->sentient )
	{
		if ( Scr_GetNumParam() > 1 )
		{
			iLatency = (int)( Scr_GetFloat( 0 ) * 1000.0f );
		}
		else
		{
			iLatency = 250;
		}

		bVisible = Actor_CanSeeSentient( self, pOther->sentient, iLatency );
	}
	else
	{
		bVisible = Actor_CanSeeEntity( self, pOther );
	}

	Scr_AddBool( bVisible );
}

static void ActorCmd_DropWeapon( scr_entref_t entref )
{
	actor_t *self;
	const char *pszWeaponName;
	unsigned int sHand;
	float fVel;
	int iWeaponIndex;
	unsigned int tagName;
	gentity_t *weapEnt;
	vec3_t vDelta;

	self = Actor_Get( entref );
	pszWeaponName = Scr_GetString( 0 );

	if ( !I_stricmp( pszWeaponName, "none" ) )
	{
		return;
	}

	sHand = Scr_GetConstString( 1 );
	fVel = Scr_GetFloat( 2 );
	iWeaponIndex = G_GetWeaponIndexForName( pszWeaponName );

	if ( !iWeaponIndex )
	{
		Scr_Error( va( "unknown weapon '%s' in dropWeapon", pszWeaponName ) );
	}

	if ( sHand == scr_const.left )
	{
		tagName = scr_const.tag_weapon_left;
	}
	else if ( sHand == scr_const.right )
	{
		tagName = scr_const.tag_weapon_right;
	}
	else
	{
		tagName = 0;
	}

	weapEnt = Drop_Weapon( self->ent, iWeaponIndex, tagName );

	if ( fVel != 0.0f )
	{
		VectorCopy( self->ent->r.currentOrigin, vDelta );
		vDelta[2] += ( self->ent->r.maxs[2] - self->ent->r.mins[2] ) * 0.5f;
		VectorSubtract( weapEnt->r.currentOrigin, vDelta, vDelta );
		vDelta[2] += 2.0f;
		Vec3Normalize( vDelta );
		VectorScale( vDelta, fVel, weapEnt->s.pos.trDelta );
		weapEnt->s.pos.trTime = level.time;
	}
	else
	{
		VectorClear( weapEnt->s.pos.trDelta );
		weapEnt->s.pos.trTime = level.time;
	}
}

// Original name unknown.
static qboolean MayMove_LinesCross( const vec3_t vStart, const vec3_t vEnd, const vec3_t vOtherStart, const vec3_t vOtherEnd )
{
	float nx;
	float ny;
	float d1;
	float d2;

	nx = vOtherStart[1] - vOtherEnd[1];
	ny = vOtherEnd[0] - vOtherStart[0];

	d1 = ( vStart[0] - vOtherStart[0] ) * nx;
	d1 += ( vStart[1] - vOtherStart[1] ) * ny;
	d2 = ( vEnd[0] - vOtherStart[0] ) * nx + ( vEnd[1] - vOtherStart[1] ) * ny;
	if ( d1 * d2 >= 0.0f )
	{
		return qfalse;
	}

	ny = vEnd[0] - vStart[0];
	nx = vStart[1] - vEnd[1];

	d1 = ( vOtherStart[0] - vStart[0] ) * nx;
	d1 += ( vOtherStart[1] - vStart[1] ) * ny;
	d2 = ( vOtherEnd[0] - vStart[0] ) * nx + ( vOtherEnd[1] - vStart[1] ) * ny;
	if ( d1 * d2 >= 0.0f )
	{
		return qfalse;
	}

	return qtrue;
}

static void ActorCmd_MayMoveToPoint( scr_entref_t entref )
{
	actor_t *self;
	vec3_t vPoint;
	vec3_t vTraceEndPos;
	vec3_t vSentientOrg;
	vec3_t vEnemyOrg;
	sentient_t *sentient;
	int iTeamFlags;
	vec3_t myPos;
	vec3_t vPointLow;
	vec3_t vPointHigh;
	trace_t results;
	float stepheight;

	self = Actor_Get( entref );

	if ( self->ent->tagInfo )
	{
		Scr_AddInt( 0 );
		return;
	}

	Scr_GetVector( 0, vPoint );
	iTeamFlags = 1 << self->sentient->eTeam;

	for ( sentient = Sentient_FirstSentient( iTeamFlags ); sentient; sentient = Sentient_NextSentient( sentient, iTeamFlags ) )
	{
		if ( sentient == self->sentient || !sentient->enemy )
		{
			continue;
		}

		Sentient_GetOrigin( sentient, vSentientOrg );
		Sentient_GetOrigin( sentient->enemy, vEnemyOrg );

		if ( MayMove_LinesCross( self->ent->r.currentOrigin, vPoint, vSentientOrg, vEnemyOrg ) )
		{
			Scr_AddInt( 0 );
			return;
		}
	}

	Sentient_GetOrigin( self->sentient, myPos );
	VectorCopy( vPoint, vPointHigh );
	VectorCopy( vPoint, vPointLow );
	vPointHigh[2] += MAYMOVE_TRACE_HEIGHT;
	vPointLow[2] -= MAYMOVE_TRACE_HEIGHT;
	SV_Trace( &results, vPointHigh, vec3_origin, vec3_origin, vPointLow, entref.entnum,
		self->Physics.iTraceMask | CONTENTS_ACTOR | CONTENTS_CLIPSHOT, qfalse, NULL, qfalse );

	if ( results.allsolid )
	{
		Scr_AddInt( 0 );
		return;
	}

	stepheight = self->Physics.prone ? 10.0f : 18.0f;

	if ( !Path_PredictionTrace( myPos, vPoint, entref.entnum,
			self->Physics.iTraceMask | CONTENTS_ACTOR | CONTENTS_NONCOLLIDING, vTraceEndPos, stepheight ) )
	{
		Scr_AddInt( 0 );
		return;
	}

	if ( !Actor_PointAtGoal( vPoint, &self->codeGoal ) )
	{
		if ( !Actor_TryUseEnemyGoal( self ) || !Actor_PointAtGoal( vPoint, &self->codeGoal ) )
		{
			Scr_AddInt( 0 );
			return;
		}
	}

	self->mayMoveTime = level.time;
	Scr_AddInt( 1 );
}

static void ActorCmd_Teleport( scr_entref_t entref )
{
	actor_t *self;
	gentity_t *player;
	vec3_t vEyePos;
	vec3_t vSpawnPos;
	vec3_t vAngles;
	const float *angles;
	gentity_t *ent;
	float distSquared;

	self = Actor_Get( entref );
	ent = self->ent;
	angles = NULL;
	Scr_GetVector( 0, vSpawnPos );

	if ( Scr_GetNumParam() > 1 )
	{
		Scr_GetVector( 1, vAngles );
		angles = vAngles;
	}

	if ( level.loading == LOADING_DONE )
	{
		distSquared = Vec3DistanceSq( vSpawnPos, ent->r.currentOrigin );

		if ( distSquared > MAYMOVE_CLOSE_DIST_SQRD )
		{
			player = G_Find( NULL, offsetof( gentity_t, classname ), scr_const.player );
			Sentient_GetEyePosition( player->sentient, vEyePos );

			if ( PointCouldSeeSpawn( vEyePos, vSpawnPos, player->s.number, entref.entnum ) )
			{
				Com_DPrintf( "Teleport failed because player could see goal pos.\n" );
				Scr_AddInt( 0 );
				return;
			}

			if ( PointCouldSeeSpawn( vEyePos, ent->r.currentOrigin, player->s.number, entref.entnum ) )
			{
				Com_DPrintf( "Teleport failed because player could see actor.\n" );
				Scr_AddInt( 0 );
				return;
			}

			if ( distSquared > MAYMOVE_FAR_DIST_SQRD )
			{
				ent->s.eFlags ^= EF_TELEPORT_BIT;
			}
		}
		else if ( Actor_HasPath( self ) && self->Path.iPathEndTime )
		{
			Com_DPrintf( "Teleport failed because actor in mid-stopping.\n" );
			Scr_AddInt( 0 );
			return;
		}
	}

	G_SetOrigin( ent, vSpawnPos );
	VectorClear( self->Physics.vVelocity );
	VectorClear( self->Physics.vWishDelta );

	if ( angles )
	{
		G_SetAngle( ent, angles );
		Actor_SetDesiredAngles( &self->CodeOrient, ent->r.currentAngles[0], ent->r.currentAngles[1] );
		Actor_SetLookAngles( self, ent->r.currentAngles[0], ent->r.currentAngles[1] );
	}

	Sentient_InvalidateNearestNode( self->sentient );
	Actor_ClearPath( self );
	Sentient_NearestNode( self->sentient );
	Scr_AddInt( 1 );
}

static void ActorCmd_WithinApproxPathDist( scr_entref_t entref )
{
	actor_t *self;

	self = Actor_Get( entref );
	Scr_AddFloat( Path_WithinApproxDist( &self->Path, Scr_GetFloat( 0 ) ) );
}

static void ActorCmd_IsPathDirect( scr_entref_t entref )
{
	actor_t *self;

	self = Actor_Get( entref );

	if ( Actor_HasPath( self ) )
	{
		Scr_AddInt( Path_CompleteLookahead( &self->Path ) );
	}
	else
	{
		Scr_AddInt( 0 );
	}
}

static void ActorCmd_AllowedStances( scr_entref_t entref )
{
	actor_t *self;
	int i;
	int iNumParam;
	unsigned int str;

	self = Actor_Get( entref );
	iNumParam = Scr_GetNumParam();

	if ( iNumParam < 1 )
	{
		Scr_Error( "no stances given in allowedStances()\n" );
	}

	self->eAllowedStances = STANCE_BAD;

	for ( i = 0; i < iNumParam; i++ )
	{
		str = Scr_GetConstString( i );

		if ( str == scr_const.stand )
		{
			self->eAllowedStances = (ai_stance_t)( self->eAllowedStances | STANCE_STAND );
		}
		else if ( str == scr_const.crouch )
		{
			self->eAllowedStances = (ai_stance_t)( self->eAllowedStances | STANCE_CROUCH );
		}
		else if ( str == scr_const.prone )
		{
			self->eAllowedStances = (ai_stance_t)( self->eAllowedStances | STANCE_PRONE );
		}
		else
		{
			Scr_Error( va( "invalid stance '%s' in allowedStances()\n", SL_ConvertToString( str ) ) );
		}
	}

	if ( self->eAllowedStances == STANCE_BAD )
	{
		self->eAllowedStances = STANCE_ANY;
		Scr_Error( "no allowed stances given" );
	}
}

static void ActorCmd_IsStanceAllowed( scr_entref_t entref )
{
	actor_t *self;
	unsigned int str;
	int stance;
	int allowed;

	self = Actor_Get( entref );
	str = Scr_GetConstString( 0 );
	stance = STANCE_BAD;

	if ( str == scr_const.stand )
	{
		stance = STANCE_STAND;
	}
	else if ( str == scr_const.crouch )
	{
		stance = STANCE_CROUCH;
	}
	else if ( str == scr_const.prone )
	{
		stance = STANCE_PRONE;
	}
	else
	{
		Scr_Error( va( "invalid stance '%s' in isStanceAllowed()\n", SL_ConvertToString( str ) ) );
	}

	allowed = STANCE_ANY;

	if ( Actor_HasPath( self ) )
	{
		allowed = Path_AllowedStancesForPath( &self->Path );
	}
	else if ( self->sentient->pClaimedNode && Actor_PointNearNode( self->ent->r.currentOrigin, self->sentient->pClaimedNode ) )
	{
		allowed = Path_AllowedStancesForNode( self->sentient->pClaimedNode );
	}

	if ( self->eAllowedStances & allowed )
	{
		allowed &= self->eAllowedStances;
	}
	else
	{
		allowed = self->eAllowedStances;
	}

	if ( stance & allowed )
	{
		Scr_AddInt( 1 );
	}
	else
	{
		Scr_AddInt( 0 );
	}
}

static void ActorCmd_IsSuppressed( scr_entref_t entref )
{
	actor_t *self;

	self = Actor_Get( entref );
	Scr_AddInt( Actor_IsSuppressed( self ) );
}

static void ActorCmd_CheckGrenadeThrow( scr_entref_t entref )
{
	actor_t *self;
	vec3_t vHandOffset;
	unsigned int method;
	vec3_t vStandPos;

	self = Actor_Get( entref );
	Scr_GetVector( 0, vHandOffset );
	method = Scr_GetConstString( 1 );

	if ( !self->sentient->enemy || self->iGrenadeAmmo <= 0 )
	{
		return;
	}

	VectorCopy( self->ent->r.currentOrigin, vStandPos );
	self->bGrenadeTossValid = Actor_Grenade_CheckToss( self, vStandPos, vHandOffset, method,
		self->vGrenadeTossPos, self->vGrenadeTossVel, qfalse );

	if ( self->bGrenadeTossValid )
	{
		Scr_SetString( &self->GrenadeTossMethod, method );
		Scr_AddVector( self->vGrenadeTossVel );
	}
}

static void ActorCmd_CheckGrenadeThrowPos( scr_entref_t entref )
{
	actor_t *self;
	vec3_t vHandOffset;
	unsigned int method;
	vec3_t vStandPos;
	vec3_t vTargetPos;

	self = Actor_Get( entref );
	Scr_GetVector( 0, vHandOffset );
	method = Scr_GetConstString( 1 );
	Scr_GetVector( 2, vTargetPos );

	if ( self->iGrenadeAmmo <= 0 )
	{
		return;
	}

	VectorCopy( self->ent->r.currentOrigin, vStandPos );
	VectorCopy( vTargetPos, self->vGrenadeTargetPos );
	self->bGrenadeTossValid = Actor_Grenade_CheckTossPos( self, vStandPos, vHandOffset, vTargetPos, method,
		self->vGrenadeTossPos, self->vGrenadeTossVel, qfalse );

	if ( self->bGrenadeTossValid )
	{
		Scr_SetString( &self->GrenadeTossMethod, method );
		Scr_AddVector( self->vGrenadeTossVel );
	}
}

static void ActorCmd_ThrowGrenade( scr_entref_t entref )
{
	actor_t *self;
	vec3_t vHandPos;
	vec3_t vOrigin;
	vec3_t vVelocity;
	qboolean tossValid;

	self = Actor_Get( entref );

	if ( self->ent->health <= 0 )
	{
		self->bGrenadeTossValid = qfalse;
		Scr_SetString( &self->GrenadeTossMethod, 0 );
		return;
	}

	if ( !self->pGrenade && !self->bGrenadeTossValid )
	{
		self->bGrenadeTossValid = qfalse;
		Scr_SetString( &self->GrenadeTossMethod, 0 );
		return;
	}

	tossValid = qfalse;

	if ( self->bGrenadeTargetValid )
	{
		G_DObjGetWorldTagPos( self->ent, scr_const.grenade_return_hand_tag, vHandPos );
		tossValid = Actor_Grenade_CheckTossPos( self, vHandPos, vec3_origin, self->vGrenadeTargetPos,
			self->GrenadeTossMethod, vOrigin, vVelocity, qtrue );
	}

	if ( !tossValid )
	{
		VectorCopy( self->vGrenadeTossPos, vOrigin );
		VectorCopy( self->vGrenadeTossVel, vVelocity );
	}

	if ( self->pGrenade && self->eState[self->iSimulatedStateLevel] == AIS_GRENADE_RESPONSE )
	{
		Actor_Grenade_Detach( self );
		VectorCopy( vOrigin, self->pGrenade->s.pos.trBase );
		VectorCopy( vOrigin, self->pGrenade->r.currentOrigin );
		VectorCopy( vVelocity, self->pGrenade->s.pos.trDelta );
		self->pGrenade->parent = self->ent;
		self->pGrenade->r.ownerNum = self->ent->s.number;
		SV_LinkEntity( self->pGrenade );
	}
	else
	{
		if ( !self->iGrenadeWeaponIndex )
		{
			Scr_Error( va( "Actor [%s] doesn't have a grenade weapon set.", SL_ConvertToString( self->ent->classname ) ) );
		}

		fire_grenade( self->ent, vOrigin, vVelocity, self->iGrenadeWeaponIndex, 5000 );

		if ( self->iGrenadeAmmo > 0 )
		{
			self->iGrenadeAmmo--;
		}
	}

	self->bGrenadeTossValid = qfalse;
	Scr_SetString( &self->GrenadeTossMethod, 0 );
}

static void ActorCmd_PickUpGrenade( scr_entref_t entref )
{
	actor_t *self;

	self = Actor_Get( entref );

	if ( self->pGrenade )
	{
		Actor_Grenade_Attach( self );
	}
}

static void ActorCmd_UseTurret( scr_entref_t entref )
{
	gentity_t *pTurret;
	actor_t *self;

	self = Actor_Get( entref );
	pTurret = Scr_GetEntity( 0 );

	if ( !pTurret->pTurretInfo )
	{
		Scr_ParamError( 0, "can only use a turret" );
	}

	Scr_AddBool( Actor_UseTurret( self, pTurret ) );
}

static void ActorCmd_StopUseTurret( scr_entref_t entref )
{
	actor_t *self;

	self = Actor_Get( entref );
	Actor_StopUseTurret( self );
}

static void ActorCmd_CanUseTurret( scr_entref_t entref )
{
	gentity_t *pTurret;
	actor_t *self;

	self = Actor_Get( entref );
	pTurret = Scr_GetEntity( 0 );

	if ( !pTurret->pTurretInfo )
	{
		Scr_ParamError( 0, "can only use a turret" );
	}

	Scr_AddBool( turret_canuse( self, pTurret ) );
}

static void ActorCmd_TraverseMode( scr_entref_t entref )
{
	actor_t *self;
	unsigned int mode;

	self = Actor_Get( entref );
	mode = Scr_GetConstString( 0 );

	if ( mode == scr_const.gravity )
	{
		self->eTraverseMode = AI_TRAVERSE_GRAVITY;
	}
	else if ( mode == scr_const.nogravity )
	{
		self->eTraverseMode = AI_TRAVERSE_NOGRAVITY;
	}
	else if ( mode == scr_const.noclip )
	{
		self->eTraverseMode = AI_TRAVERSE_NOCLIP;
	}
	else
	{
		Scr_Error( "traverseMode must be 'gravity', 'nogravity', or 'noclip'\n" );
	}
}

static void ActorCmd_AnimMode( scr_entref_t entref )
{
	actor_t *self;
	unsigned int mode;

	self = Actor_Get( entref );
	mode = Scr_GetConstString( 0 );

	if ( mode == scr_const.nophysics )
	{
		self->eScriptSetAnimMode = AI_ANIM_NOPHYSICS;
		self->ent->flags |= FL_NO_AUTO_ANIM_UPDATE;
		return;
	}

	self->ent->flags &= ~FL_NO_AUTO_ANIM_UPDATE;

	if ( mode == scr_const.gravity )
	{
		self->eScriptSetAnimMode = AI_ANIM_USE_BOTH_DELTAS;
	}
	else if ( mode == scr_const.nogravity )
	{
		self->eScriptSetAnimMode = AI_ANIM_USE_BOTH_DELTAS_NOGRAVITY;
	}
	else if ( mode == scr_const.angle_deltas )
	{
		self->eScriptSetAnimMode = AI_ANIM_USE_ANGLE_DELTAS;
	}
	else if ( mode == scr_const.zonly_physics )
	{
		self->eScriptSetAnimMode = AI_ANIM_USE_BOTH_DELTAS_ZONLY_PHYSICS;
	}
	else if ( mode == scr_const.none )
	{
		self->eScriptSetAnimMode = AI_ANIM_UNKNOWN;
	}
	else
	{
		Scr_Error( "illegal call to animmode()\n" );
	}
}

static void ActorCmd_OrientMode( scr_entref_t entref )
{
	actor_t *self;
	unsigned int mode;
	vec3_t v;
	vec3_t delta;
	vec3_t point;

	self = Actor_Get( entref );
	mode = Scr_GetConstString( 0 );

	if ( mode == scr_const.face_angle )
	{
		self->ScriptOrient.eMode = AI_ORIENT_DONT_CHANGE;
		Actor_SetDesiredAngles( &self->ScriptOrient, 0.0f, Scr_GetFloat( 1 ) );
	}
	else if ( mode == scr_const.face_current )
	{
		self->ScriptOrient.eMode = AI_ORIENT_DONT_CHANGE;
		self->ScriptOrient.fDesiredBodyYaw = self->fDesiredBodyYaw;
	}
	else if ( mode == scr_const.face_direction )
	{
		Scr_GetVector( 1, v );

		if ( v[0] == 0.0f && v[1] == 0.0f )
		{
			Scr_Error( "cannot face (0, 0, *)" );
		}

		self->ScriptOrient.eMode = AI_ORIENT_DONT_CHANGE;
		Actor_FaceVector( &self->ScriptOrient, v );
	}
	else if ( mode == scr_const.face_enemy )
	{
		self->ScriptOrient.eMode = AI_ORIENT_TO_ENEMY;
	}
	else if ( mode == scr_const.face_enemy_or_motion )
	{
		self->ScriptOrient.eMode = AI_ORIENT_TO_ENEMY_OR_MOTION;
	}
	else if ( mode == scr_const.face_goal )
	{
		self->ScriptOrient.eMode = AI_ORIENT_TO_GOAL;
	}
	else if ( mode == scr_const.face_motion )
	{
		self->ScriptOrient.eMode = AI_ORIENT_TO_MOTION;
	}
	else if ( mode == scr_const.face_point )
	{
		Scr_GetVector( 1, point );
		VectorSubtract( point, self->ent->r.currentOrigin, delta );
		self->ScriptOrient.eMode = AI_ORIENT_DONT_CHANGE;

		if ( delta[0] * delta[0] + delta[1] * delta[1] >= 1.0f )
		{
			Actor_FaceVector( &self->ScriptOrient, delta );
		}
	}
	else if ( mode == scr_const.face_default )
	{
		Actor_ClearScriptOrient( self );
	}
	else
	{
		Scr_Error( "orientMode must be 'face angle', 'face current', 'face direction', 'face enemy', 'face enemy or motion', "
			"'face goal', 'face motion', 'face point', or 'face default'\n"
			"'face direction' and 'face point' take a second argument that is a vector giving the way to face\n"
			"'face angle' takes a second argument that is a yaw angle\n" );
	}
}

static void ActorCmd_GetMotionAngle( scr_entref_t entref )
{
	actor_t *self;
	float fMoveYaw;
	float fDeltaYaw;

	self = Actor_Get( entref );

	if ( self->Physics.vVelocity[0] * self->Physics.vVelocity[0] + self->Physics.vVelocity[1] * self->Physics.vVelocity[1] > 1.0f )
	{
		fMoveYaw = vectoyaw( self->Physics.vVelocity );
		fDeltaYaw = AngleSubtract( fMoveYaw, self->ent->r.currentAngles[1] );
	}
	else if ( Actor_HasPath( self ) )
	{
		fMoveYaw = vectoyaw( self->Path.lookaheadDir );
		fDeltaYaw = AngleSubtract( fMoveYaw, self->ent->r.currentAngles[1] );
	}
	else
	{
		fDeltaYaw = 0.0f;
	}

	Scr_AddFloat( fDeltaYaw );
}

static void ActorCmd_SetTurretAnim( scr_entref_t entref )
{
	actor_t *self;

	self = Actor_Get( entref );
	self->turretAnim = Scr_GetAnim( 0, G_GetActorAnimTree( self ) ).index;
	self->turretAnimSet = qtrue;
}

static void ActorCmd_GetTurret( scr_entref_t entref )
{
	actor_t *self;

	self = Actor_Get( entref );

	if ( Actor_IsUsingTurret( self ) )
	{
		Scr_AddEntity( self->pTurret );
	}
}

static void ActorCmd_BeginPrediction( scr_entref_t entref )
{
	actor_t *self;

	self = Actor_Get( entref );

	if ( level.actorPredictDepth )
	{
		Scr_Error( "beginPrediction already called" );
	}

	level.actorPredictDepth++;
	XAnimCloneAnimTree( G_GetActorAnimTree( self ), g_scr_data.actorBackupXAnimTree );
	g_scr_data.actorBackup->eAnimMode = self->eAnimMode;
	g_scr_data.actorBackup->eScriptSetAnimMode = self->eScriptSetAnimMode;
	g_scr_data.actorBackup->bUseGoalWeight = self->bUseGoalWeight;
	g_scr_data.actorBackup->Physics = self->Physics;
	g_scr_data.actorBackup->ScriptOrient = self->ScriptOrient;
	g_scr_data.actorBackup->CodeOrient = self->CodeOrient;
	g_scr_data.actorBackup->fDesiredBodyYaw = self->fDesiredBodyYaw;
	VectorCopy( self->ent->r.currentOrigin, g_scr_data.actorBackup->currentOrigin );
	VectorCopy( self->ent->r.currentAngles, g_scr_data.actorBackup->currentAngles );
	VectorCopy( self->vLookForward, g_scr_data.actorBackup->vLookForward );
	VectorCopy( self->vLookRight, g_scr_data.actorBackup->vLookRight );
	VectorCopy( self->vLookUp, g_scr_data.actorBackup->vLookUp );
}

static void ActorCmd_EndPrediction( scr_entref_t entref )
{
	actor_t *self;

	self = Actor_Get( entref );
	level.actorPredictDepth--;

	if ( level.actorPredictDepth )
	{
		Scr_Error( "endPrediction already called" );
	}

	XAnimCloneAnimTree( g_scr_data.actorBackupXAnimTree, G_GetActorAnimTree( self ) );
	XAnimClearTree( g_scr_data.actorBackupXAnimTree );
	self->eAnimMode = g_scr_data.actorBackup->eAnimMode;
	self->eScriptSetAnimMode = g_scr_data.actorBackup->eScriptSetAnimMode;
	self->bUseGoalWeight = g_scr_data.actorBackup->bUseGoalWeight;
	self->Physics = g_scr_data.actorBackup->Physics;
	self->ScriptOrient = g_scr_data.actorBackup->ScriptOrient;
	self->CodeOrient = g_scr_data.actorBackup->CodeOrient;
	self->fDesiredBodyYaw = g_scr_data.actorBackup->fDesiredBodyYaw;
	VectorCopy( g_scr_data.actorBackup->currentOrigin, self->ent->r.currentOrigin );
	VectorCopy( g_scr_data.actorBackup->currentAngles, self->ent->r.currentAngles );
	VectorCopy( g_scr_data.actorBackup->vLookForward, self->vLookForward );
	VectorCopy( g_scr_data.actorBackup->vLookRight, self->vLookRight );
	VectorCopy( g_scr_data.actorBackup->vLookUp, self->vLookUp );
}

static void ActorCmd_LerpPosition( scr_entref_t entref )
{
	vec3_t origin;
	vec3_t angles;
	gentity_t *ent;
	actor_t *self;

	self = Actor_Get( entref );

	if ( self->eScriptSetAnimMode != AI_ANIM_NOPHYSICS )
	{
		Scr_Error( "cannot lerp position if animMode is not 'nophysics'" );
	}

	ent = self->ent;
	Scr_GetVector( 0, origin );
	Scr_GetVector( 1, angles );
	VectorCopy( angles, ent->r.currentAngles );
	Actor_SetDesiredAngles( &self->CodeOrient, ent->r.currentAngles[0], ent->r.currentAngles[1] );
	VectorSubtract( origin, ent->r.currentOrigin, self->Physics.vVelocity );
	VectorScale( self->Physics.vVelocity, 20.0f, self->Physics.vVelocity );
	VectorClear( self->Physics.vWishDelta );
	VectorCopy( origin, ent->r.currentOrigin );
	self->Physics.groundEntNum = ENTITYNUM_NONE;
}

static void ActorCmd_PredictOriginAndAngles( scr_entref_t entref )
{
	actor_t *self;

	self = Actor_Get( entref );

	if ( self->ent->tagInfo )
	{
		Scr_Error( "cannot predict when linked to an entity" );
	}

	if ( self->eScriptSetAnimMode == AI_ANIM_NOPHYSICS )
	{
		Scr_Error( "cannot predict when using no physics" );
	}

	if ( self->eScriptSetAnimMode )
	{
		self->eAnimMode = self->eScriptSetAnimMode;
	}
	else
	{
		self->eAnimMode = AI_ANIM_USE_BOTH_DELTAS;
	}

	self->bUseGoalWeight = true;
	Actor_PredictOriginAndAngles( self );
}

static void ActorCmd_PredictAnim( scr_entref_t entref )
{
	actor_t *self;

	self = Actor_Get( entref );
	Actor_PredictAnim( self );
}

static void Actor_GetEntType( int entnum )
{
	if ( entnum == ENTITYNUM_NONE )
	{
		Scr_AddConstString( scr_const.none );
		return;
	}

	Scr_AddConstString( ( level.gentities[entnum].flags & FL_OBSTACLE ) ? scr_const.obstacle : scr_const.world );
}

static void ActorCmd_GetHitEntType( scr_entref_t entref )
{
	actor_t *self;

	self = Actor_Get( entref );
	Actor_GetEntType( self->Physics.iHitEntnum );
}

static void ActorCmd_GetHitYaw( scr_entref_t entref )
{
	vec3_t normal;
	actor_t *self;

	self = Actor_Get( entref );

	if ( self->Physics.iHitEntnum == ENTITYNUM_NONE )
	{
		Scr_Error( "nothing was hit" );
	}

	normal[0] = -self->Physics.vHitNormal[0];
	normal[1] = -self->Physics.vHitNormal[1];
	normal[2] = 0.0f;
	Scr_AddFloat( vectoyaw( normal ) );
}

static void ActorCmd_GetGroundEntType( scr_entref_t entref )
{
	actor_t *self;

	self = Actor_Get( entref );
	Actor_GetEntType( self->Physics.groundEntNum );
}

static void ActorCmd_IsDeflected( scr_entref_t entref )
{
	actor_t *self;

	self = Actor_Get( entref );
	Scr_AddInt( self->Physics.bDeflected );
}

static void ActorCmd_trackScriptState( scr_entref_t entref )
{
	actor_t *self;

	self = Actor_Get( entref );

	if ( Scr_GetNumParam() != 2 )
	{
		Scr_Error( "trackScriptState newStateName, reasonForTransition" );
	}

	Scr_SetString( &self->lastScriptState, self->scriptState );
	Scr_SetString( &self->scriptState, Scr_GetConstString( 0 ) );
	Scr_SetString( &self->stateChangeReason, Scr_GetConstString( 1 ) );

	if ( self->scriptState == self->lastScriptState )
	{
		Scr_ErrorWithDialogMessage( va( "trackScriptState should only be called on script state transitions.  Called for state %s from state %s.",
			SL_ConvertToString( self->scriptState ), SL_ConvertToString( self->lastScriptState ) ), "" );
	}
}

static void ActorCmd_DumpHistory( scr_entref_t entref )
{
	Actor_Get( entref );
}

static void ScrCmd_animcustom( scr_entref_t entref )
{
	scr_func_t func;
	actor_t *self;

	self = Actor_Get( entref );

	if ( Actor_PushState( self, AIS_CUSTOMANIM ) )
	{
		func = Scr_GetFunc( 0 );
		Actor_KillAnimScript( self );
		self->AnimScriptSpecific.func = func;
		Scr_SetString( &self->AnimScriptSpecific.name, scr_const._custom_ );
	}
}

static void ScrCmd_CanAttackEnemyNode( scr_entref_t entref )
{
	pathnode_t *myNode;
	pathnode_t *enemyNode;
	actor_t *self;

	self = Actor_Get( entref );

	if ( !self->sentient->enemy )
	{
		Scr_AddInt( 0 );
		return;
	}

	myNode = Sentient_NearestNode( self->sentient );
	enemyNode = Sentient_NearestNode( self->sentient->enemy );

	if ( myNode && enemyNode && Path_NodesVisible( myNode, enemyNode ) )
	{
		Scr_AddInt( 1 );
	}
	else
	{
		Scr_AddInt( 0 );
	}
}

static void ScrCmd_GetNegotiationStartNode( scr_entref_t entref )
{
	actor_t *self;

	self = Actor_Get( entref );

	if ( Path_HasNegotiationNode( &self->Path ) )
	{
		Scr_AddPathnode( Path_ConvertIndexToNode( self->Path.pts[self->Path.wNegotiationStartNode].iNodeNum ) );
	}
}

static void ScrCmd_GetNegotiationEndNode( scr_entref_t entref )
{
	actor_t *self;

	self = Actor_Get( entref );

	if ( Path_HasNegotiationNode( &self->Path ) )
	{
		Scr_AddPathnode( Path_ConvertIndexToNode( self->Path.pts[self->Path.wNegotiationStartNode - 1].iNodeNum ) );
	}
}

static void ActorCmd_CheckProne( scr_entref_t entref )
{
	vec3_t vPosition;
	float fYaw;
	qboolean bIsProne;
	qboolean bCanGoProne;

	Actor_Get( entref );
	Scr_GetVector( 0, vPosition );
	fYaw = Scr_GetFloat( 1 );
	bIsProne = Scr_GetInt( 2 );
	bCanGoProne = BG_CheckProneValid( entref.entnum, vPosition, 15.0f, 48.0f, fYaw, NULL, NULL, NULL,
		bIsProne, qtrue, NULL, 1, PCT_ACTOR, 66.0f );
	Scr_AddBool( bCanGoProne );
}

static void ActorCmd_PushPlayer( scr_entref_t entref )
{
	actor_t *self;

	self = Actor_Get( entref );

	if ( Scr_GetInt( 0 ) )
	{
		self->Physics.iTraceMask &= ~CONTENTS_BODY;
	}
	else
	{
		self->Physics.iTraceMask |= CONTENTS_BODY;
	}
}

void Actor_SetScriptGoalPos( actor_t *self, const vec3_t vGoalPos )
{
	self->scriptGoalEnt = NULL;
	VectorCopy( vGoalPos, self->scriptGoal.pos );

	if ( self->scriptGoal.volume && !SV_EntityContact( vGoalPos, vGoalPos, self->scriptGoal.volume ) )
	{
		self->scriptGoal.volume = NULL;
	}
}

void Actor_SetScriptGoalVolume( actor_t *self, gentity_t *volume )
{
	self->scriptGoal.volume = volume;
}

static void ActorCmd_SetGoalNode( scr_entref_t entref )
{
	actor_t *self;
	pathnode_t *node;

	self = Actor_Get( entref );
	node = Scr_GetPathnode( 0 );
	Actor_SetScriptGoalPos( self, node->constant.vOrigin );
}

void Actor_SetScriptGoalEntity( actor_t *self, gentity_t *pGoalEnt )
{
	self->scriptGoalEnt = pGoalEnt;
	self->scriptGoal.volume = NULL;
}

static void ActorCmd_SetGoalPos( scr_entref_t entref )
{
	actor_t *self;
	vec3_t pos;

	self = Actor_Get( entref );
	Scr_GetVector( 0, pos );
	Actor_SetScriptGoalPos( self, pos );
}

static void ActorCmd_SetGoalEntity( scr_entref_t entref )
{
	actor_t *self;
	gentity_t *ent;

	self = Actor_Get( entref );
	ent = Scr_GetEntity( 0 );
	Actor_SetScriptGoalEntity( self, ent );
}

static void ActorCmd_SetGoalVolume( scr_entref_t entref )
{
	actor_t *self;
	gentity_t *volume;

	self = Actor_Get( entref );

	if ( self->scriptGoalEnt )
	{
		Scr_Error( "cannot set goal volume when a goal entity is set" );
	}

	volume = Scr_GetEntity( 0 );

	if ( !SV_EntityContact( self->scriptGoal.pos, self->scriptGoal.pos, volume ) )
	{
		Scr_Error( "cannot set goal volume which does not contain goal position" );
	}

	Actor_SetScriptGoalVolume( self, volume );
}

static void ActorCmd_GetGoalVolume( scr_entref_t entref )
{
	actor_t *self;

	self = Actor_Get( entref );

	if ( self->scriptGoal.volume )
	{
		Scr_AddEntity( self->scriptGoal.volume );
	}
}

static void ActorCmd_IsInGoal( scr_entref_t entref )
{
	actor_t *self;
	vec3_t pos;

	self = Actor_Get( entref );

	if ( Scr_GetNumParam() != 1 )
	{
		Scr_Error( "illegal call to isingoal()\n" );
	}
	else
	{
		Scr_GetVector( 0, pos );
		Scr_AddBool( Actor_PointAtGoal( pos, &self->codeGoal ) );
	}
}

static void ActorCmd_NearNode( scr_entref_t entref )
{
	actor_t *self;
	pathnode_t *node;

	self = Actor_Get( entref );
	node = Scr_GetPathnode( 0 );
	Scr_AddBool( Actor_PointNearNode( self->ent->r.currentOrigin, node ) );
}

static void ActorCmd_ClearEnemy( scr_entref_t entref )
{
	actor_t *self;

	self = Actor_Get( entref );

	if ( self->sentient->enemy )
	{
		self->sentientInfo[self->sentient->enemy - level.sentients].lastKnownPosTime = 0;
		Sentient_SetEnemy( self->sentient, NULL, qfalse );
	}
}

static void ActorCmd_SetPotentialThreat( scr_entref_t entref )
{
	float potentialThreatDir;
	actor_t *self;

	self = Actor_Get( entref );

	if ( !self || Scr_GetNumParam() != 1 )
	{
		Scr_Error( "illegal call to setpotentialthreat()\n" );
	}

	potentialThreatDir = Scr_GetFloat( 0 );
	Actor_SetPotentialThreat( &self->potentialThreat, potentialThreatDir );
}

static void ActorCmd_ClearPotentialThreat( scr_entref_t entref )
{
	actor_t *self;

	self = Actor_Get( entref );

	if ( !self || Scr_GetNumParam() != 0 )
	{
		Scr_Error( "illegal call to clearpotentialthreat()\n" );
	}

	Actor_ClearPotentialThreat( &self->potentialThreat );
}

static const BuiltinMethodDef methods[] =
{
	{ "startscriptedanim", ActorCmd_StartScriptedAnim, qfalse, },
	{ "shoot", ActorCmd_Shoot, qfalse, },
	{ "melee", ActorCmd_Melee, qfalse, },
	{ "findcovernode", ActorCmd_FindCoverNode, qfalse, },
	{ "findbestcovernode", ActorCmd_FindBestCoverNode, qfalse, },
	{ "getcovernode", ActorCmd_GetCoverNode, qfalse, },
	{ "usecovernode", ActorCmd_UseCoverNode, qfalse, },
	{ "reacquirestep", ActorCmd_ReacquireStep, qfalse, },
	{ "findreacquirenode", ActorCmd_FindReacquireNode, qfalse, },
	{ "getreacquirenode", ActorCmd_GetReacquireNode, qfalse, },
	{ "usereacquirenode", ActorCmd_UseReacquireNode, qfalse, },
	{ "findreacquiredirectpath", ActorCmd_FindReacquireDirectPath, qfalse, },
	{ "trimpathtoattack", ActorCmd_TrimPathToAttack, qfalse, },
	{ "reacquiremove", ActorCmd_ReacquireMove, qfalse, },
	{ "findreacquireproximatepath", ActorCmd_FindReacquireProximatePath, qfalse, },
	{ "flagenemyunattackable", ActorCmd_FlagEnemyUnattackable, qfalse, },
	{ "setaimanims", ActorCmd_SetAimAnims, qfalse, },
	{ "aimatpos", ActorCmd_AimAtPos, qfalse, },
	{ "enterprone", ActorCmd_EnterProne, qfalse, },
	{ "exitprone", ActorCmd_ExitProne, qfalse, },
	{ "setproneanimnodes", ActorCmd_SetProneAnimNodes, qfalse, },
	{ "updateprone", ActorCmd_UpdateProne, qfalse, },
	{ "setlookatanimnodes", ActorCmd_SetLookAtAnimNodes, qfalse, },
	{ "setlookat", ActorCmd_SetLookAt, qfalse, },
	{ "setlookatyawlimits", ActorCmd_SetLookAtYawLimits, qfalse, },
	{ "stoplookat", ActorCmd_StopLookAt, qfalse, },
	{ "canshoot", ActorCmd_CanShoot, qfalse, },
	{ "cansee", ActorCmd_CanSee, qfalse, },
	{ "dropweapon", ActorCmd_DropWeapon, qfalse, },
	{ "maymovetopoint", ActorCmd_MayMoveToPoint, qfalse, },
	{ "teleport", ActorCmd_Teleport, qfalse, },
	{ "withinapproxpathdist", ActorCmd_WithinApproxPathDist, qfalse, },
	{ "ispathdirect", ActorCmd_IsPathDirect, qfalse, },
	{ "allowedstances", ActorCmd_AllowedStances, qfalse, },
	{ "isstanceallowed", ActorCmd_IsStanceAllowed, qfalse, },
	{ "issuppressed", ActorCmd_IsSuppressed, qfalse, },
	{ "checkgrenadethrow", ActorCmd_CheckGrenadeThrow, qfalse, },
	{ "throwgrenade", ActorCmd_ThrowGrenade, qfalse, },
	{ "pickupgrenade", ActorCmd_PickUpGrenade, qfalse, },
	{ "useturret", ActorCmd_UseTurret, qfalse, },
	{ "stopuseturret", ActorCmd_StopUseTurret, qfalse, },
	{ "canuseturret", ActorCmd_CanUseTurret, qfalse, },
	{ "traversemode", ActorCmd_TraverseMode, qfalse, },
	{ "animmode", ActorCmd_AnimMode, qfalse, },
	{ "orientmode", ActorCmd_OrientMode, qfalse, },
	{ "getmotionangle", ActorCmd_GetMotionAngle, qfalse, },
	{ "setturretanim", ActorCmd_SetTurretAnim, qfalse, },
	{ "getturret", ActorCmd_GetTurret, qfalse, },
	{ "beginprediction", ActorCmd_BeginPrediction, qfalse, },
	{ "endprediction", ActorCmd_EndPrediction, qfalse, },
	{ "lerpposition", ActorCmd_LerpPosition, qfalse, },
	{ "predictoriginandangles", ActorCmd_PredictOriginAndAngles, qfalse, },
	{ "predictanim", ActorCmd_PredictAnim, qfalse, },
	{ "gethitenttype", ActorCmd_GetHitEntType, qfalse, },
	{ "gethityaw", ActorCmd_GetHitYaw, qfalse, },
	{ "getgroundenttype", ActorCmd_GetGroundEntType, qfalse, },
	{ "isdeflected", ActorCmd_IsDeflected, qfalse, },
	{ "trackscriptstate", ActorCmd_trackScriptState, qfalse, },
	{ "dumphistory", ActorCmd_DumpHistory, qfalse, },
	{ "animcustom", ScrCmd_animcustom, qfalse, },
	{ "canattackenemynode", ScrCmd_CanAttackEnemyNode, qfalse, },
	{ "getnegotiationstartnode", ScrCmd_GetNegotiationStartNode, qfalse, },
	{ "getnegotiationendnode", ScrCmd_GetNegotiationEndNode, qfalse, },
	{ "checkprone", ActorCmd_CheckProne, qfalse, },
	{ "pushplayer", ActorCmd_PushPlayer, qfalse, },
	{ "checkgrenadethrowpos", ActorCmd_CheckGrenadeThrowPos, qfalse, },
	{ "setgoalnode", ActorCmd_SetGoalNode, qfalse, },
	{ "setgoalpos", ActorCmd_SetGoalPos, qfalse, },
	{ "setgoalentity", ActorCmd_SetGoalEntity, qfalse, },
	{ "setgoalvolume", ActorCmd_SetGoalVolume, qfalse, },
	{ "getgoalvolume", ActorCmd_GetGoalVolume, qfalse, },
	{ "isingoal", ActorCmd_IsInGoal, qfalse, },
	{ "nearnode", ActorCmd_NearNode, qfalse, },
	{ "clearenemy", ActorCmd_ClearEnemy, qfalse, },
	{ "setpotentialthreat", ActorCmd_SetPotentialThreat, qfalse, },
	{ "clearpotentialthreat", ActorCmd_ClearPotentialThreat, qfalse, }
};

BuiltinMethod Actor_GetMethod( const char **pName )
{
	int i;
	const char *name;

	name = *pName;

	for ( i = 0; i < ARRAY_COUNT( methods ); i++ )
	{
		if ( !strcmp( name, methods[i].actionString ) )
		{
			*pName = methods[i].actionString;
			return methods[i].actionFunc;
		}
	}

	return NULL;
}

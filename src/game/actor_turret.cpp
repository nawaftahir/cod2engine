#include "g_local.h"

static const float TURRET_GOAL_DIST = 92.0f;

bool __fastcall Actor_Turret_Start( actor_t *self, ai_state_t ePrevState )
{
	gentity_t *pTurret;
	TurretInfo *pTurretInfo;

	pTurret = self->pTurret;

	if ( !pTurret || pTurret->active )
	{
		return false;
	}

	if ( !G_EntLinkTo( self->ent, pTurret, 0 ) )
	{
		return false;
	}

	pTurret->active = 1;
	pTurret->r.ownerNum = self->ent->s.number;

	if ( Scr_IsSystemActive() )
	{
		Scr_Notify( pTurret, scr_const.turretownerchange, 0 );
	}

	turret_ClearTargetEnt( pTurret );
	pTurretInfo = pTurret->pTurretInfo;
	pTurretInfo->flags &= ~0xE8;
	pTurretInfo->flags |= 0x100;
	pTurretInfo->arcmin[1] = pTurretInfo->initialYawmin;
	pTurretInfo->arcmax[1] = pTurretInfo->initialYawmax;
	Actor_CanAttackAll( self );

	if ( ePrevState != AIS_PAIN )
	{
		pTurretInfo->flags &= ~0x10;
		pTurretInfo->detachSentient = NULL;
	}

	Actor_ClearKeepClaimedNode( self );
	Sentient_ClaimNode( self->sentient, NULL );
	Actor_ClearPath( self );
	return true;
}

void Actor_DetachTurret( actor_t *self )
{
	gentity_t *pTurret;
	TurretInfo *pTurretInfo;

	pTurret = self->pTurret;
	G_DeactivateTurret( pTurret );
	pTurret->r.ownerNum = ENTITYNUM_NONE;

	if ( Scr_IsSystemActive() )
	{
		Scr_Notify( pTurret, scr_const.turretownerchange, 0 );
	}

	if ( G_EntIsLinkedTo( self->ent, pTurret ) )
	{
		if ( !pTurret->tagInfo )
		{
			G_EntUnlink( self->ent );
		}
		else
		{
			G_EntLinkTo( self->ent, pTurret->tagInfo->parent, pTurret->tagInfo->name );
		}
	}

	pTurretInfo = pTurret->pTurretInfo;
	pTurretInfo->flags &= ~0x200;
}

void __fastcall Actor_Turret_Finish( actor_t *self, ai_state_t eNextState )
{
	if ( Actor_IsUsingTurret( self ) )
	{
		Actor_DetachTurret( self );

		if ( self->sentient->pClaimedNode )
		{
			Path_RelinquishNodeNow( self->sentient );
		}

		if ( eNextState == AIS_DEATH )
		{
			self->bDropWeapon = qfalse;
		}
	}
}

void __fastcall Actor_Turret_Suspend( actor_t *self, ai_state_t eNextState )
{
	if ( Actor_IsUsingTurret( self ) )
	{
		Actor_DetachTurret( self );
	}
}

static actor_think_result_t __fastcall Actor_Turret_PostThink( actor_t *self )
{
	DObjAnimMat *tagMat;
	DObjAnimMat *tagMatPivot;
	vec3_t origin;
	vec3_t angles;
	vec2_t rot;
	vec3_t trans;
	WeaponDef *weapDef;
	int numVertChildren;
	int numHorChildren;
	unsigned int baseAnim;
	unsigned int heightAnim;
	unsigned int leafAnim1;
	unsigned int leafAnim2;
	XAnimTree_s *tree;
	float localYaw;
	float fBlend;
	int iBlend;
	float fDelta;
	int i;
	float fPrevTransZ;
	float fPrevBlend;
	int iPrevBlend;
	float fHeightRatio;
	vec3_t localAxis[4];
	vec3_t turretAxis[4];
	vec3_t axis[4];
	gentity_t *ent;
	gentity_t *pTurret;
	TurretInfo *pTurretInfo;
	float invRate;
	vec2_t vDeltaCurrent;
	vec2_t vDeltaLimit;
	float dot;
	float animPitchError;
	gentity_t *pHitEnt;
	XAnim_s *anims;
	vec3_t tagAxis[3];

	pTurret = self->pTurret;
	ent = self->ent;
	tagMat = G_DObjGetLocalTagMatrix( pTurret, scr_const.tag_weapon );

	if ( !tagMat )
	{
		Com_Printf( "WARNING: aborting turret behavior since 'tag_weapon' does not exist\n" );
		Actor_StopUseTurret( self );
		Actor_SetState( self, AIS_EXPOSED );
		return ACTOR_THINK_REPEAT;
	}

	if ( !self->turretAnimSet )
	{
		Com_Printf( "WARNING: aborting turret behavior since no turret animation specified\n" );
		Actor_StopUseTurret( self );
		Actor_SetState( self, AIS_EXPOSED );
		return ACTOR_THINK_REPEAT;
	}

	baseAnim = self->turretAnim;
	weapDef = BG_GetWeaponDef( pTurret->s.weapon );
	ConvertQuatToMat( tagMat, tagAxis );
	localYaw = vectosignedyaw( tagAxis[0] );
	fDelta = ent->tagInfo->axis[3][2] - tagMat->trans[2];
	tree = G_GetActorAnimTree( self );
	XAnimClearTreeGoalWeightsStrict( tree, baseAnim, 0.0f );
	anims = XAnimGetAnims( tree );
	numVertChildren = XAnimGetNumChildren( anims, baseAnim );

	fPrevTransZ = 0.0f;
	fPrevBlend = 0.0f;
	iPrevBlend = 0;
	leafAnim2 = 0;

	if ( !numVertChildren )
	{
		Com_Error( ERR_DROP, "\x15" "anim '%s' has no children", XAnimGetAnimDebugName( anims, baseAnim ) );
	}

	i = 0;

	do
	{
		heightAnim = XAnimGetChildAt( anims, baseAnim, i );
		XAnimSetGoalWeight( tree, heightAnim, 1.0f, 1.0f, 1.0f, 0, 0, qfalse );
		numHorChildren = XAnimGetNumChildren( anims, heightAnim );

		if ( !numHorChildren )
		{
			Com_Error( ERR_DROP, "\x15" "anim '%s' has no children", XAnimGetAnimDebugName( anims, heightAnim ) );
		}

		fBlend = numHorChildren * 0.5f - localYaw / weapDef->fAnimHorRotateInc;

		if ( fBlend < 0.0f )
		{
			fBlend = 0.0f;
		}
		else if ( fBlend >= (float)( numHorChildren - 1 ) )
		{
			fBlend = (float)( numHorChildren - 1 );
		}

		iBlend = (int)fBlend;
		fBlend -= iBlend;
		leafAnim1 = XAnimGetChildAt( anims, heightAnim, iBlend );
		XAnimSetGoalWeight( tree, leafAnim1, 1.0f - fBlend, 1.0f, 1.0f, 0, 0, qfalse );

		if ( fBlend != 0.0f )
		{
			leafAnim2 = XAnimGetChildAt( anims, heightAnim, iBlend + 1 );
			XAnimSetGoalWeight( tree, leafAnim2, fBlend, 1.0f, 1.0f, 0, 0, qfalse );
		}

		XAnimCalcAbsDelta( tree, heightAnim, rot, trans );

		if ( trans[2] >= fDelta )
		{
			break;
		}

		fPrevTransZ = trans[2];
		iPrevBlend = iBlend;
		fPrevBlend = fBlend;
		i++;
	} while ( i < numVertChildren );

	XAnimClearTreeGoalWeightsStrict( tree, baseAnim, 0.0f );
	invRate = I_fabs( XAnimGetWeight( tree, leafAnim1 ) - ( 1.0f - fBlend ) ) * 20.0f;
	XAnimSetGoalWeight( tree, leafAnim1, 1.0f - fBlend, invRate != 0.0f ? 1.0f / invRate : 0.0f, 1.0f, 0, 0, qfalse );

	if ( fBlend != 0.0f )
	{
		invRate = I_fabs( XAnimGetWeight( tree, leafAnim2 ) - fBlend ) * 20.0f;
		XAnimSetGoalWeight( tree, leafAnim2, fBlend, invRate != 0.0f ? 1.0f / invRate : 0.0f, 1.0f, 0, 0, qfalse );
	}

	pTurretInfo = pTurret->pTurretInfo;

	if ( i && i != numVertChildren )
	{
		if ( !( pTurretInfo->flags & 0x20 )
			|| pTurretInfo->originError[0] != 0.0f || pTurretInfo->originError[1] != 0.0f || pTurretInfo->originError[2] != 0.0f )
		{
			pTurretInfo->flags &= ~0x200;
		}
		else if ( pTurretInfo->flags & 0x200 )
		{
			if ( pTurretInfo->flags & 0x400 )
			{
				pTurretInfo->pitchCap -= 0.1f;

				if ( pTurretInfo->pitchCap <= pTurretInfo->arcmin[0] )
				{
					pTurretInfo->flags &= ~0x200;
				}
			}
			else
			{
				pTurretInfo->pitchCap += 0.1f;

				if ( pTurretInfo->pitchCap >= pTurretInfo->arcmax[0] )
				{
					pTurretInfo->flags &= ~0x200;
				}
			}
		}

		fHeightRatio = ( fDelta - fPrevTransZ ) / ( trans[2] - fPrevTransZ );
		invRate = I_fabs( XAnimGetWeight( tree, heightAnim ) - fHeightRatio ) * 20.0f;
		XAnimSetGoalWeight( tree, heightAnim, fHeightRatio, invRate != 0.0f ? 1.0f / invRate : 0.0f, 1.0f, 0, 0, qfalse );
		heightAnim = XAnimGetChildAt( anims, baseAnim, i - 1 );
		invRate = I_fabs( XAnimGetWeight( tree, heightAnim ) - ( 1.0f - fHeightRatio ) ) * 20.0f;
		XAnimSetGoalWeight( tree, heightAnim, 1.0f - fHeightRatio, invRate != 0.0f ? 1.0f / invRate : 0.0f, 1.0f, 0, 0, qfalse );
		leafAnim1 = XAnimGetChildAt( anims, heightAnim, iPrevBlend );
		invRate = I_fabs( XAnimGetWeight( tree, leafAnim1 ) - ( 1.0f - fPrevBlend ) ) * 20.0f;
		XAnimSetGoalWeight( tree, leafAnim1, 1.0f - fPrevBlend, invRate != 0.0f ? 1.0f / invRate : 0.0f, 1.0f, 0, 0, qfalse );

		if ( fPrevBlend != 0.0f )
		{
			leafAnim2 = XAnimGetChildAt( anims, heightAnim, iPrevBlend + 1 );
			invRate = I_fabs( XAnimGetWeight( tree, leafAnim2 ) - fPrevBlend ) * 20.0f;
			XAnimSetGoalWeight( tree, leafAnim2, fPrevBlend, invRate != 0.0f ? 1.0f / invRate : 0.0f, 1.0f, 0, 0, qfalse );
		}
	}
	else
	{
		tagMatPivot = G_DObjGetLocalTagMatrix( pTurret, scr_const.tag_aim );

		if ( !tagMatPivot )
		{
			Com_Printf( "WARNING: aborting turret behavior since 'tag_aim' does not exist\n" );
			Actor_StopUseTurret( self );
			Actor_SetState( self, AIS_EXPOSED );
			return ACTOR_THINK_REPEAT;
		}

		if ( ( pTurretInfo->flags & 0x20 )
			&& pTurretInfo->originError[0] == 0.0f && pTurretInfo->originError[1] == 0.0f && pTurretInfo->originError[2] == 0.0f )
		{
			vDeltaCurrent[0] = Vec2Distance( tagMat->trans, tagMatPivot->trans );
			vDeltaCurrent[1] = tagMat->trans[2] - tagMatPivot->trans[2];
			vDeltaLimit[0] = vDeltaCurrent[0];
			vDeltaLimit[1] = ent->tagInfo->axis[3][2] - trans[2] - tagMatPivot->trans[2];
			Vec2Normalize( vDeltaCurrent );
			Vec2Normalize( vDeltaLimit );
			dot = vDeltaLimit[0] * vDeltaCurrent[0] + vDeltaLimit[1] * vDeltaCurrent[1];

			if ( dot < 0.0f )
			{
				animPitchError = 90.0f;
			}
			else if ( dot > 1.0f )
			{
				animPitchError = 0.0f;
			}
			else
			{
				animPitchError = acosf( dot ) * ( 180.0f / M_PI );
			}

			if ( !i )
			{
				pTurretInfo->pitchCap = pTurret->s.angles2[0] - animPitchError;
				pTurretInfo->flags &= ~0x400;
				pTurretInfo->flags |= 0x200;
			}
			else
			{
				pTurretInfo->pitchCap = pTurret->s.angles2[0] + animPitchError;
				pTurretInfo->flags |= 0x600;
			}
		}
		else
		{
			pTurretInfo->flags &= ~0x200;
		}

		self->pszDebugInfo = ( pTurretInfo->flags & 2 ) ? "auto_turret EXCEEDED ANIM RANGE" : "manual_turret EXCEEDED ANIM RANGE";
		invRate = I_fabs( XAnimGetWeight( tree, heightAnim ) - 1.0f ) * 20.0f;
		XAnimSetGoalWeight( tree, heightAnim, 1.0f, invRate != 0.0f ? 1.0f / invRate : 0.0f, 1.0f, 0, 0, qfalse );
	}

	XAnimCalcAbsDelta( tree, baseAnim, rot, trans );
	VectorAngleMultiply( trans, localYaw );
	VectorAdd( trans, tagMat->trans, localAxis[3] );
	YawToAxis( RotationToYaw( rot ) + localYaw, localAxis );
	AnglesToAxis( pTurret->r.currentAngles, turretAxis );
	VectorCopy( pTurret->r.currentOrigin, turretAxis[3] );
	MatrixMultiply43( localAxis, turretAxis, axis );
	AxisToAngles( axis, angles );
	VectorCopy( axis[3], origin );

	if ( !( pTurretInfo->flags & 0x20 ) )
	{
		pTurretInfo->flags |= 0x20;
		VectorSubtract( ent->r.currentOrigin, axis[3], pTurretInfo->originError );
		AnglesSubtract( ent->r.currentAngles, angles, pTurretInfo->anglesError );
	}

	G_ReduceOriginError( origin, pTurretInfo->originError, 0.05f );
	G_ReduceAnglesError( angles, pTurretInfo->anglesError, 0.05f, 540.0f );
	VectorCopy( angles, ent->r.currentAngles );
	Actor_SetDesiredAngles( &self->CodeOrient, ent->r.currentAngles[0], ent->r.currentAngles[1] );
	Actor_SetLookAngles( self, ent->r.currentAngles[0], ent->r.currentAngles[1] );

	if ( !pTurret->tagInfo )
	{
		self->Physics.ePhysicsType = AIPHYS_NORMAL_ABSOLUTE;
		Vector2Subtract( origin, ent->r.currentOrigin, self->Physics.vWishDelta );
		self->Physics.vWishDelta[2] = 0.0f;
		Actor_DoMove( self );
		G_TouchEnts( ent, self->Physics.iNumTouch, self->Physics.iTouchEnts );
		G_CalcTagAxis( ent, qfalse );

		if ( self->Physics.iHitEntnum != ENTITYNUM_NONE && level.time - self->iStateTime >= 1000
			&& pTurret->s.angles2[0] <= pTurretInfo->arcmax[0] && pTurret->s.angles2[0] >= pTurretInfo->arcmin[0]
			&& pTurret->s.angles2[1] <= pTurretInfo->arcmax[1] && pTurret->s.angles2[1] >= pTurretInfo->arcmin[1]
			&& pTurretInfo->originError[0] == 0.0f && pTurretInfo->originError[1] == 0.0f && pTurretInfo->originError[2] == 0.0f
			&& pTurretInfo->anglesError[0] == 0.0f && pTurretInfo->anglesError[1] == 0.0f && pTurretInfo->anglesError[2] == 0.0f )
		{
			pHitEnt = &level.gentities[self->Physics.iHitEntnum];

			if ( !pHitEnt->sentient )
			{
				if ( pTurret->s.angles2[1] >= 0.0f )
				{
					pTurretInfo->arcmax[1] -= 1.0f;

					if ( pTurretInfo->arcmax[1] >= 0.0f )
					{
						Com_Printf( "WARNING: capping leftarc of turret at (%.2f, %.2f, %.2f) to %.2f\n",
							pTurret->r.currentOrigin[0], pTurret->r.currentOrigin[1], pTurret->r.currentOrigin[2], pTurretInfo->arcmax[1] );
						goto done;
					}

					pTurretInfo->arcmax[1] = 0.0f;
				}
				else
				{
					pTurretInfo->arcmin[1] += 1.0f;

					if ( pTurretInfo->arcmin[1] <= 0.0f )
					{
						Com_Printf( "WARNING: capping rightarc of turret at (%.2f, %.2f, %.2f) to %.2f\n",
							pTurret->r.currentOrigin[0], pTurret->r.currentOrigin[1], pTurret->r.currentOrigin[2], -pTurretInfo->arcmin[1] );
						goto done;
					}

					pTurretInfo->arcmin[1] = 0.0f;
				}

				Com_Printf( "WARNING: AI %d at (%.2f, %.2f, %.2f) with turret angles (%.2f, %.2f) detaching from turret due to obstruction\n",
					self->ent->s.number,
					self->ent->r.currentOrigin[0], self->ent->r.currentOrigin[1], self->ent->r.currentOrigin[2],
					pTurret->s.angles2[0], pTurret->s.angles2[1] );
			}

			Actor_StopUseTurret( self );

			if ( pHitEnt->client
				&& ( ( 1 << pHitEnt->sentient->eTeam ) & ~( 1 << Sentient_EnemyTeam( self->ent->sentient->eTeam ) ) ) )
			{
				Scr_AddEntity( pHitEnt );
				Scr_Notify( self->ent, scr_const.trigger, 1 );
			}

			Actor_SetState( self, AIS_EXPOSED );
			return ACTOR_THINK_REPEAT;
		}
	}
	else
	{
		VectorCopy( origin, ent->r.currentOrigin );
		G_CalcTagAxis( ent, qtrue );
	}

done:
	VectorClear( self->Physics.vVelocity );
	VectorClear( self->Physics.vWishDelta );
	return ACTOR_THINK_DONE;
}

actor_think_result_t __fastcall Actor_Turret_Think( actor_t *self )
{
	gentity_t *pTurret;
	TurretInfo *pTurretInfo;
	scr_animscript_t *func;
	pathnode_t *pNode;

	Actor_ClearPath( self );
	Actor_ClearPileUp( self );

	if ( !Actor_IsUsingTurret( self ) )
	{
		Actor_StopUseTurret( self );
		Actor_SetState( self, AIS_EXPOSED );
		return ACTOR_THINK_REPEAT;
	}

	pTurret = self->pTurret;
	pTurretInfo = pTurret->pTurretInfo;

	if ( !Actor_KnowAboutEnemy( self, qfalse ) )
	{
		self->useEnemyGoal = false;
	}

	if ( !Actor_KeepClaimedNode( self ) )
	{
		Actor_UpdateDesiredChainPos( self );
		Actor_UpdateGoalPos( self );
	}

	if ( !( pTurretInfo->flags & 0x2000 ) && !Actor_PointNearGoal( pTurret->r.currentOrigin, &self->codeGoal, TURRET_GOAL_DIST ) )
	{
		Actor_StopUseTurret( self );
		Actor_SetState( self, AIS_EXPOSED );
		return ACTOR_THINK_REPEAT;
	}

	if ( !G_EntIsLinkedTo( self->ent, pTurret ) || ( pTurretInfo->flags & 0x80 ) )
	{
		Actor_StopUseTurret( self );
		Actor_SetState( self, AIS_EXPOSED );
		return ACTOR_THINK_REPEAT;
	}

	if ( self->pGrenade && !pTurret->tagInfo )
	{
		if ( !Actor_Grenade_IsPointSafe( self, self->ent->r.currentOrigin ) )
		{
			Actor_StopUseTurret( self );
			Actor_SetState( self, AIS_GRENADE_RESPONSE );
			return ACTOR_THINK_REPEAT;
		}

		self->pGrenade = NULL;
	}

	Actor_PreThink( self );

	switch ( pTurretInfo->state )
	{
	case 0:
		self->pszDebugInfo = ( pTurretInfo->flags & 2 ) ? "auto_turret_idle" : "manual_turret_idle";
		break;

	case 1:
		self->pszDebugInfo = ( pTurretInfo->flags & 2 ) ? "auto_turret_firing_head" : "manual_turret_firing_head";
		break;

	case 2:
		self->pszDebugInfo = ( pTurretInfo->flags & 2 ) ? "auto_turret_firing_feet" : "manual_turret_firing_feet";
		break;
	}

	func = &g_scr_data.anim.weapons[self->pTurret->s.weapon];

	if ( !func->func )
	{
		Com_Error( ERR_DROP, "\x15no script specified for weapon info '%s' being used by AI",
			BG_GetWeaponDef( self->pTurret->s.weapon )->szInternalName );
	}

	pNode = Sentient_NearestNode( self->sentient );

	if ( pNode && Path_CanClaimNode( pNode, self->sentient ) )
	{
		Path_ForceClaimNode( pNode, self->sentient );
	}

	Actor_SetAnimScript( self, func, 0, AI_ANIM_MOVE_CODE );

	if ( !Actor_IsUsingTurret( self ) )
	{
		Actor_StopUseTurret( self );
		Actor_SetState( self, AIS_EXPOSED );
		return ACTOR_THINK_REPEAT;
	}

	self->bUseGoalWeight = false;
	return Actor_Turret_PostThink( self );
}

void __fastcall Actor_Turret_Touch( actor_t *self, gentity_t *pOther )
{
	if ( pOther->sentient )
	{
		Actor_GetPerfectInfo( self, pOther->sentient );
	}
}

void __fastcall Actor_Turret_Pain( actor_t *self, gentity_t *pAttacker, int iDamage, const float *vPoint, int iMod, const float *vDir, int hitLoc )
{
	TurretInfo *pTurretInfo;

	if ( !pAttacker->sentient || !Actor_IsUsingTurret( self ) )
	{
		return;
	}

	if ( pAttacker->sentient->eTeam != Sentient_EnemyTeam( self->sentient->eTeam ) )
	{
		return;
	}

	pTurretInfo = self->pTurret->pTurretInfo;

	if ( pTurretInfo->flags & 0x10 )
	{
		Actor_StopUseTurret( self );
		return;
	}

	pTurretInfo->flags |= 0x10;
	pTurretInfo->detachSentient = pAttacker->sentient;
}

bool Actor_IsUsingTurret( actor_t *self )
{
	return self->pTurret && &g_entities[self->pTurret->r.ownerNum] == self->ent;
}

qboolean Actor_UseTurret( actor_t *self, gentity_t *pTurret )
{
	if ( !turret_canuse( self, pTurret ) )
	{
		self->pTurret = NULL;
		return qfalse;
	}

	self->pTurret = pTurret;
	return qtrue;
}

void Actor_StopUseTurret( actor_t *self )
{
	if ( Actor_IsUsingTurret( self ) )
	{
		Actor_DetachTurret( self );
	}

	self->pTurret = NULL;
}

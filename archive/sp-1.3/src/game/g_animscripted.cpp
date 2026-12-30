#include "../qcommon/qcommon.h"
#include "g_local.h"
#include "../xanim/xanim_public.h"

#define MASK_ANIMSCRIPTED 0x820011

/*
==================
G_Animscripted
==================
*/
void G_Animscripted( gentity_t *ent, const float *origin, const float *angles, unsigned int anim, unsigned int root, unsigned int notifyName, unsigned char animMode )
{
	XAnimTree_s *pAnimTree;
	animscripted_t *scripted;
	vec2_t rot;
	vec3_t scriptedOrigin;
	vec3_t scriptedAngles;
	vec3_t trans;
	float yaw;
	float fDist;
	vec3_t tempAxis[3];
	vec3_t axis[4];
	qboolean bLookAt;
	actor_t *pActor;
	trace_t trace;
	vec3_t vStart;
	vec3_t vEnd;
	const XAnim_s *anims;
	vec3_t endpos;

	if ( !(ent->flags & FL_SUPPORTS_ANIMSCRIPTED) )
	{
		Scr_ObjectError(va("entity (classname: '%s') does not currently support animscripted", SL_ConvertToString(ent->classname)));
	}

	pActor = ent->actor;
	bLookAt = pActor && pActor->fLookAtTurnAngle != 0.0f && pActor->bLookAtSetup;

	pAnimTree = GScr_GetEntAnimTree(ent);
	scripted = ent->scripted;
	if ( !scripted )
	{
		scripted = (animscripted_t *)MT_Alloc(sizeof(animscripted_t), 17);
		ent->scripted = scripted;
	}

	scripted->bStarted = 0;
	scripted->anim = (unsigned short)anim;
	scripted->root = (unsigned short)root;
	scripted->mode = animMode;

	anims = XAnimGetAnims(pAnimTree);

	if ( animMode == 1 )
	{
		VectorCopy(origin, vStart);
		vStart[2] += 36.0f;
		VectorCopy(origin, vEnd);
		vEnd[2] -= 18.0f;

		G_TraceCapsule(&trace, vStart, actorMins, actorMaxs, vEnd, ent->s.number, MASK_ANIMSCRIPTED);

		if ( !trace.allsolid && trace.fraction < 1.0f )
		{
			Vec3Lerp(vStart, vEnd, trace.fraction, scripted->axis[3]);
		}
		else
		{
			VectorCopy(origin, scripted->axis[3]);
		}

		scripted->fHeightOfs = 0.0f;
		scriptedAngles[1] = angles[1];
		scriptedAngles[2] = angles[2];
		scriptedAngles[0] = 0.0f;
		AnglesToAxis(scriptedAngles, scripted->axis);

		XAnimGetAbsDelta(anims, anim, rot, trans, 1.0f);
		fDist = Vec3Length(trans);
		MatrixTransformVector43(trans, scripted->axis, scriptedOrigin);
		yaw = RotationToYaw(rot);
		YawToAxis(yaw, tempAxis);
		MatrixMultiply(tempAxis, scripted->axis, axis);
		AxisToAngles(axis, scriptedAngles);

		VectorCopy(scriptedOrigin, vStart);
		vStart[2] += (fDist + 128.0f);
		VectorCopy(scriptedOrigin, vEnd);
		vEnd[2] -= (fDist + 128.0f);

		G_TraceCapsule(&trace, vStart, actorMins, actorMaxs, vEnd, ent->s.number, MASK_ANIMSCRIPTED);

		if ( !trace.allsolid && trace.fraction < 1.0f )
		{
			Vec3Lerp(vStart, vEnd, trace.fraction, endpos);
			Actor_GetCorpseAngles(ent->s.number, MASK_ANIMSCRIPTED, endpos, scriptedAngles[1], &scripted->fEndPitch, &scripted->fEndRoll, NULL);
		}
		else
		{
			scripted->fEndPitch = 0.0f;
			scripted->fEndRoll = 0.0f;
		}

		if ( XAnimGetLength(anims, anim) < 1.0f )
		{
			scripted->fOrientLerp = -1.0f;
		}
		else
		{
			scripted->fOrientLerp = 0.0f;
		}
	}
	else
	{
		VectorCopy(origin, scripted->axis[3]);
		AnglesToAxis(angles, scripted->axis);
	}

	if ( bLookAt )
	{
		float fLookAtStraightWeight = XAnimGetWeight(pAnimTree, pActor->animLookAtStraight);
		float fLookWeight = XAnimGetWeight(pAnimTree, pActor->animLookAtLeft);
		if ( fLookWeight > 0.0f )
		{
			XAnimSetGoalWeightKnob(pAnimTree, pActor->animLookAtLeft, fLookWeight, 0.2f, 1.0f, 0, 0);
		}
		else
		{
			fLookWeight = XAnimGetWeight(pAnimTree, pActor->animLookAtRight);
			if ( fLookWeight > 0.0f )
			{
				XAnimSetGoalWeightKnob(pAnimTree, pActor->animLookAtRight, fLookWeight, 0.2f, 1.0f, 0, 0);
			}
		}

		XAnimSetCompleteGoalWeight(pAnimTree, pActor->animLookAtStraight, fLookAtStraightWeight, 0.2f, 1.0f, 0, 0, 0);
		if ( root )
		{
			XAnimClearTreeGoalWeightsStrict(pAnimTree, root, 0.2f);
		}
	}
	else
	{
		XAnimClearTreeGoalWeightsStrict(pAnimTree, root, 0.2f);
	}

	if ( g_dumpAnimsCommands->current.integer == ent->s.number )
	{
		DumpAnimCommand("animscripted(internal)", pAnimTree, ent->scripted->anim, -1, 1.0f, 0.2f, 1.0f);
	}

	XAnimSetCompleteGoalWeight(pAnimTree, anim, 1.0f, 0.2f, 1.0f, notifyName, 0, !XAnimIsLooped(anims, anim));
	G_UpdateAnim(ent);

	XAnimCalcAbsDelta(pAnimTree, anim, rot, trans);
	MatrixTransformVector43(trans, scripted->axis, scriptedOrigin);
	yaw = RotationToYaw(rot);
	YawToAxis(yaw, tempAxis);
	MatrixMultiply(tempAxis, scripted->axis, axis);
	AxisToAngles(axis, scriptedAngles);

	VectorSubtract(ent->r.currentOrigin, scriptedOrigin, scripted->originError);
	AnglesSubtract(ent->r.currentAngles, scriptedAngles, scripted->anglesError);
}

/*
==================
G_ReduceOriginError
==================
*/
void G_ReduceOriginError( float *origin, float *originError, float frametime )
{
	float error;

	error = Vec3LengthSq(originError);
	if ( error != 0.0f )
	{
		float x2 = error * 0.5f;
		float y = error;
		long i = *(long *)&y;
		i = 0x5f3759df - (i >> 1);
		y = *(float *)&i;
		y = y * (1.5f - (x2 * y * y));

		error = 1.0f - frametime * 300.0f * y;
		if ( error > 0.0f )
		{
			VectorScale(originError, error, originError);
			VectorAdd(origin, originError, origin);
		}
		else
		{
			VectorClear(originError);
		}
	}
}

/*
==================
G_ReduceAnglesError
==================
*/
void G_ReduceAnglesError( float *angles, float *anglesError, float frametime, float angleLerpRate )
{
	int i;
	float change;

	change = angleLerpRate * frametime;
	for ( i = 0; i < 3; i++ )
	{
		if ( anglesError[i] != 0.0f )
		{
			if ( anglesError[i] > change )
			{
				anglesError[i] -= change;
				angles[i] = AngleNormalize360Accurate(angles[i] + anglesError[i]);
			}
			else if ( anglesError[i] < -change )
			{
				anglesError[i] += change;
				angles[i] = AngleNormalize360Accurate(angles[i] + anglesError[i]);
			}
			else
			{
				anglesError[i] = 0.0f;
			}
		}
	}
}

/*
==================
G_Animscripted_Think
==================
*/
void G_Animscripted_Think( gentity_t *ent )
{
	vec2_t rot;
	vec3_t origin;
	vec3_t trans;
	vec3_t angles;
	float yaw;
	vec3_t axis[4];
	vec3_t tempAxis[4];
	vec3_t parentRelAxis[4];
	XAnimTree_s *tree;
	animscripted_t *scripted;
	trace_t trace;
	vec3_t vStart;
	vec3_t vEnd;
	float fFraction;

	scripted = ent->scripted;
	if ( !scripted )
	{
		return;
	}

	tree = G_GetEntAnimTree(ent);
	if ( !tree || !scripted->anim )
	{
		MT_Free(scripted, sizeof(animscripted_t));
		ent->scripted = NULL;
		return;
	}

	XAnimCalcAbsDelta(tree, scripted->anim, rot, trans);
	MatrixTransformVector43(trans, scripted->axis, origin);
	yaw = RotationToYaw(rot);
	YawToAxis(yaw, tempAxis);
	MatrixMultiply(tempAxis, scripted->axis, axis);
	AxisToAngles(axis, angles);

	if ( scripted->mode == 1 )
	{
		VectorCopy(origin, vStart);
		vStart[2] = origin[2] + scripted->fHeightOfs + 18.0f;
		VectorCopy(origin, vEnd);
		vEnd[2] += scripted->fHeightOfs - 18.0f;

		G_TraceCapsule(&trace, vStart, actorMins, actorMaxs, vEnd, ent->s.number, MASK_ANIMSCRIPTED);

		if ( !trace.allsolid && trace.fraction < 1.0f )
		{
			vec3_t newOrigin;
			Vec3Lerp(vStart, vEnd, trace.fraction, newOrigin);
			scripted->fHeightOfs = newOrigin[2] - origin[2];
			VectorCopy(newOrigin, origin);
		}

		if ( scripted->fOrientLerp < 0.0f )
		{
			fFraction = XAnimGetTime(tree, scripted->anim);
		}
		else
		{
			scripted->fOrientLerp += 0.05f;
			if ( scripted->fOrientLerp > 1.0f )
			{
				scripted->fOrientLerp = 1.0f;
			}
			fFraction = scripted->fOrientLerp;
		}

		angles[0] += fFraction * scripted->fEndPitch;
		angles[2] += fFraction * scripted->fEndRoll;
	}

	G_ReduceOriginError(origin, scripted->originError, 0.05f);
	G_ReduceAnglesError(angles, scripted->anglesError, 0.05f, ent->angleLerpRate);

	if ( ent->tagInfo )
	{
		G_CalcTagParentRelAxis(ent, parentRelAxis);
		VectorCopy(origin, tempAxis[3]);
		AnglesToAxis(angles, tempAxis);
		MatrixMultiply43(tempAxis, parentRelAxis, axis);
		VectorCopy(axis[3], ent->r.currentOrigin);
		AxisToAngles(axis, ent->r.currentAngles);
		G_CalcTagAxis(ent, qfalse);
	}
	else
	{
		VectorCopy(origin, ent->r.currentOrigin);
		VectorCopy(angles, ent->r.currentAngles);
	}

	if ( !scripted->bStarted )
	{
		scripted->bStarted = 1;
		return;
	}

	if ( XAnimHasFinished(tree, scripted->anim) )
	{
		XAnimSetCompleteGoalWeight(tree, scripted->anim, 1.0f, 0.2f, 1.0f, 0, 0, 0);
		scripted->anim = 0;
	}
}

/*
==================
GScr_GetStartOrigin
==================
*/
void GScr_GetStartOrigin()
{
	vec3_t origin;
	vec3_t angles;
	scr_anim_s anim;
	vec2_t rot;
	vec3_t trans;
	vec3_t axis[4];
	vec3_t startOrigin;
	const XAnim_s *anims;

	Scr_GetVector(0, origin);
	Scr_GetVector(1, angles);
	anim = Scr_GetAnim(2, NULL);
	anims = Scr_GetAnims(anim.tree);
	XAnimGetAbsDelta(anims, anim.index, rot, trans, 0.0f);
	VectorCopy(origin, axis[3]);
	AnglesToAxis(angles, axis);
	MatrixTransformVector43(trans, axis, startOrigin);
	Scr_AddVector(startOrigin);
}

/*
==================
GScr_GetStartAngles
==================
*/
void GScr_GetStartAngles()
{
	vec3_t origin;
	vec3_t angles;
	scr_anim_s anim;
	vec2_t rot;
	vec3_t trans;
	vec3_t axis[4];
	float yaw;
	vec3_t tempAxis[3];
	vec3_t startAxis[3];
	vec3_t startAngles;
	const XAnim_s *anims;

	Scr_GetVector(0, origin);
	Scr_GetVector(1, angles);
	anim = Scr_GetAnim(2, NULL);
	anims = Scr_GetAnims(anim.tree);
	XAnimGetAbsDelta(anims, anim.index, rot, trans, 0.0f);
	VectorCopy(origin, axis[3]);
	AnglesToAxis(angles, axis);
	yaw = RotationToYaw(rot);
	YawToAxis(yaw, tempAxis);
	MatrixMultiply(tempAxis, axis, startAxis);
	AxisToAngles(startAxis, startAngles);
	Scr_AddVector(startAngles);
}

/*
==================
GScr_GetCycleOriginOffset
==================
*/
void GScr_GetCycleOriginOffset()
{
	vec3_t offset;
	vec3_t angles;
	scr_anim_s anim;
	vec2_t rot;
	vec3_t trans;
	vec3_t axis[4];
	vec3_t startOrigin;
	vec3_t endOrigin;
	const XAnim_s *anims;

	Scr_GetVector(0, angles);
	anim = Scr_GetAnim(1, NULL);
	AnglesToAxis(angles, axis);
	anims = Scr_GetAnims(anim.tree);
	XAnimGetAbsDelta(anims, anim.index, rot, startOrigin, 0.0f);
	XAnimGetAbsDelta(anims, anim.index, rot, endOrigin, 1.0f);
	VectorSubtract(endOrigin, startOrigin, trans);
	MatrixTransformVector(trans, axis, offset);
	Scr_AddVector(offset);
}

#include "../qcommon/qcommon.h"
#include "g_local.h"

// Unused; original name unknown.
void SentientCmd_Stub1(int value, int *dest)
{
	*dest = value;
}

// Empty and unused; original name unknown.
void SentientCmd_Stub2(void)
{
}

static sentient_t *__fastcall Sentient_Get( scr_entref_t entref, const char *cmdName )
{
	if ( entref.classnum == CLASS_NUM_ENTITY && g_entities[entref.entnum].sentient )
	{
		return g_entities[entref.entnum].sentient;
	}

	Scr_ObjectError("not a sentient");
	return NULL;
}

void SentientCmd_GetEnemySqDist( scr_entref_t entref )
{
	Sentient_Get(entref, "SentientCmd_GetEnemySqDist");
	Scr_Error("GetEnemySqDist is depricated, use GetClosestEnemySqDist.\n");
}

void SentientCmd_GetClosestEnemySqDist( scr_entref_t entref )
{
	sentient_t *self;
	sentient_t *pEnemy;
	team_t enemyTeam;
	int iTeamFlags;
	float minSqDist;
	vec3_t myPos;
	vec3_t enemyPos;

	self = Sentient_Get(entref, "SentientCmd_GetClosestEnemySqDist");
	minSqDist = 1e8f;
	enemyTeam = Sentient_EnemyTeam(self->eTeam);
	if ( enemyTeam == TEAM_FREE )
	{
		return;
	}

	iTeamFlags = 1 << enemyTeam;
	Sentient_GetOrigin(self, myPos);

	for ( pEnemy = Sentient_FirstSentient(iTeamFlags); pEnemy; pEnemy = Sentient_NextSentient(pEnemy, iTeamFlags) )
	{
		if ( self->ent->actor->sentientInfo[pEnemy - level.sentients].lastKnownPosTime > 0
		  && !(pEnemy->ent->flags & FL_NOTARGET)
		  && !pEnemy->bIgnoreMe )
		{
			Sentient_GetOrigin(pEnemy, enemyPos);
			vec3_t vDelta;
			VectorSubtract(enemyPos, myPos, vDelta);
			float sqDist = Vec3LengthSq(vDelta);
			if ( sqDist < minSqDist )
			{
				minSqDist = sqDist;
			}
		}
	}

	Scr_AddFloat(minSqDist);
}

static const BuiltinMethodDef methods[] =
{
	{ "getenemysqdist", SentientCmd_GetEnemySqDist, 0 },
	{ "getclosestenemysqdist", SentientCmd_GetClosestEnemySqDist, 0 },
};

BuiltinMethod Sentient_GetMethod( const char **pName )
{
	unsigned int i;
	const char *name;

	name = *pName;
	for ( i = 0; i < sizeof(methods) / sizeof(methods[0]); i++ )
	{
		if ( !strcmp(name, methods[i].actionString) )
		{
			*pName = methods[i].actionString;
			return methods[i].actionFunc;
		}
	}

	return NULL;
}

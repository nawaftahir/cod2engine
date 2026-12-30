#include "../qcommon/qcommon.h"
#include "g_local.h"

struct sentient_fields_t
{
	const char *name;
	int ofs;
	int type;
	void (*setter)( sentient_t *, const sentient_fields_t * );
	void (*getter)( sentient_t *, const sentient_fields_t * );
};

#define SFIELD(f) offsetof(sentient_t, f)

static void SentientScr_ReadOnly( sentient_t *pSelf, const sentient_fields_t *pField )
{
	Scr_Error(va("sentient property '%s' is read-only", pField->name));
}

static void SentientScr_SetTeam( sentient_t *pSelf, const sentient_fields_t *pField )
{
	const char *pszTeam;

	pszTeam = Scr_GetString(0);
	if ( !stricmp(pszTeam, "axis") )
	{
		Sentient_SetTeam(pSelf, TEAM_AXIS);
	}
	else if ( !stricmp(pszTeam, "allies") )
	{
		Sentient_SetTeam(pSelf, TEAM_ALLIES);
	}
	else if ( !stricmp(pszTeam, "neutral") )
	{
		Sentient_SetTeam(pSelf, TEAM_NEUTRAL);
	}
	else
	{
		Scr_Error(va("unknown team '%s', should be axis, allies, or neutral\n", pszTeam));
	}
}

static void SentientScr_GetTeam( sentient_t *pSelf, const sentient_fields_t *pField )
{
	switch ( pSelf->eTeam )
	{
	case TEAM_AXIS:
		Scr_AddString("axis");
		break;
	case TEAM_ALLIES:
		Scr_AddString("allies");
		break;
	case TEAM_NEUTRAL:
		Scr_AddString("neutral");
		break;
	case TEAM_DEAD:
		Scr_AddString("dead");
		break;
	default:
		break;
	}
}

static const sentient_fields_t fields[] =
{
	{ "team", SFIELD(eTeam), F_INT, SentientScr_SetTeam, SentientScr_GetTeam },
	{ "threatbias", SFIELD(iThreatBias), F_INT, NULL, NULL },
	{ "node", SFIELD(pClaimedNode), F_PATHNODE, SentientScr_ReadOnly, NULL },
	{ "enemy", SFIELD(enemy), F_SENTIENT, SentientScr_ReadOnly, NULL },
	{ "ignoreme", SFIELD(bIgnoreMe), F_BYTE, NULL, NULL },
	{ NULL }
};

void GScr_AddFieldsForSentient()
{
	const sentient_fields_t *f;

	for ( f = fields; f->name; f++ )
	{
		Scr_AddClassField(CLASS_NUM_ENTITY, f->name, (unsigned short)(f - fields) | 0x4000);
	}
}

void Scr_SetSentientField( sentient_t *sentient, int offset )
{
	const sentient_fields_t *f;

	f = &fields[offset];
	if ( f->setter )
	{
		f->setter(sentient, f);
	}
	else
	{
		Scr_SetGenericField((unsigned char *)sentient, f->type, f->ofs);
	}
}

void Scr_GetSentientField( sentient_t *sentient, int offset )
{
	const sentient_fields_t *f;

	f = &fields[offset];
	if ( f->getter )
	{
		f->getter(sentient, f);
	}
	else
	{
		Scr_GetGenericField((unsigned char *)sentient, f->type, f->ofs);
	}
}

#include "../qcommon/qcommon.h"
#include "g_local.h"

static const client_fields_t fields[] =
{
	{ NULL }
};

void GScr_AddFieldsForClient()
{
	const client_fields_t *f;

	for ( f = fields; f->name; f++ )
	{
		Scr_AddClassField(CLASS_NUM_ENTITY, f->name, (unsigned short)(f - fields) | 0x4000);
	}
}

void Scr_SetClientField( gclient_s *client, int offset )
{
	const client_fields_t *f;

	f = &fields[offset];
	if ( f->setter )
	{
		f->setter(client, f);
	}
	else
	{
		Scr_SetGenericField((unsigned char *)client, f->type, f->ofs);
	}
}

void Scr_GetClientField( gclient_s *client, int offset )
{
	const client_fields_t *f;

	f = &fields[offset];
	if ( f->getter )
	{
		f->getter(client, f);
	}
	else
	{
		Scr_GetGenericField((unsigned char *)client, f->type, f->ofs);
	}
}

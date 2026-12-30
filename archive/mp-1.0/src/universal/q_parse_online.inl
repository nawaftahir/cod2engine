	ParseThreadInfo *parse;
	parseInfo_t *pi;

	parse = Com_GetParseThreadInfo();
	pi = &parse->parseInfo[parse->parseInfoNum];

	if ( pi->ungetToken )
	{
		pi->ungetToken = false;

		if ( !pi->spaceDelimited )
		{
			PP_RETVAL( pi->token );
		}

		*pp_data_p = pi->backup_text;
		pi->lines = pi->backup_lines;
	}

	PP_RETVAL( Com_ParseExt( pp_data_p, qfalse ) );

%{
/* Turn the text of a definition file into tokens. Included by grammar.y. */

#define YY_NEVER_INTERACTIVE 0

#define YY_USER_ACTION              \
    yylval.pos = s_position;             \
    s_parse_tokPos = s_position;             \
    s_position += yyleng;

#define YY_INPUT( buf, result, max_size )                                       \
    {                                                                           \
        char c = '*';                                                           \
        int  n;                                                                 \
        for ( n = 0; n < max_size && ( c = *s_buffer++ ) != 0 && c != '\n'; ++n ) \
            buf[n] = (char)c;                                                   \
        if ( c == '\n' )                                                        \
            buf[n++] = (char)c;                                                 \
        else if ( c == 0 )                                                      \
            s_buffer--;                                                           \
        result = n;                                                             \
    }

#define RETURN( token )                                        \
    s_cur_last_token = token;                                       \
    if ( s_tokenFunc )                                          \
        TokenCallback();                                       \
    return token;

static const char *s_tokenNames[] =     /* 0x00446e40 */
{
    "TOKEN_EOL",
    "TOKEN_IDENTIFIER",
    "TOKEN_STRING",
    "TOKEN_LEFT_BRACES",
    "TOKEN_RIGHT_BRACES",
    "TOKEN_LEFT_BRACKET",
    "TOKEN_RIGHT_BRACKET",
    "TOKEN_LEFT_SQUARE_BRACKET",
    "TOKEN_RIGHT_SQUARE_BRACKET",
    "TOKEN_LOGICAL_OR",
    "TOKEN_LOGICAL_AND",
    "TOKEN_NOT",
    "TOKEN_INTEGER",
    "TOKEN_FLOAT",
    "TOKEN_HCONTAINER",
    "TOKEN_VCONTAINER",
    "TOKEN_SCROLLBOX",
    "TOKEN_SIMPLELISTBOX",
    "TOKEN_EDIT",
    "TOKEN_MULTIEDIT",
    "TOKEN_SPINEDIT",
    "TOKEN_FLOATEDIT",
    "TOKEN_FILEEDIT",
    "TOKEN_MULTIFILEEDIT",
    "TOKEN_ENUM",
    "TOKEN_INT_TYPE",
    "TOKEN_FLOAT_TYPE",
    "TOKEN_COLOR_TYPE",
    "TOKEN_STRUCT",
    "TOKEN_MAP",
    "TOKEN_LISTBOX",
    "TOKEN_BUTTON",
    "TOKEN_CHECKBOX",
    "TOKEN_COLORPICKER",
    "TOKEN_EVENT",
    "TOKEN_EXEC",
    "TOKEN_COMMA",
    "TOKEN_STRING_TYPE",
    "TOKEN_EQUALITY",
    "TOKEN_INEQUALITY",
    "TOKEN_NULL",
    "TOKEN_CONDITIONAL",
    "TOKEN_COLON",
    "TOKEN_REF",
    "TOKEN_DATA",
    "TOKEN_DATANAME",
    "TOKEN_DATAVIEW",
    "TOKEN_FILTER",
    "TOKEN__DEFINE",
    "TOKEN_KEYENUM"
};

static int         s_failed;        /* 0x00465b0c */
static const char *s_buffer;              /* 0x00465b08 */
static int         s_cur_last_token;         /* 0x00465aec */
static int         s_position;               /* 0x00465b04 */
static int         s_parse_tokPos;          /* 0x00465ae8 */
int                g_lineCount;        /* 0x00465bec */

static void ( *s_tokenFunc )( const char *name, const char *text );  /* 0x00465afc */


/* 0x0042f870 */
void TokenCallback( void )
{
    s_tokenFunc( s_tokenNames[s_cur_last_token - TOKEN_EOL], yytext );
}


/* 0x0042f890 */
void TextValue( const char *text, int len )
{
    yylval.value.string = (char *)malloc( len + 1 );
    strncpy( yylval.value.string, text, len );
    yylval.value.string[len] = 0;
}


/* 0x0042f8c0 */
static void StringValue( const char *text, int len )
{
    char *out;

    out                 = (char *)malloc( len + 1 );
    yylval.value.string = out;

    while ( len )
    {
        if ( *text != '\\' )
        {
            len--;
            *out++ = *text;
        }
        else
        {
            len--;

            if ( !len )
            {
                break;
            }

            text++;

            switch ( *text )
            {
            case 'n':
                *out = '\n';
                break;

            case 'r':
                *out = '\r';
                break;

            case 't':
                *out = '\t';
                break;

            default:
                *out = *text;
                break;
            }

            out++;
            len--;
        }

        text++;
    }

    *out = 0;
}


/* 0x0042f930 */
void IntValue( const char *text )
{
    sscanf( text, "%d", &yylval.value );
}


/* 0x0042f950 */
void FloatValue( const char *text )
{
    sscanf( text, "%f", &yylval.value );
}

%}

%x IN_CODE
%x IN_COMMENT

ID          [A-Za-z_][A-Za-z0-9_]*
INT         -?[0-9]+
FLOAT       -?([0-9]+|[0-9]*\.[0-9]+)(E[-+]?[0-9]+)?

%%

<*>\n                               { g_lineCount++; }

<IN_COMMENT>"*/"                    { BEGIN( IN_CODE ); }
<IN_COMMENT>.                       { }

<IN_CODE>[ \t\r]+                   { }
<IN_CODE>"//".*                     { }
<IN_CODE>"/*"                       { BEGIN( IN_COMMENT ); }

<IN_CODE>\"(\\.|[^\"\\\n])*\"       { StringValue( yytext + 1, yyleng - 2 ); RETURN( TOKEN_STRING ); }

<IN_CODE>"{"                        { RETURN( TOKEN_LEFT_BRACES ); }
<IN_CODE>"}"                        { RETURN( TOKEN_RIGHT_BRACES ); }
<IN_CODE>"("                        { RETURN( TOKEN_LEFT_BRACKET ); }
<IN_CODE>")"                        { RETURN( TOKEN_RIGHT_BRACKET ); }
<IN_CODE>"["                        { RETURN( TOKEN_LEFT_SQUARE_BRACKET ); }
<IN_CODE>"]"                        { RETURN( TOKEN_RIGHT_SQUARE_BRACKET ); }
<IN_CODE>"||"                       { RETURN( TOKEN_LOGICAL_OR ); }
<IN_CODE>"&&"                       { RETURN( TOKEN_LOGICAL_AND ); }
<IN_CODE>"!"                        { RETURN( TOKEN_NOT ); }

<IN_CODE>{INT}                      { IntValue( yytext ); RETURN( TOKEN_INTEGER ); }
<IN_CODE>{FLOAT}                    { FloatValue( yytext ); RETURN( TOKEN_FLOAT ); }

<IN_CODE>"hcontainer"               { RETURN( TOKEN_HCONTAINER ); }
<IN_CODE>"vcontainer"               { RETURN( TOKEN_VCONTAINER ); }
<IN_CODE>"scrollbox"                { RETURN( TOKEN_SCROLLBOX ); }
<IN_CODE>"simplelistbox"            { RETURN( TOKEN_SIMPLELISTBOX ); }
<IN_CODE>"edit"                     { RETURN( TOKEN_EDIT ); }
<IN_CODE>"multiedit"                { RETURN( TOKEN_MULTIEDIT ); }
<IN_CODE>"spinedit"                 { RETURN( TOKEN_SPINEDIT ); }
<IN_CODE>"floatedit"                { RETURN( TOKEN_FLOATEDIT ); }
<IN_CODE>"fileedit"                 { RETURN( TOKEN_FILEEDIT ); }
<IN_CODE>"multifileedit"            { RETURN( TOKEN_MULTIFILEEDIT ); }
<IN_CODE>"enum"                     { RETURN( TOKEN_ENUM ); }
<IN_CODE>"int"                      { RETURN( TOKEN_INT_TYPE ); }
<IN_CODE>"float"                    { RETURN( TOKEN_FLOAT_TYPE ); }
<IN_CODE>"color"                    { RETURN( TOKEN_COLOR_TYPE ); }
<IN_CODE>"struct"                   { RETURN( TOKEN_STRUCT ); }
<IN_CODE>"map"                      { RETURN( TOKEN_MAP ); }
<IN_CODE>"listbox"                  { RETURN( TOKEN_LISTBOX ); }
<IN_CODE>"button"                   { RETURN( TOKEN_BUTTON ); }
<IN_CODE>"checkbox"                 { RETURN( TOKEN_CHECKBOX ); }
<IN_CODE>"colorpicker"              { RETURN( TOKEN_COLORPICKER ); }
<IN_CODE>"event"                    { RETURN( TOKEN_EVENT ); }
<IN_CODE>"exec"                     { RETURN( TOKEN_EXEC ); }
<IN_CODE>"string"                   { RETURN( TOKEN_STRING_TYPE ); }

<IN_CODE>"#name"                    { RETURN( TOKEN__DEFINE ); }
<IN_CODE>"#dll"                     { RETURN( TOKEN__DEFINE ); }
<IN_CODE>"#source_dir"              { RETURN( TOKEN__DEFINE ); }
<IN_CODE>"#target_dir"              { RETURN( TOKEN__DEFINE ); }
<IN_CODE>"#target_sub_asset_dir"    { RETURN( TOKEN__DEFINE ); }
<IN_CODE>"#file_ext"                { RETURN( TOKEN__DEFINE ); }
<IN_CODE>"#version"                 { RETURN( TOKEN__DEFINE ); }

<IN_CODE>","                        { RETURN( TOKEN_COMMA ); }
<IN_CODE>"=="                       { RETURN( TOKEN_EQUALITY ); }
<IN_CODE>"!="                       { RETURN( TOKEN_INEQUALITY ); }
<IN_CODE>"NULL"                     { RETURN( TOKEN_NULL ); }
<IN_CODE>"?"                        { RETURN( TOKEN_CONDITIONAL ); }
<IN_CODE>":"                        { RETURN( TOKEN_COLON ); }
<IN_CODE>"ref"                      { RETURN( TOKEN_REF ); }
<IN_CODE>"data"                     { RETURN( TOKEN_DATA ); }
<IN_CODE>"dataname"                 { RETURN( TOKEN_DATANAME ); }
<IN_CODE>"dataview"                 { RETURN( TOKEN_DATAVIEW ); }
<IN_CODE>"filter"                   { RETURN( TOKEN_FILTER ); }
<IN_CODE>"keyenum"                  { RETURN( TOKEN_KEYENUM ); }

<IN_CODE>{ID}                       { TextValue( yytext, yyleng ); RETURN( TOKEN_IDENTIFIER ); }

<*>.                                { s_failed = 1; Grammar_Error( s_parse_tokPos, "bad token:\n%s:\n%s\n", s_tokenNames[s_cur_last_token - TOKEN_EOL], yytext ); }

%%

/* Only gives lib.exe the __stdcall names of the functions the converter imports. Never linked in. */
void __stdcall mysql_free_result( int a ) {}
int  __stdcall mysql_init( int a ) { return 0; }
int  __stdcall mysql_real_connect( int a, int b, int c, int d, int e, int f, int g, int h ) { return 0; }
int  __stdcall mysql_affected_rows( int a ) { return 0; }
int  __stdcall mysql_query( int a, int b ) { return 0; }
int  __stdcall mysql_error( int a ) { return 0; }
int  __stdcall mysql_store_result( int a ) { return 0; }
void __stdcall mysql_close( int a ) {}
int  __stdcall mysql_fetch_row( int a ) { return 0; }

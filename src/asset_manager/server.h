#ifndef SERVER_H
#define SERVER_H

#include <string>

class ConvertValue;

extern std::string g_cacheSqlServer;
extern std::string g_cacheFilePath;

bool Server_SelectAsset( ConvertValue *import, int gdfVersion );
bool Server_FetchCachedAsset( void );
bool Server_StartCachingAsset( void );
bool Server_AddSourceToAsset( const char *filename );
bool Server_AddTargetToAsset( const char *filename );
bool Server_FinishCachingAsset( void );
void Server_Shutdown( void );

#endif

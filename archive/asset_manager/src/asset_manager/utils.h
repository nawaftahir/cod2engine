/* Original: e:\trees\asset_manager\asset_manager\utils.h (name from utils.cpp) */

#ifndef UTILS_H
#define UTILS_H

#include <string>

/* Platform picked for the converter dlls and its names. Original names unknown. */
extern int         g_platform;              /* 0x00465530 */
extern std::string g_platformDirs[3];      /* 0x00465588 */

extern std::string g_sourceBaseDir;       /* 0x0046555c */
extern std::string g_tgtBaseDir;       /* 0x00465534 */

extern defFileMap_t g_dataFiles;             /* 0x00465578 */

bool RunCommand( const char *command );
bool CanWriteFile( const std::string &fileName );
void SetBaseDir( const char *currDir, int levelsUp );

#endif

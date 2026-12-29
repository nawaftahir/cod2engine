#ifndef UTILS_H
#define UTILS_H

#include <string>
#include <vector>
#include <map>

enum ConverterPlatform
{
    CONVERTER_PLATFORM_NOT_SET,
    CONVERTER_PLATFORM_PC,
    CONVERTER_PLATFORM_XENON,

    CONVERTER_PLATFORM_COUNT
};

/* A folder that the files of a def file go to. */
struct TargetDir
{
    std::string  dir;
    bool         assetDir;      /* #target_sub_asset_dir */
};

/* The "#" lines at the top of a def file. */
struct DefFile
{
    std::string               fileName;
    std::string               name;
    std::string               dll;
    std::string               sourceDir;
    std::string               fileExt;
    bool                      hasFileExt;
    int                       version;
    std::vector< TargetDir >  targetDirs;
};

extern int                                 g_platform;
extern std::map< std::string, DefFile * >  g_defByName;
extern std::map< std::string, DefFile * >  g_defByFile;
extern std::string                         g_srcCachePath;
extern std::string                         g_tgtCachePath;
extern std::string                         platformNames[CONVERTER_PLATFORM_COUNT];

std::string  MakeTabs( int indent );
std::string  ConvertToFileFormat( std::string str );
std::string  MakeRelativePath( std::string base, std::string full );
void         FindBasePath( const char *dir, int levelsUp );
bool         RunCommand( const char *command );
bool         CanWriteFile( const std::string &fileName );

#endif

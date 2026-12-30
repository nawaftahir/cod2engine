#ifndef COD2_MSVC_DIRENT_H
#define COD2_MSVC_DIRENT_H
#ifdef _WIN32

#define DT_UNKNOWN 0
#define DT_DIR     4
#define DT_REG     8

struct dirent {
    char d_name[260];
    int  d_type;
};

typedef struct cod2_DIR DIR;

#ifdef __cplusplus
extern "C" {
#endif
DIR           *opendir(const char *path);
struct dirent *readdir(DIR *dir);
int            closedir(DIR *dir);
void           rewinddir(DIR *dir);
#ifdef __cplusplus
}
#endif

#endif /* _WIN32 */
#endif

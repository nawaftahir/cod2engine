#ifndef MD4_H
#define MD4_H

#ifdef __cplusplus
extern "C" {
#endif

unsigned int  Com_BlockChecksum( const void *buffer, int length );
void          Com_BlockChecksum128( const void *buffer, int length, unsigned int *digest );

#ifdef __cplusplus
}
#endif

#endif

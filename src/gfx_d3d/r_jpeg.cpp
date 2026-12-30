#include "r_local.h"
#include <stdio.h>
#define INT32 JpegInt32
extern "C" {
#include "../jpeg-6/jpeglib.h"
}
#undef INT32
#include <stddef.h>

struct JpegMemoryDestination
{
    jpeg_destination_mgr pub;
    byte *buffer;
    size_t size;
};







static int hackSize;

static void init_destination(j_compress_ptr cinfo);
static boolean empty_output_buffer(j_compress_ptr cinfo);
static void term_destination(j_compress_ptr cinfo);
static void *Z_MallocJpeg(size_t size);
static void Z_FreeJpeg(void *pointer, size_t size);
static void ExitJpeg();
static void PrintfJpeg(char *message);
static void jpegDest(j_compress_ptr cinfo, byte *buffer, size_t size);
void R_SaveJpg(const char *filename, int quality, int width, int height, byte *pixels);
void R_LoadJpg(const char *filename, byte **file, byte **pixels,
    int *width, int *height, D3DFORMAT *format);

static void init_destination(j_compress_ptr cinfo)
{
    JpegMemoryDestination *dest = (JpegMemoryDestination *)cinfo->dest;
    dest->pub.next_output_byte = dest->buffer;
    dest->pub.free_in_buffer = dest->size;
}

static boolean empty_output_buffer(j_compress_ptr cinfo)
{
    return TRUE;
}

static void term_destination(j_compress_ptr cinfo)
{
    JpegMemoryDestination *dest = (JpegMemoryDestination *)cinfo->dest;
    hackSize = (int)(dest->size - dest->pub.free_in_buffer);
}


static void jpegDest(j_compress_ptr cinfo, byte *buffer, size_t size)
{
    if (!cinfo->dest)
        cinfo->dest = (jpeg_destination_mgr *)(*cinfo->mem->alloc_small)((j_common_ptr)cinfo,
            JPOOL_PERMANENT, sizeof(JpegMemoryDestination));
    JpegMemoryDestination *dest = (JpegMemoryDestination *)cinfo->dest;
    dest->pub.init_destination = init_destination;
    dest->pub.empty_output_buffer = empty_output_buffer;
    dest->pub.term_destination = term_destination;
    dest->buffer = buffer;
    dest->size = size;
}

static void *Z_MallocJpeg(size_t size)
{
    return ri.Z_MallocInternal(size);
}

static void Z_FreeJpeg(void *ptr, size_t size)
{
    ri.Z_FreeInternal(ptr);
}

static void ExitJpeg()
{
    ri.Error(ERR_FATAL, "jpeg internal error");
}

static void PrintfJpeg(char *message)
{
    ri.Printf(0, "%s\n", message);
}

void R_SaveJpg(const char *filename, int quality, int width, int height, byte *image_buffer)
{
    jpeg_compress_struct cinfo;
    jpeg_error_mgr error;
    cinfo.err = jpeg_std_error(&error, ExitJpeg, PrintfJpeg);
    cinfo.alloc.malloc = Z_MallocJpeg;
    cinfo.alloc.free = Z_FreeJpeg;
    jpeg_create_compress(&cinfo);
    int size = width * height * 3;
    byte *output = (byte *)ri.Hunk_AllocateTempMemoryInternal(size);
    jpegDest(&cinfo, output, size);
    cinfo.image_width = width;
    cinfo.image_height = height;
    cinfo.input_components = 3;
    cinfo.in_color_space = JCS_RGB;
    jpeg_set_defaults(&cinfo);
    jpeg_set_quality(&cinfo, quality, TRUE);
    jpeg_start_compress(&cinfo, TRUE);
    int stride = width * 3;
    while (cinfo.next_scanline < cinfo.image_height)
    {
        JSAMPROW row = image_buffer + cinfo.next_scanline * stride;
        jpeg_write_scanlines(&cinfo, &row, 1);
    }
    jpeg_finish_compress(&cinfo);
    ri.FS_WriteFile(filename, output, hackSize);
    ri.Hunk_FreeTempMemory(output);
    jpeg_destroy_compress(&cinfo);
}
































































































































































void R_LoadJpg(const char *filepath, byte **file, byte **pic,
    int *width, int *height, D3DFORMAT *imageFormat)
{
    byte *input;
    int filesize = ri.FS_ReadFile(filepath, (void **)&input);
    if (!input)
        return;
#line 291
	assert( filesize >= 0 );
    jpeg_decompress_struct cinfo;
    jpeg_error_mgr error;
    cinfo.err = jpeg_std_error(&error, ExitJpeg, PrintfJpeg);
    cinfo.alloc.malloc = Z_MallocJpeg;
    cinfo.alloc.free = Z_FreeJpeg;
    jpeg_create_decompress(&cinfo);
    jpeg_memory_src(&cinfo, input, filesize);
    jpeg_read_header(&cinfo, TRUE);
    jpeg_start_decompress(&cinfo);
    if (cinfo.output_width > (unsigned int)vidConfig.maxTextureSize ||
        cinfo.output_height > (unsigned int)vidConfig.maxTextureSize)
    {
        ri.Printf(2, "WARNING: image '%s' is larger than %i on at least one side\n",
            filepath, vidConfig.maxTextureSize);
        jpeg_destroy_decompress(&cinfo);
        ri.FS_FreeFile(input);
        return;
    }
    if (cinfo.output_components != 3)
    {
        ri.Printf(2, "WARNING: jpeg image '%s' is not RGB\n", filepath);
        jpeg_destroy_decompress(&cinfo);
        ri.FS_FreeFile(input);
        return;
    }
    *width = cinfo.output_width;
    *height = cinfo.output_height;
    *imageFormat = D3DFMT_A8R8G8B8;
    byte *output = (byte *)ri.Hunk_AllocateTempMemoryInternal(cinfo.output_width * cinfo.output_height * 4);
    *pic = output;
    int stride = cinfo.output_width * 4;
    *file = input;
    while (cinfo.output_scanline < cinfo.output_height)
    {
        JSAMPROW row = output;
        jpeg_read_scanlines(&cinfo, &row, 1);
        for (int x = cinfo.output_width - 1; x >= 0; --x)
        {
            output[x * 4 + 3] = 255;
            output[x * 4 + 2] = output[x * cinfo.output_components + 2];
            output[x * 4 + 1] = output[x * cinfo.output_components + 1];
            output[x * 4] = output[x * cinfo.output_components];
        }
        output += stride;
    }
    jpeg_finish_decompress(&cinfo);
    jpeg_destroy_decompress(&cinfo);
}

int marker_r_jpeg;

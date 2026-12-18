// PC 1.0 wavelet decoder; names from references, layouts from the anchor.
#include "r_rad_local.h"
#include "../universal/q_header_static.h"
#include "r_image_wavelet_tables.h"





















static void Wavelet_ConsumeBits(unsigned short bitCount, WaveletDecode *decode)
{
	unsigned int bytes;

#line 30
	assert( bitCount > 0 && bitCount <= 16 );
#line 31
	assert( decode->bit >= 0 && decode->bit < 8 );
	decode->value >>= bitCount;
	bytes = (((unsigned int)decode->data[3] << 8 | decode->data[2]) << 8 | decode->data[1]) << 8 | decode->data[0];
	decode->value |= bytes >> decode->bit << (16 - bitCount);
	decode->bit += bitCount;
	decode->data += decode->bit >> 3;
	decode->bit &= 7;
}



static int Wavelet_DecodeValue(const WaveletHuffmanDecode *table, unsigned short bitCount, int bias, WaveletDecode *decode)
{
	int index;
	int value;

#line 47
	assert( (1 << bitCount) - 1 >= bias * 2 - 1 );
#line 48
	assert( (1 << (bitCount - 1)) - 1 < bias * 2 - 1 );
	index = decode->value & 0xfff;
	Wavelet_ConsumeBits(table[index].bits, decode);
	value = table[index].value;
	if (value == -32768)
	{
		value = (decode->value & ((1 << bitCount) - 1)) - bias;
		Wavelet_ConsumeBits(bitCount, decode);
	}
	return value;
}






static void Wavelet_AddDeltaToMipmap(byte *inout, int size, WaveletDecode *decode)
{
	int index = 0;
	if (decode->channels == decode->bpp)
	{
		int remaining = size * decode->channels;
		do
		{
			int delta = Wavelet_DecodeValue(waveletDecodeAlpha, 9, 255, decode);
			*inout += delta;
			++inout;
		} while (--remaining);
	}
	else
	{
#line 80
		assert( decode->bpp == decode->channels + 1 );
		do
		{
			int remaining = decode->channels;
			do
			{
				int delta = Wavelet_DecodeValue(waveletDecodeAlpha, 9, 255, decode);
				inout[index] += delta;
				++index;
			} while (--remaining);
			inout[index++] = 255;
		} while (--size);
	}
}


// Retail: decode fields value/bit/data 0/2/4, dimensions 8/c, channels/bpp 10/14.
void Wavelet_DecompressLevel(byte *src, byte *dst, WaveletDecode *decode)
{
	int coeff[4][3];
	int parity;
	int base;
	int w;
	int h;
	int x;
	int y;
	int size;
	int channel;
	int dstBpp;
	int stride;
	int dstStep;
	int alpha0;
	int alpha1;
	bool needsMipDelta;

#line 115
	assert( decode->bpp == decode->channels || (decode->bpp == 4 && decode->channels == 3) );
#line 116
	assert( decode->mipLevel >= 0 );
	w = decode->width >> decode->mipLevel;
	h = decode->height >> decode->mipLevel;
	if (w <= 1 || h <= 1)
	{
		if (w < 1)
			w = 1;
		if (h < 1)
			h = 1;
		size = w + h - 1;


#line 128
		assert( size >= 1 );
		do
		{
			for (channel = 0; channel < decode->channels; ++channel)
				*dst++ = *decode->data++;
			if (decode->bpp != decode->channels)
				*dst++ = 255;
		} while (--size);
		return;
	}
	if (!decode->dataInitialized)
	{
		decode->value = decode->data[0] | decode->data[1] << 8;
		decode->bit = 0;
		decode->data += 2;
		decode->dataInitialized = true;
	}
	dstBpp = decode->bpp;
	stride = w * decode->bpp;
	dstStep = 2 * dstBpp;
	alpha0 = dstBpp - 1;
	alpha1 = dstStep - 1;
	needsMipDelta = (decode->value & 1) != 0;
	Wavelet_ConsumeBits(1, decode);
	if (needsMipDelta)
		Wavelet_AddDeltaToMipmap(src, w * h / 4, decode);
	for (y = 0; y < h; y += 2)
	{
		for (x = 0; x < w; x += 2)
		{






#line 164
			assert( dst + stride + dstBpp <= src || dst > src );
			if (decode->channels != 1)
			{
				parity = decode->value & 1;
				Wavelet_ConsumeBits(1, decode);
				coeff[0][0] = Wavelet_DecodeValue(waveletDecodeBlue, 9, 255, decode);
				coeff[0][1] = Wavelet_DecodeValue(waveletDecodeBlue, 9, 255, decode);
				coeff[0][2] = Wavelet_DecodeValue(waveletDecodeBlue, 9, 255, decode);
				base = 2 * src[0];
				dst[0] = (byte)(parity + ((coeff[0][2] + coeff[0][1] + coeff[0][0] + base) >> 1));
				dst[dstBpp] = (byte)((coeff[0][0] + base - (coeff[0][2] + coeff[0][1])) >> 1);
				dst[stride] = (byte)((coeff[0][1] - coeff[0][2] + base - coeff[0][0]) >> 1);
				dst[stride + dstBpp] = (byte)((base - coeff[0][0] - (coeff[0][1] - coeff[0][2])) >> 1);
				if (decode->channels >= 3)
				{
					parity = decode->value & 1;
					Wavelet_ConsumeBits(1, decode);
					coeff[1][0] = coeff[0][0] + Wavelet_DecodeValue(waveletDecodeRedGreen, 10, 510, decode);
					coeff[1][1] = coeff[0][1] + Wavelet_DecodeValue(waveletDecodeRedGreen, 10, 510, decode);
					coeff[1][2] = coeff[0][2] + Wavelet_DecodeValue(waveletDecodeRedGreen, 10, 510, decode);
					base = 2 * src[1];
					dst[1] = (byte)(parity + ((coeff[1][2] + coeff[1][1] + coeff[1][0] + base) >> 1));
					dst[dstBpp + 1] = (byte)((coeff[1][0] + base - (coeff[1][2] + coeff[1][1])) >> 1);
					dst[stride + 1] = (byte)((coeff[1][1] - coeff[1][2] + base - coeff[1][0]) >> 1);
					dst[stride + dstBpp + 1] = (byte)((base - coeff[1][0] - (coeff[1][1] - coeff[1][2])) >> 1);
					parity = decode->value & 1;
					Wavelet_ConsumeBits(1, decode);
					coeff[2][0] = coeff[0][0] + Wavelet_DecodeValue(waveletDecodeRedGreen, 10, 510, decode);
					coeff[2][1] = coeff[0][1] + Wavelet_DecodeValue(waveletDecodeRedGreen, 10, 510, decode);
					coeff[2][2] = coeff[0][2] + Wavelet_DecodeValue(waveletDecodeRedGreen, 10, 510, decode);
					base = 2 * src[2];
					dst[2] = (byte)(parity + ((coeff[2][2] + coeff[2][1] + coeff[2][0] + base) >> 1));
					dst[dstBpp + 2] = (byte)((coeff[2][0] + base - (coeff[2][2] + coeff[2][1])) >> 1);
					dst[stride + 2] = (byte)((coeff[2][1] - coeff[2][2] + base - coeff[2][0]) >> 1);
					dst[stride + dstBpp + 2] = (byte)((base - coeff[2][0] - (coeff[2][1] - coeff[2][2])) >> 1);
				}
			}
			if (decode->channels != 3)
			{
				parity = decode->value & 1;
				Wavelet_ConsumeBits(1, decode);
				coeff[3][0] = Wavelet_DecodeValue(waveletDecodeAlpha, 9, 255, decode);
				coeff[3][1] = Wavelet_DecodeValue(waveletDecodeAlpha, 9, 255, decode);
				coeff[3][2] = Wavelet_DecodeValue(waveletDecodeAlpha, 9, 255, decode);
				base = 2 * src[alpha0];
				dst[alpha0] = (byte)(parity + ((coeff[3][2] + coeff[3][1] + coeff[3][0] + base) >> 1));
				dst[alpha1] = (byte)((coeff[3][0] + base - (coeff[3][2] + coeff[3][1])) >> 1);
				dst[stride + alpha0] = (byte)((coeff[3][1] - coeff[3][2] + base - coeff[3][0]) >> 1);
				dst[stride + alpha1] = (byte)((base - coeff[3][0] - (coeff[3][1] - coeff[3][2])) >> 1);
			}
			else if (decode->bpp != decode->channels)
			{
				dst[alpha0] = 255;
				dst[alpha1] = 255;
				dst[stride + alpha0] = 255;
				dst[stride + alpha1] = 255;
			}
			src += dstBpp;
			dst += dstStep;
		}
		dst += stride;
	}
}

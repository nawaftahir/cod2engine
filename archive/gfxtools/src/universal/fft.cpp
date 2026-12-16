#define NO_HEADER_STATIC
#include "../qcommon/qcommon.h"
#include "assertive.h"

// Water FFT over 4..256 complex samples.

struct complex_s
{
	float real;
	float imag;
};


void FFT_Init(int *fftBitswap, complex_s *fftTrigTable)
{
	int fftIndex;
	int bit;

	assert( fftBitswap );
	assert( fftTrigTable );
	for (fftIndex = 0; fftIndex < 256; fftIndex++)
	{
		fftBitswap[fftIndex] = 0;
		for (bit = 0; bit < 8; bit++)
		{
			if (fftIndex & (1 << bit))
				fftBitswap[fftIndex] |= 0x80 >> bit;
		}
		FastSinCos(fftIndex * 0.024543693f, &fftTrigTable[fftIndex].imag, &fftTrigTable[fftIndex].real);
	}
}

void FFT(complex_s *data, unsigned long log2_count, unsigned long stride, int *bitSwap, complex_s *trigTable)
{
	int i;
	int count;
	int bitshave;
	int m;
	int mmax;
	int iStep;

	count = 1 << log2_count;
	bitshave = 8 - log2_count;
	for (i = 0; i < count; i++)
	{
		int j = bitSwap[i] >> bitshave;
		if (j < i)
		{
			complex_s *a = &data[i * stride];
			complex_s *b = &data[j * stride];
			complex_s temp = *a;
			*a = *b;
			*b = temp;
		}
	}

	// first two passes fused into radix-4 butterflies (x87 asm on PC)
	__asm
	{
		mov eax, stride
		mov edi, data
		mov ecx, count
		lea eax, [eax*8]
		shr ecx, 2
		lea esi, [edi+eax]
radix4:
		fld dword ptr [edi+4]
		fld dword ptr [edi+eax*2]
		fld dword ptr [edi+eax*2+4]
		fld dword ptr [edi]
		fld dword ptr [edi]
		fld dword ptr [edi+eax*2]
		fxch st(1)
		fadd dword ptr [esi]
		fxch st(1)
		fadd dword ptr [esi+eax*2]
		fld st(1)
		fld st(1)
		faddp st(1), st
		fxch st(2)
		fsubrp st(1), st
		fxch st(1)
		fstp dword ptr [edi]
		fstp dword ptr [edi+eax*2]
		fld dword ptr [edi+4]
		fld dword ptr [edi+eax*2+4]
		fxch st(1)
		fadd dword ptr [esi+4]
		fxch st(1)
		fadd dword ptr [esi+eax*2+4]
		fld st(1)
		fld st(1)
		faddp st(1), st
		fxch st(2)
		fsubrp st(1), st
		fxch st(1)
		fstp dword ptr [edi+4]
		fstp dword ptr [edi+eax*2+4]
		fsubr dword ptr [esi]
		fxch st(1)
		fsubr dword ptr [esi+eax*2+4]
		fld st(1)
		fld st(1)
		fsubp st(1), st
		fxch st(2)
		faddp st(1), st
		fxch st(1)
		fstp dword ptr [esi]
		fxch st(1)
		fsubr dword ptr [esi+eax*2]
		fxch st(1)
		fstp dword ptr [esi+eax*2]
		fxch st(1)
		fsubr dword ptr [esi+4]
		fld st(1)
		fld st(1)
		faddp st(1), st
		fxch st(2)
		fsubp st(1), st
		fxch st(1)
		fstp dword ptr [esi+4]
		fstp dword ptr [esi+eax*2+4]
		dec ecx
		lea edi, [edi+eax*4]
		lea esi, [esi+eax*4]
		jnz radix4
	}

	for (mmax = 4, bitshave = 5; mmax < count; mmax = iStep, bitshave--)
	{
		iStep = mmax * 2;
		for (m = 0; m < mmax; m++)
		{
			complex_s w = trigTable[m << bitshave];
			float wr = w.real;
			float wi = w.imag;
			for (unsigned long k = m * stride; k < count * stride; k += iStep * stride)
			{
				complex_s *b = &data[k + mmax * stride];
				float tempr = wr * b->real - wi * b->imag;
				float tempi = wi * b->real + wr * b->imag;
				b->real = data[k].real - tempr;
				b->imag = data[k].imag - tempi;
				data[k].real += tempr;
				data[k].imag += tempi;
			}
		}
	}
}

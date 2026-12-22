#include "stdafx.h"
#include "EffectsEdShared.h"

// last screenshot DIB, kept for the clipboard
static unsigned int s_dibSize = 0; int clipboard_unreferenced0 = 0; // unreferenced; its name is not known
static void *s_dib = 0; int clipboard_unreferenced1 = 0; // unreferenced; its name is not known

int ClipBoard_SendDIB(const void *data, unsigned int size)
{
	HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE | GMEM_DDESHARE, size);
	if (hMem)
	{
		void *dest = GlobalLock(hMem);
		memcpy(dest, data, size);
		GlobalUnlock(dest);
		if (OpenClipboard(AppVars.hWnd))
		{
			EmptyClipboard();
			if (!SetClipboardData(CF_DIB, hMem))
			{
				CloseClipboard();
				ErrorBox("ClipBoard_SendDIB(): Dammit, some sort of problem writing to the clipboard...");
				return 0;
			}
			CloseClipboard();
			return 1;
		}
	}
	ErrorBox(va("ClipBoard_SendDIB(): Dammit, I can't allocate %d bytes for some strange reason (reboot, then try again, else tell me - Ste)", size));
	return 0;
}

int Clipboard_SendString(const char *text)
{
	HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE | GMEM_DDESHARE, strlen(text) + 1);
	if (hMem)
	{
		void *dest = GlobalLock(hMem);
		memcpy(dest, text, strlen(text) + 1);
		GlobalUnlock(dest);
		if (OpenClipboard(AppVars.hWnd))
		{
			EmptyClipboard();
			if (!SetClipboardData(CF_TEXT, hMem))
			{
				CloseClipboard();
				ErrorBox("Clipboard_SendString(): Dammit, some sort of problem writing to the clipboard...");
				return 0;
			}
			CloseClipboard();
			return 1;
		}
	}
	ErrorBox(va("Clipboard_SendString(): Dammit, I can't allocate %d bytes for some strange reason (reboot, then try again, else tell me - Ste)", strlen(text) + 1));
	return 0;
}

bool ClipBoard_GetDIB(void **data, unsigned int *size)
{
	if (s_dib)
	{
		*data = s_dib;
		*size = s_dibSize;
		return true;
	}
	return false;
}

bool ScreenShot_Save(const char *filename, const char *ext, int width, int height)
{
	return false;
}

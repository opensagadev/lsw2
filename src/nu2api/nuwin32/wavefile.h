#ifndef WAVEFILE_H
#define WAVEFILE_H

#include <windows.h>
#include <mmsystem.h>

#define WAVEFILE_READ 1
#define WAVEFILE_WRITE 2

/* The wave file reader and writer of the DirectX 9 SDK's samples (dsutil.h), with a way to open a file that is in memory and
 * one to skip into it. */
class CWaveFile {
  public:
    WAVEFORMATEX *m_pwfx;
    HMMIO m_hmmio;
    MMCKINFO m_ck;     /* the chunk being read or written */
    MMCKINFO m_ckRiff; /* the file's own chunk */
    DWORD m_dwSize;    /* the size of the samples */
    MMIOINFO m_mmioinfoOut;
    DWORD m_dwFlags;
    BOOL m_bIsReadingFromMemory;
    BYTE *m_pbData;
    BYTE *m_pbDataCur;
    ULONG m_ulDataSize;
    CHAR *m_pResourceBuffer;

    CWaveFile(void);
    ~CWaveFile(void);

    HRESULT Open(LPSTR strFileName, WAVEFORMATEX *pwfx, DWORD dwFlags);
    HRESULT OpenFromMemory(BYTE *pbData, ULONG ulDataSize, WAVEFORMATEX *pwfx, DWORD dwFlags);
    HRESULT FUN_005afc30(char *buffer, int size);
    HRESULT Close(void);

    HRESULT Read(BYTE *pBuffer, DWORD dwSizeToRead, DWORD *pdwSizeRead);
    HRESULT Write(UINT nSizeToWrite, BYTE *pbData, UINT *pnSizeWrote);

    DWORD GetSize(void);
    HRESULT ResetFile(void);
    WAVEFORMATEX *GetFormat(void);
    HRESULT FUN_005b0430(float seconds);

  private:
    HRESULT ReadMMIO(void);
    HRESULT WriteMMIO(WAVEFORMATEX *pwfxDest);
};

#endif

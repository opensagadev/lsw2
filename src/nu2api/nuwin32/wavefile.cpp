/* CWaveFile is the DirectX 9 SDK's (dsutil.cpp); the functions before it load a wave into a DirectSound buffer. */
#include "nu2api/nu3d/nulightparam.h"
#include "nu2api/nuwin32/wavefile.h"
#include <dsound.h>

static void FUN_005b04f0(const char *format, ...);

CWaveFile *g_unk036f4488;

/* Opens a wave file; gives its format and size. */
void FUN_005af580(char *name, WAVEFORMATEX **format, DWORD *size) {
    if (g_unk036f4488 == NULL) {
        g_unk036f4488 = new CWaveFile;
    }
    g_unk036f4488->Open(name, NULL, WAVEFILE_READ);
    g_unk036f4488->ResetFile();
    if (format != NULL) {
        *format = g_unk036f4488->GetFormat();
    }
    if (size != NULL) {
        *size = g_unk036f4488->GetSize();
    }
}

/* The same for one in memory. */
void FUN_005af650(char *name, WAVEFORMATEX **format, DWORD *size, char *buffer, int buffer_size) {
    if (g_unk036f4488 == NULL) {
        g_unk036f4488 = new CWaveFile;
    }
    g_unk036f4488->FUN_005afc30(buffer, buffer_size);
    g_unk036f4488->ResetFile();
    if (format != NULL) {
        *format = g_unk036f4488->GetFormat();
    }
    if (size != NULL) {
        *size = g_unk036f4488->GetSize();
    }
}

/* Reads the open wave into a sound buffer. */
void FUN_005af720(IDirectSoundBuffer *buffer) {
    void *data;
    DWORD dwRead;
    DWORD bytes;
    DWORD dwSize;

    dwSize = g_unk036f4488->GetSize();
    data = NULL;
    bytes = 0;
    dwRead = 0;
    if (buffer->Lock(0, dwSize, &data, &bytes, NULL, NULL, 0) >= 0) {
        g_unk036f4488->ResetFile();
        g_unk036f4488->Read((BYTE *)data, bytes, &dwRead);
        buffer->Unlock(data, bytes, NULL, 0);
    }
}

void FUN_005af7b0(void) {
    if (g_unk036f4488 != NULL) {
        g_unk036f4488->Close();
    }
}

CWaveFile::CWaveFile(void) {
    m_pwfx = NULL;
    m_hmmio = NULL;
    m_pResourceBuffer = NULL;
    m_dwSize = 0;
    m_bIsReadingFromMemory = FALSE;
}

CWaveFile::~CWaveFile(void) {
    Close();
    if (!m_bIsReadingFromMemory && m_pwfx != NULL) {
        delete m_pwfx;
        m_pwfx = NULL;
    }
}

/* Opens a file to read, or to write in the given format. */
HRESULT CWaveFile::Open(LPSTR strFileName, WAVEFORMATEX *pwfx, DWORD dwFlags) {
    HRESULT hr;

    m_dwFlags = dwFlags;
    m_bIsReadingFromMemory = FALSE;
    if (m_dwFlags == WAVEFILE_READ) {
        if (strFileName == NULL) {
            return E_INVALIDARG;
        }
        if (m_pwfx != NULL) {
            delete m_pwfx;
            m_pwfx = NULL;
        }
        m_hmmio = mmioOpen(strFileName, NULL, MMIO_ALLOCBUF | MMIO_READ);
        if (FAILED(hr = ReadMMIO())) {
            mmioClose(m_hmmio, 0);
            return hr;
        }
        if (FAILED(hr = ResetFile())) {
            return hr;
        }
        m_dwSize = m_ck.cksize;
    } else {
        m_hmmio = mmioOpen(strFileName, NULL, MMIO_ALLOCBUF | MMIO_READWRITE | MMIO_CREATE);
        if (m_hmmio == NULL) {
            return E_FAIL;
        }
        if (FAILED(hr = WriteMMIO(pwfx))) {
            mmioClose(m_hmmio, 0);
            return hr;
        }
        if (FAILED(hr = ResetFile())) {
            return hr;
        }
    }
    return hr;
}

/* Reads samples of a known format from memory. */
HRESULT CWaveFile::OpenFromMemory(BYTE *pbData, ULONG ulDataSize, WAVEFORMATEX *pwfx, DWORD dwFlags) {
    m_pwfx = pwfx;
    m_ulDataSize = ulDataSize;
    m_pbData = pbData;
    m_pbDataCur = m_pbData;
    m_bIsReadingFromMemory = TRUE;
    if (dwFlags != WAVEFILE_READ) {
        return E_NOTIMPL;
    }
    return S_OK;
}

/* Reads the file's header into m_pwfx. */
HRESULT CWaveFile::ReadMMIO(void) {
    MMCKINFO ckIn;
    PCMWAVEFORMAT pcmWaveFormat;

    m_pwfx = NULL;
    if (0 != mmioDescend(m_hmmio, &m_ckRiff, NULL, 0)) {
        return E_FAIL;
    }
    if (m_ckRiff.ckid != FOURCC_RIFF || m_ckRiff.fccType != mmioFOURCC('W', 'A', 'V', 'E')) {
        return E_FAIL;
    }
    ckIn.ckid = mmioFOURCC('f', 'm', 't', ' ');
    if (0 != mmioDescend(m_hmmio, &ckIn, &m_ckRiff, MMIO_FINDCHUNK)) {
        return E_FAIL;
    }
    if (ckIn.cksize < (LONG)sizeof(PCMWAVEFORMAT)) {
        return E_FAIL;
    }
    if (mmioRead(m_hmmio, (HPSTR)&pcmWaveFormat, sizeof(pcmWaveFormat)) != sizeof(pcmWaveFormat)) {
        return E_FAIL;
    }
    if (pcmWaveFormat.wf.wFormatTag == WAVE_FORMAT_PCM) {
        m_pwfx = (WAVEFORMATEX *)new CHAR[sizeof(WAVEFORMATEX)];
        if (NULL == m_pwfx) {
            return E_FAIL;
        }
        memcpy(m_pwfx, &pcmWaveFormat, sizeof(pcmWaveFormat));
        m_pwfx->cbSize = 0;
    } else {
        /* The size of the format's extra bytes comes next. */
        WORD cbExtraBytes = 0L;

        if (mmioRead(m_hmmio, (CHAR *)&cbExtraBytes, sizeof(WORD)) != sizeof(WORD)) {
            return E_FAIL;
        }
        m_pwfx = (WAVEFORMATEX *)new CHAR[sizeof(WAVEFORMATEX) + cbExtraBytes];
        if (NULL == m_pwfx) {
            return E_FAIL;
        }
        memcpy(m_pwfx, &pcmWaveFormat, sizeof(pcmWaveFormat));
        m_pwfx->cbSize = cbExtraBytes;
        if (mmioRead(m_hmmio, (CHAR *)(((BYTE *)&(m_pwfx->cbSize)) + sizeof(WORD)), cbExtraBytes) != cbExtraBytes) {
            if (m_pwfx != NULL) {
                delete m_pwfx;
                m_pwfx = NULL;
            }
            return E_FAIL;
        }
    }
    if (0 != mmioAscend(m_hmmio, &ckIn, 0)) {
        if (m_pwfx != NULL) {
            delete m_pwfx;
            m_pwfx = NULL;
        }
        return E_FAIL;
    }
    return S_OK;
}

/* Opens a wave file that is in memory. */
HRESULT CWaveFile::FUN_005afc30(char *buffer, int size) {
    MMIOINFO info;
    HRESULT hr;

    m_dwFlags = WAVEFILE_READ;
    m_bIsReadingFromMemory = FALSE;
    if (m_pwfx != NULL) {
        delete m_pwfx;
        m_pwfx = NULL;
    }
    memset(&info, 0, sizeof(info));
    info.fccIOProc = FOURCC_MEM;
    info.pchBuffer = buffer;
    info.cchBuffer = size;
    m_hmmio = mmioOpen(NULL, &info, MMIO_ALLOCBUF | MMIO_READ);
    if (FAILED(hr = ReadMMIO())) {
        mmioClose(m_hmmio, 0);
        return hr;
    }
    if (FAILED(hr = ResetFile())) {
        return hr;
    }
    m_dwSize = m_ck.cksize;
    return hr;
}

DWORD CWaveFile::GetSize(void) {
    return m_dwSize;
}

/* Goes back to the first sample; when writing, starts the chunk of samples. */
HRESULT CWaveFile::ResetFile(void) {
    if (m_bIsReadingFromMemory) {
        m_pbDataCur = m_pbData;
    } else {
        if (m_hmmio == NULL) {
            return CO_E_NOTINITIALIZED;
        }
        if (m_dwFlags == WAVEFILE_READ) {
            if (-1 == mmioSeek(m_hmmio, m_ckRiff.dwDataOffset + sizeof(FOURCC), SEEK_SET)) {
                return E_FAIL;
            }
            m_ck.ckid = mmioFOURCC('d', 'a', 't', 'a');
            if (0 != mmioDescend(m_hmmio, &m_ck, &m_ckRiff, MMIO_FINDCHUNK)) {
                return E_FAIL;
            }
        } else {
            m_ck.ckid = mmioFOURCC('d', 'a', 't', 'a');
            m_ck.cksize = 0;
            if (0 != mmioCreateChunk(m_hmmio, &m_ck, 0)) {
                return E_FAIL;
            }
            if (0 != mmioGetInfo(m_hmmio, &m_mmioinfoOut, 0)) {
                return E_FAIL;
            }
        }
    }
    return S_OK;
}

HRESULT CWaveFile::Read(BYTE *pBuffer, DWORD dwSizeToRead, DWORD *pdwSizeRead) {
    if (m_bIsReadingFromMemory) {
        if (m_pbDataCur == NULL) {
            return CO_E_NOTINITIALIZED;
        }
        if (pdwSizeRead != NULL) {
            *pdwSizeRead = 0;
        }
        if ((BYTE *)(m_pbDataCur + dwSizeToRead) > (BYTE *)(m_pbData + m_ulDataSize)) {
            dwSizeToRead = m_ulDataSize - (DWORD)(m_pbDataCur - m_pbData);
        }
        memcpy(pBuffer, m_pbDataCur, dwSizeToRead);
        if (pdwSizeRead != NULL) {
            *pdwSizeRead = dwSizeToRead;
        }
        return S_OK;
    } else {
        MMIOINFO mmioinfoIn;

        if (m_hmmio == NULL) {
            return CO_E_NOTINITIALIZED;
        }
        if (pBuffer == NULL || pdwSizeRead == NULL) {
            return E_INVALIDARG;
        }
        if (pdwSizeRead != NULL) {
            *pdwSizeRead = 0;
        }
        if (0 != mmioGetInfo(m_hmmio, &mmioinfoIn, 0)) {
            return E_FAIL;
        }
        UINT cbDataIn = dwSizeToRead;
        if (cbDataIn > m_ck.cksize) {
            cbDataIn = m_ck.cksize;
        }
        m_ck.cksize -= cbDataIn;
        for (DWORD cT = 0; cT < cbDataIn; cT++) {
            if (mmioinfoIn.pchNext == mmioinfoIn.pchEndRead) {
                if (0 != mmioAdvance(m_hmmio, &mmioinfoIn, MMIO_READ)) {
                    return E_FAIL;
                }
                if (mmioinfoIn.pchNext == mmioinfoIn.pchEndRead) {
                    return E_FAIL;
                }
            }
            *((BYTE *)pBuffer + cT) = *((BYTE *)mmioinfoIn.pchNext);
            mmioinfoIn.pchNext++;
        }
        if (0 != mmioSetInfo(m_hmmio, &mmioinfoIn, 0)) {
            return E_FAIL;
        }
        if (pdwSizeRead != NULL) {
            *pdwSizeRead = cbDataIn;
        }
        return S_OK;
    }
}

/* Closes the file; when writing, writes the sizes first. */
HRESULT CWaveFile::Close(void) {
    if (m_dwFlags == WAVEFILE_READ) {
        mmioClose(m_hmmio, 0);
        m_hmmio = NULL;
        if (m_pResourceBuffer != NULL) {
            delete m_pResourceBuffer;
            m_pResourceBuffer = NULL;
        }
    } else {
        m_mmioinfoOut.dwFlags |= MMIO_DIRTY;
        if (m_hmmio == NULL) {
            return CO_E_NOTINITIALIZED;
        }
        if (0 != mmioSetInfo(m_hmmio, &m_mmioinfoOut, 0)) {
            return E_FAIL;
        }
        if (0 != mmioAscend(m_hmmio, &m_ck, 0)) {
            return E_FAIL;
        }
        if (0 != mmioAscend(m_hmmio, &m_ckRiff, 0)) {
            return E_FAIL;
        }
        mmioSeek(m_hmmio, 0, SEEK_SET);
        if (0 != (INT)mmioDescend(m_hmmio, &m_ckRiff, NULL, 0)) {
            return E_FAIL;
        }
        m_ck.ckid = mmioFOURCC('f', 'a', 'c', 't');
        if (0 == mmioDescend(m_hmmio, &m_ck, &m_ckRiff, MMIO_FINDCHUNK)) {
            DWORD dwSamples = 0;

            mmioWrite(m_hmmio, (HPSTR)&dwSamples, sizeof(DWORD));
            mmioAscend(m_hmmio, &m_ck, 0);
        }
        if (0 != mmioAscend(m_hmmio, &m_ckRiff, 0)) {
            return E_FAIL;
        }
        mmioClose(m_hmmio, 0);
        m_hmmio = NULL;
    }
    return S_OK;
}

/* Writes the header of a new file. */
HRESULT CWaveFile::WriteMMIO(WAVEFORMATEX *pwfxDest) {
    DWORD dwFactChunk;
    MMCKINFO ckOut1;

    dwFactChunk = (DWORD)-1;
    m_ckRiff.fccType = mmioFOURCC('W', 'A', 'V', 'E');
    m_ckRiff.cksize = 0;
    if (0 != mmioCreateChunk(m_hmmio, &m_ckRiff, MMIO_CREATERIFF)) {
        return E_FAIL;
    }
    m_ck.ckid = mmioFOURCC('f', 'm', 't', ' ');
    m_ck.cksize = sizeof(PCMWAVEFORMAT);
    if (0 != mmioCreateChunk(m_hmmio, &m_ck, 0)) {
        return E_FAIL;
    }
    if (pwfxDest->wFormatTag == WAVE_FORMAT_PCM) {
        if (mmioWrite(m_hmmio, (HPSTR)pwfxDest, sizeof(PCMWAVEFORMAT)) != sizeof(PCMWAVEFORMAT)) {
            return E_FAIL;
        }
    } else {
        if ((UINT)mmioWrite(m_hmmio, (HPSTR)pwfxDest, sizeof(*pwfxDest) + pwfxDest->cbSize) != (sizeof(*pwfxDest) + pwfxDest->cbSize)) {
            return E_FAIL;
        }
    }
    if (0 != mmioAscend(m_hmmio, &m_ck, 0)) {
        return E_FAIL;
    }
    ckOut1.ckid = mmioFOURCC('f', 'a', 'c', 't');
    ckOut1.cksize = 0;
    if (0 != mmioCreateChunk(m_hmmio, &ckOut1, 0)) {
        return E_FAIL;
    }
    if (mmioWrite(m_hmmio, (HPSTR)&dwFactChunk, sizeof(dwFactChunk)) != sizeof(dwFactChunk)) {
        return E_FAIL;
    }
    if (0 != mmioAscend(m_hmmio, &ckOut1, 0)) {
        return E_FAIL;
    }
    return S_OK;
}

HRESULT CWaveFile::Write(UINT nSizeToWrite, BYTE *pbSrcData, UINT *pnSizeWrote) {
    UINT cT;

    if (m_bIsReadingFromMemory) {
        return E_NOTIMPL;
    }
    if (m_hmmio == NULL) {
        return CO_E_NOTINITIALIZED;
    }
    if (pnSizeWrote == NULL || pbSrcData == NULL) {
        return E_INVALIDARG;
    }
    *pnSizeWrote = 0;
    for (cT = 0; cT < nSizeToWrite; cT++) {
        if (m_mmioinfoOut.pchNext == m_mmioinfoOut.pchEndWrite) {
            m_mmioinfoOut.dwFlags |= MMIO_DIRTY;
            if (0 != mmioAdvance(m_hmmio, &m_mmioinfoOut, MMIO_WRITE)) {
                return E_FAIL;
            }
        }
        *((BYTE *)m_mmioinfoOut.pchNext) = *((BYTE *)pbSrcData + cT);
        (BYTE *)m_mmioinfoOut.pchNext++;
        (*pnSizeWrote)++;
    }
    return S_OK;
}

/* Skips the samples of that many seconds. */
HRESULT CWaveFile::FUN_005b0430(float seconds) {
    int pos;
    MMIOINFO mmioinfo;
    int rest;
    float start;

    if (m_bIsReadingFromMemory) {
        return S_OK;
    }
    FUN_005b04f0("Starting Offset thing");
    start = m_pwfx->nAvgBytesPerSec * seconds;
    pos = (int)start;
    if (m_hmmio == NULL) {
        return CO_E_NOTINITIALIZED;
    }
    if (0 != mmioGetInfo(m_hmmio, &mmioinfo, 0)) {
        return E_FAIL;
    }
    rest = m_ck.cksize - pos;
    mmioinfo.pchNext += pos;
    if (0 != mmioSetInfo(m_hmmio, &mmioinfo, 0)) {
        return E_FAIL;
    }
    return S_OK;
}

/* Printed a message in a debug build. */
static void FUN_005b04f0(const char *format, ...) {
}

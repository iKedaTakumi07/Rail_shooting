#pragma comment(lib, "mfplat.lib")
#pragma comment(lib, "mfuuid.lib")
#pragma comment(lib, "Mfreadwrite.lib")

#include <Windows.h>
#include <mfapi.h>
#include <mferror.h>
#include <mfidl.h>
#include <mfobjects.h>
#include <mfreadwrite.h>

#include <cassert>
#include <wrl.h>

#include "../base/StringUtility.h"
#include "Sound.h"

namespace MyEngine {
bool Sound::SoundLoadFile(const std::string& filename)
{
    // 既存データを解放してから新規読み込みを開始
    Unload();

    std::wstring filePathW = StringUtility::ConvertString(filename);

    // ソースリーダーを作成してファイルを開く
    Microsoft::WRL::ComPtr<IMFSourceReader> pReader;
    HRESULT result = MFCreateSourceReaderFromURL(filePathW.c_str(), nullptr, &pReader);
    if (FAILED(result)) {
        return false;
    }

    // 出力メディアタイプを非圧縮PCMに設定
    Microsoft::WRL::ComPtr<IMFMediaType> pPCMType;
    result = MFCreateMediaType(&pPCMType);
    if (FAILED(result)) {
        return false;
    }

    pPCMType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio);
    pPCMType->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM);
    result = pReader->SetCurrentMediaType(static_cast<DWORD>(MF_SOURCE_READER_FIRST_AUDIO_STREAM), nullptr, pPCMType.Get());
    if (FAILED(result)) {
        return false;
    }

    // 設定された出力メディアタイプを取得
    Microsoft::WRL::ComPtr<IMFMediaType> pOutType;
    result = pReader->GetCurrentMediaType(static_cast<DWORD>(MF_SOURCE_READER_FIRST_AUDIO_STREAM), &pOutType);
    if (FAILED(result)) {
        return false;
    }

    // メディアタイプからWAVEFORMATEX構造体を生成してコピー
    WAVEFORMATEX* waveFormat = nullptr;
    result = MFCreateWaveFormatExFromMFMediaType(pOutType.Get(), &waveFormat, nullptr);
    if (FAILED(result)) {
        return false;
    }

    soundData_.wfex = *waveFormat;
    CoTaskMemFree(waveFormat);

    // ストリーム終端までサンプルを読み込み、PCMバッファへ追記
    while (true) {
        Microsoft::WRL::ComPtr<IMFSample> pSample;
        DWORD streamIndex = 0;
        DWORD flags = 0;
        LONGLONG llTimeStamp = 0;

        result = pReader->ReadSample(static_cast<DWORD>(MF_SOURCE_READER_FIRST_AUDIO_STREAM), 0, &streamIndex, &flags, &llTimeStamp, &pSample);
        if (FAILED(result)) {
            Unload();
            return false;
        }

        if (flags & MF_SOURCE_READERF_ENDOFSTREAM) {
            break;
        }

        if (pSample) {
            // サンプルを連続バッファへ変換してデータをコピー
            Microsoft::WRL::ComPtr<IMFMediaBuffer> pBuffer;
            result = pSample->ConvertToContiguousBuffer(&pBuffer);
            if (FAILED(result)) {
                continue;
            }

            BYTE* pData = nullptr;
            DWORD maxLength = 0;
            DWORD currentLength = 0;
            result = pBuffer->Lock(&pData, &maxLength, &currentLength);
            if (SUCCEEDED(result)) {
                soundData_.buffer.insert(soundData_.buffer.end(), pData, pData + currentLength);
                pBuffer->Unlock();
            }
        }
    }

    return true;
}

void Sound::Unload()
{
    // バッファとフォーマット情報をクリア
    soundData_.buffer.clear();
    soundData_.wfex = { };
}
}
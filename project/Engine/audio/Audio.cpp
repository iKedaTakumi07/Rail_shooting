#pragma comment(lib, "mfplat.lib")

#include "Audio.h"
#include "Sound.h"
#include <algorithm>
#include <cassert>
#include <mfapi.h>

namespace MyEngine {
void VoiceCallback::OnBufferEnd(void* pBufferContext)
{
    // 再生終了したソースボイスをAudio側へ破棄予約
    if (pBufferContext) {
        auto* voice = static_cast<IXAudio2SourceVoice*>(pBufferContext);
        audio_->MarkVoiceForDeletion(voice);
    }
}

Audio::Audio()
    : voiceCallback_(this)
{
}

Audio* Audio::GetInstance()
{
    static Audio instance;
    return &instance;
}

bool Audio::Initialize()
{
    // Media Foundationを初期化
    HRESULT result = MFStartup(MF_VERSION, MFSTARTUP_NOSOCKET);
    assert(SUCCEEDED(result));

    // XAudio2エンジンを作成
    HRESULT hr = XAudio2Create(&xAudio2_, 0);
    if (FAILED(hr)) {
        return false;
    }

    // マスターボイスを作成
    hr = xAudio2_->CreateMasteringVoice(&masterVoice_);
    return SUCCEEDED(hr);
}

void Audio::Finalize()
{
    std::lock_guard<std::mutex> lock(voiceMutex_);

    // 再生中の全ソースボイスを停止・破棄
    for (auto* voice : activeVoices_) {
        if (voice) {
            voice->Stop(0);
            voice->DestroyVoice();
        }
    }
    activeVoices_.clear();
    finishedVoices_.clear();

    // マスターボイスとXAudio2エンジンを解放
    if (masterVoice_) {
        masterVoice_->DestroyVoice();
        masterVoice_ = nullptr;
    }
    xAudio2_.Reset();

    // Media Foundationを終了
    MFShutdown();
}

void Audio::Update()
{
    // ロック範囲を最小限にして破棄対象リストを取り出す
    std::vector<IXAudio2SourceVoice*> toDelete;
    {
        std::lock_guard<std::mutex> lock(voiceMutex_);
        toDelete.swap(finishedVoices_);
    }

    // 再生終了したソースボイスを停止・フラッシュ・破棄
    for (auto* voice : toDelete) {
        if (voice) {
            voice->Stop(0);
            voice->FlushSourceBuffers();
            voice->DestroyVoice();
            activeVoices_.erase(voice);
        }
    }
}

bool Audio::Play(const Sound& sound, float volume, bool isLoop)
{
    // サウンドデータが未読み込みの場合は安全に中断
    const auto& soundData = sound.GetSoundData();
    if (soundData.buffer.empty()) {
        return false;
    }

    // コールバック付きのソースボイスを生成
    IXAudio2SourceVoice* sourceVoice = nullptr;
    HRESULT hr = xAudio2_->CreateSourceVoice(
        &sourceVoice,
        &soundData.wfex,
        0,
        XAUDIO2_DEFAULT_FREQ_RATIO,
        &voiceCallback_);
    if (FAILED(hr)) {
        return false;
    }

    // 再生用バッファ情報を設定して送信
    XAUDIO2_BUFFER buffer { };
    buffer.pAudioData = soundData.buffer.data();
    buffer.AudioBytes = static_cast<UINT32>(soundData.buffer.size());
    buffer.Flags = XAUDIO2_END_OF_STREAM;
    buffer.LoopCount = isLoop ? XAUDIO2_LOOP_INFINITE : 0;
    buffer.pContext = sourceVoice;

    hr = sourceVoice->SubmitSourceBuffer(&buffer);
    if (FAILED(hr)) {
        sourceVoice->DestroyVoice();
        return false;
    }

    // 音量を0.0〜1.0の範囲にクランプして設定
    sourceVoice->SetVolume(std::clamp(volume, 0.0f, 1.0f));

    // 再生を開始
    hr = sourceVoice->Start();
    if (FAILED(hr)) {
        sourceVoice->DestroyVoice();
        return false;
    }

    // アクティブボイス一覧へスレッドセーフに登録
    {
        std::lock_guard<std::mutex> lock(voiceMutex_);
        activeVoices_.insert(sourceVoice);
    }

    return true;
}

void Audio::MarkVoiceForDeletion(IXAudio2SourceVoice* voice)
{
    // 再生終了ボイスを破棄予約リストへスレッドセーフに追加
    std::lock_guard<std::mutex> lock(voiceMutex_);
    finishedVoices_.push_back(voice);
}
}
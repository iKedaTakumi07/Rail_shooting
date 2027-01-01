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
        for (auto it = toDelete.begin(); it != toDelete.end();) {
            if (*it && activeVoices_.erase(*it) > 0) {
                ++it;
            } else {
                it = toDelete.erase(it); // 既に手動停止済み
            }
        }
    }

    // 再生終了したソースボイスを停止・フラッシュ・破棄
    for (auto* voice : toDelete) {
        voice->Stop(0);
        voice->FlushSourceBuffers();
        voice->DestroyVoice();
    }
}

IXAudio2SourceVoice* Audio::Play(const Sound& sound, float volume, bool isLoop)
{
    const auto& soundData = sound.GetSoundData();
    if (soundData.buffer.empty()) {
        return nullptr;
    }

    IXAudio2SourceVoice* sourceVoice = nullptr;
    HRESULT hr = xAudio2_->CreateSourceVoice(
        &sourceVoice,
        &soundData.wfex,
        0,
        XAUDIO2_DEFAULT_FREQ_RATIO,
        &voiceCallback_);
    if (FAILED(hr)) {
        return nullptr;
    }

    XAUDIO2_BUFFER buffer { };
    buffer.pAudioData = soundData.buffer.data();
    buffer.AudioBytes = static_cast<UINT32>(soundData.buffer.size());
    buffer.Flags = XAUDIO2_END_OF_STREAM;
    buffer.LoopCount = isLoop ? XAUDIO2_LOOP_INFINITE : 0;
    buffer.pContext = sourceVoice;

    hr = sourceVoice->SubmitSourceBuffer(&buffer);
    if (FAILED(hr)) {
        sourceVoice->DestroyVoice();
        return nullptr;
    }

    sourceVoice->SetVolume(std::clamp(volume, 0.0f, 1.0f));

    hr = sourceVoice->Start();
    if (FAILED(hr)) {
        sourceVoice->DestroyVoice();
        return nullptr;
    }

    {
        std::lock_guard<std::mutex> lock(voiceMutex_);
        activeVoices_.insert(sourceVoice);
    }

    return sourceVoice;
}

void Audio::StopVoice(IXAudio2SourceVoice* voice)
{
    if (!voice) {
        return;
    }
    {
        std::lock_guard<std::mutex> lock(voiceMutex_);
        // activeVoices_ に存在しない場合は既に破棄済みのため何もしない
        if (activeVoices_.erase(voice) == 0) {
            return;
        }
    }
    voice->Stop(0);
    voice->FlushSourceBuffers();
    voice->DestroyVoice();
}

void Audio::StopAll()
{
    std::unordered_set<IXAudio2SourceVoice*> toDelete;
    {
        std::lock_guard<std::mutex> lock(voiceMutex_);
        toDelete.swap(activeVoices_);
        finishedVoices_.clear();
    }
    for (auto* voice : toDelete) {
        if (voice) {
            voice->Stop(0);
            voice->FlushSourceBuffers();
            voice->DestroyVoice();
        }
    }
}

void Audio::MarkVoiceForDeletion(IXAudio2SourceVoice* voice)
{
    // 再生終了ボイスを破棄予約リストへスレッドセーフに追加
    std::lock_guard<std::mutex> lock(voiceMutex_);
    finishedVoices_.push_back(voice);
}
bool Audio::IsVoiceActive(IXAudio2SourceVoice* voice) const
{
    if (!voice) {
        return false;
    }
    std::lock_guard<std::mutex> lock(voiceMutex_);
    return activeVoices_.contains(voice);
}
}
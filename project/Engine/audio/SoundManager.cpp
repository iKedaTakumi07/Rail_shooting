#include "SoundManager.h"
#include <algorithm>

namespace MyEngine {
SoundManager* SoundManager::GetInstance()
{
    static std::unique_ptr<SoundManager> instance = std::make_unique<SoundManager>(ConstructorKey());

    return instance.get();
}

void SoundManager::Finalize()
{
    StopAll();
    entries_.clear(); // 保持中の全 Sound バッファ（PCMデータ）を確実に解放
}

bool SoundManager::Register(const std::string& name, const std::string& filePath, SoundCategory category, bool isLoop, bool allowOverlap)
{
    auto it = entries_.find(name);
    if (it != entries_.end()) {
        return true; // 登録済み
    }

    SoundEntry entry;
    entry.category = category;
    entry.isLoop = isLoop;
    entry.allowOverlap = allowOverlap;
    if (!entry.sound.SoundLoadFile(filePath)) {
        return false;
    }

    entries_.emplace(name, std::move(entry));
    return true;
}

void SoundManager::Play(const std::string& name, float volumeScale)
{
    auto it = entries_.find(name);
    if (it == entries_.end()) {
        return;
    }

    SoundEntry& entry = it->second;

    std::erase_if(entry.activeVoices, [](IXAudio2SourceVoice* voice) {
        return !Audio::GetInstance()->IsVoiceActive(voice);
    });

    // 多重再生しない場合のみボイスを止めてから再生。
    if (!entry.allowOverlap) {
        for (IXAudio2SourceVoice* voice : entry.activeVoices) {
            Audio::GetInstance()->StopVoice(voice);
        }
        entry.activeVoices.clear();
    }
    float baseVolume = (entry.category == SoundCategory::kBGM) ? bgmVolume_ : seVolume_;
    float finalVolume = std::clamp(baseVolume * volumeScale, 0.0f, 1.0f);

    IXAudio2SourceVoice* newVoice = Audio::GetInstance()->Play(entry.sound, finalVolume, entry.isLoop);
    if (newVoice) {
        entry.activeVoices.push_back(newVoice);
    }
}

void SoundManager::Stop(const std::string& name)
{
    auto it = entries_.find(name);
    if (it == entries_.end()) {
        return;
    }
    for (IXAudio2SourceVoice* voice : it->second.activeVoices) {
        Audio::GetInstance()->StopVoice(voice);
    }
    it->second.activeVoices.clear();
}

void SoundManager::StopAll()
{
    Audio::GetInstance()->StopAll();
    for (auto& [name, entry] : entries_) {
        entry.activeVoices.clear();
    }
}

void SoundManager::SetBgmVolume(float volume)
{
    bgmVolume_ = std::clamp(volume, 0.0f, 1.0f);
    auto* audio = Audio::GetInstance();
    for (auto& [name, entry] : entries_) {
        if (entry.category == SoundCategory::kBGM) {
            std::erase_if(entry.activeVoices, [audio](IXAudio2SourceVoice* voice) {
                return !audio->IsVoiceActive(voice);
            });
            for (IXAudio2SourceVoice* voice : entry.activeVoices) {
                voice->SetVolume(bgmVolume_);
            }
        }
    }
}

void SoundManager::SetSeVolume(float volume)
{
    seVolume_ = std::clamp(volume, 0.0f, 1.0f);
}
}

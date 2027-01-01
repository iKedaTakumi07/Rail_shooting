#pragma once
#include "Audio.h"
#include "Sound.h"
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace MyEngine {
enum class SoundCategory {
    kBGM,
    kSE
};
class SoundManager {
public:
    class ConstructorKey {
    private:
        ConstructorKey() = default;
        friend class SoundManager;
    };

    // --- コンストラクタ / シングルトン管理 ---
    /// <summary>
    /// passkeyを受け取るコンストラクタ
    /// </summary>
    explicit SoundManager(ConstructorKey) { }

    SoundManager(const SoundManager&) = delete;
    SoundManager& operator=(const SoundManager&) = delete;

    static SoundManager* GetInstance();

    void Finalize();

    // 名前・ファイルパス・カテゴリ・ループ有無を登録して読み込み
    bool Register(const std::string& name, const std::string& filePath, SoundCategory category, bool isLoop = false, bool allowOverlap = false);

    // 再生（未再生ならそのまま再生、再生中なら停止して一から再生し直し）
    void Play(const std::string& name, float volumeScale = 0.5f);

    // 名前指定で停止
    void Stop(const std::string& name);

    // シーンチェンジ時の一括停止
    void StopAll();

    // カテゴリ別マスター音量設定（0.0f〜1.0f）
    void SetBgmVolume(float volume);
    void SetSeVolume(float volume);
    float GetBgmVolume() const { return bgmVolume_; }
    float GetSeVolume() const { return seVolume_; }

private:
    friend struct std::default_delete<SoundManager>;

    /// <summary>
    /// デストラクタ
    /// </summary>
    ~SoundManager() = default;

private:
    struct SoundEntry {
        Sound sound;
        SoundCategory category = SoundCategory::kSE;
        bool isLoop = false;
        bool allowOverlap = false;
        std::vector<IXAudio2SourceVoice*> activeVoices;
    };

    std::unordered_map<std::string, SoundEntry> entries_;
    float bgmVolume_ = 0.5f;
    float seVolume_ = 0.7f;
};
}
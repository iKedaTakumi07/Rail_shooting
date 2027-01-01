#pragma once
#include "../audio/SoundManager.h"
#include <iostream>
#include <memory>
#include <string>
#include <unordered_set>
#include <vector>

namespace MyEngine {
enum class SceneAssetSoundGroup {
    kCommon, // 全シーン共通
    kTitle, // タイトルシーン固有
    kTutorial, // チュートリアルのみ
    kSelect, // ステージセレクト固有
    kGamePlay, // ゲームプレイ固有
    kResult // リザルト固有
};

struct SoundStatus {
    std::string filePass; // ファイルパス
    std::string soundName; // 再生するときの名前
    bool isLoop; // ループ合否
    bool allowOverlap; // 多重再生合否
    SoundCategory group; // BGM or SE
};

class SoundLoader {
public:
    class ConstructorKey {
    private:
        ConstructorKey() = default;
        friend class SoundLoader;
    };

    // passkeyを受け取るコンストラクタ
    explicit SoundLoader(ConstructorKey) { }

    static SoundLoader* GetInstance();

    SoundLoader(SoundLoader&) = delete;
    SoundLoader& operator=(SoundLoader&) = delete;

    /// <summary>
    /// サウンド読み込み
    /// </summary>
    /// <param name="SceneName">対象のシーン</param>
    void Load(SceneAssetSoundGroup SceneName);

private:
    /// <summary>
    /// 読み込み
    /// </summary>
    /// <param name="group">Loadから渡されたシーン</param>
    /// <returns>読み込んだパス</returns>
    std::vector<SoundStatus> GetTexturePaths(SceneAssetSoundGroup group) const;

private:
    friend struct std::default_delete<SoundLoader>;
    ~SoundLoader() = default;

private:
    static std::unique_ptr<SoundLoader> instance_;
    // 多重読み込み防止
    std::unordered_set<SceneAssetSoundGroup> loadedGroups_;
};
}

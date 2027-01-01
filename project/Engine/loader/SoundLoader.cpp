#include "SoundLoader.h"

#include <memory>
namespace MyEngine {
std::unique_ptr<SoundLoader> SoundLoader::instance_ = nullptr;
SoundLoader* MyEngine::SoundLoader::GetInstance()
{
    if (instance_ == nullptr) {
        instance_ = std::make_unique<SoundLoader>(ConstructorKey());
    }
    return instance_.get();
}
void SoundLoader::Load(SceneAssetSoundGroup SceneName)
{
    if (loadedGroups_.contains(SceneName)) {
        return;
    }

    auto* soundManager = SoundManager::GetInstance();
    const std::vector<SoundStatus> paths = GetTexturePaths(SceneName);

    for (const auto& path : paths) {
        soundManager->Register(path.soundName, path.filePass, path.group, path.isLoop, path.allowOverlap);
    }

    loadedGroups_.insert(SceneName);
}
std::vector<SoundStatus> SoundLoader::GetTexturePaths(SceneAssetSoundGroup group) const
{
    switch (group) {
    case SceneAssetSoundGroup::kCommon:
        // 2シーン以上挟んで使用するもの
        return {
            { "resources/Sound/SE/Enter.wav", "decision", false, true, SoundCategory::kSE },
            { "resources/Sound/SE/CursorMovement.wav", "choice", false, true, SoundCategory::kSE },
            { "resources/Sound/SE/Cancel.wav", "cancel", false, true, SoundCategory::kSE },
        };
    case SceneAssetSoundGroup::kTitle:
        // タイトルシーン限定オーディオ
        return {
            { "resources/Sound/BGM/Title.mp3", "titleBGM", true, false, SoundCategory::kBGM },

        };
    case SceneAssetSoundGroup::kSelect:
        // セレクトシーン限定オーディオ
        return {
            { "resources/Sound/BGM/Select.wav", "selectBGM", true, false, SoundCategory::kBGM },

        };
    case SceneAssetSoundGroup::kGamePlay:
        // ゲームシーン限定オーディオ
        return {
            { "resources/Sound/BGM/Game.wav", "gameBGM", true, false, SoundCategory::kBGM },
            { "resources/Sound/BGM/Boss.mp3", "bossBGM", true, false, SoundCategory::kBGM },
            { "resources/Sound/BGM/GameOver.mp3", "gameOverBGM", true, false, SoundCategory::kBGM },
            { "resources/Sound/SE/BEPunch.wav", "enemyPunch", false, true, SoundCategory::kSE },
            { "resources/Sound/SE/Elaser.wav", "enemyLaser", false, true, SoundCategory::kSE },
            { "resources/Sound/SE/BEDead.wav", "bossDead", false, true, SoundCategory::kSE },
            { "resources/Sound/SE/PBullet.wav", "playerBullet", false, true, SoundCategory::kSE },
            { "resources/Sound/SE/EBullet.mp3", "enemyBullet", false, true, SoundCategory::kSE },
            { "resources/Sound/SE/ENDead.mp3", "enemyDead", false, true, SoundCategory::kSE },
            { "resources/Sound/SE/PBoost.mp3", "playerBoost", false, true, SoundCategory::kSE },
            { "resources/Sound/SE/PChage.mp3", "bulletCharge", false, true, SoundCategory::kSE },
        };
    case SceneAssetSoundGroup::kTutorial:
        return {
            { "resources/Sound/BGM/Tutorial.wav", "tutorialBGM", true, false, SoundCategory::kBGM },
        };

    case SceneAssetSoundGroup::kResult:
        // リザルトシーン限定オーディオ
        return {
            { "resources/Sound/BGM/Clear.wav", "clearBGM", true, false, SoundCategory::kBGM },
            { "resources/Sound/SE/ResultWindow.wav", "resultWindow", false, true, SoundCategory::kSE },
        };
    }

    // 該当シーンなし
    return { };
}
}
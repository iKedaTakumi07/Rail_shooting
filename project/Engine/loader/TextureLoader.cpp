#include "TextureLoader.h"
#include "../base/TextureManager.h"
#include <memory>
namespace MyEngine {
std::unique_ptr<TextureLoader> TextureLoader::instance_ = nullptr;

TextureLoader* TextureLoader::GetInstance()
{
    if (instance_ == nullptr) {
        instance_ = std::make_unique<TextureLoader>(ConstructorKey());
    }
    return instance_.get();
}

void TextureLoader::Load(SceneAssetGroup group)
{
    if (loadedGroups_.contains(group)) {
        return;
    }

    auto* texManager = TextureManager::GetInstance();
    const std::vector<std::string> paths = GetTexturePaths(group);

    for (const auto& path : paths) {
        texManager->LoadTexture(path);
    }

    if (!paths.empty()) {
        texManager->FlushUploads();
    }

    loadedGroups_.insert(group);
}

std::vector<std::string> TextureLoader::GetTexturePaths(SceneAssetGroup group) const
{
    switch (group) {
    case SceneAssetGroup::kCommon:
        // 2シーン以上挟んで使用するもの
        return {
            "resources/rostock_laage_airport_4k.dds", // skydoxの都合で読み込み必須
            "resources/player/1x1white.png", // プレイヤーの機体画像[未作成]
            "resources/uvChecker.png",
            "resources/skydone/sky_sphere.png", // 昼間用背景
            "resources/skydone/sky_night.png", // 夜間用背景
            "resources/firstClassStar.png", // 夜空星パーティクル
            "resources/powerUnitLaser.png", // 機体のエンジンエフェクト&弾エフェクト&衝撃波エフェクト
            "resources/circle2.png", // 機体のエンジン塵エフェクト[未作成]
            "resources/UI/number/GameNumber0.png",
            "resources/UI/number/GameNumber1.png",
            "resources/UI/number/GameNumber2.png",
            "resources/UI/number/GameNumber3.png",
            "resources/UI/number/GameNumber4.png",
            "resources/UI/number/GameNumber5.png",
            "resources/UI/number/GameNumber6.png",
            "resources/UI/number/GameNumber7.png",
            "resources/UI/number/GameNumber8.png",
            "resources/UI/number/GameNumber9.png",
        };
    case SceneAssetGroup::kTitle:
        // タイトルシーン限定テクスチャ
        return {
            "resources/UI/Title/titleSelect.png",
            "resources/UI/Title/titleNotSelect.png",
            "resources/UI/Title/titleSelectEnd.png",
            "resources/UI/Title/titleSelectStart.png",
            "resources/UI/Title/Title.png",
            "resources/sonicBoom.png",
            "resources/skydone/meteorite.png",
        };
    case SceneAssetGroup::kSelect:
        // セレクトシーン限定テクスチャ
        return {
            "resources/stage/Lab.png", // 出撃前のラボ―
            "resources/stage/1x1white.png", // パトランプカバー画像
            "resources/stage/test.png", // パトランプ画像
            "resources/circle2.png", // 出撃前のエネルギーが集まるパーティクル[未作成]
            "resources/UI/SelectUIStage0.png",
            "resources/UI/SelectUIStage1.png",
            "resources/UI/SelectUIStage2.png",
            "resources/UI/SelectUI1.png",
        };
    case SceneAssetGroup::kGamePlay:
        // ゲームシーン限定テクスチャ
        return {
            "resources/particle/gradationLine.png",
            "resources/player/playerReticle.png",
            "resources/player/ChargeReticle.png",
            "resources/player/playerHpUI2.png",
            "resources/player/playerHpUI3.png",
            "resources/player/playerHpWindowUI.png",
            "resources/player/playerHpDangerGauge.png",
            "resources/player/playerBoostFrame.png",
            "resources/player/playerBoostUsedGauge.png",
            "resources/player/playerBoostRechargeGauge.png",
            "resources/player/playerBoostGauge.png",
            "resources/player/playerScoreWindowUI.png",
            "resources/particle/gradationLine.png",
            "resources/particle/blackSmoke.png",
            "resources/circle.png", // 炎上パーティクル[再利用]
            "resources/Cloud_Mask.png", // 爆発画像
            "resources/playerLaser.png", // 敵とプレイヤーの弾レーザー&レーザービームも同様(敵powerUnitLaserも使用)
            "resources/gradationLine.png", // ヒット時の衝撃波[未作成]←後ヒットエフェクトを追加+衝撃波ringも改装
            "resources/baseEnemy/FixedEnemy.png", // 固定砲台&現在全ての敵に適応中(ボスは本体に使用中)
            "resources/baseEnemy/bossEnemy.png",
            "resources/baseEnemy/bossEnemyBrokenGun.png",
            "resources/baseEnemy/ArmBossMainBody.png",
            "resources/baseEnemy/ArmBossArm.png",
            "resources/EnemyUI/bossHpBar.png",
            "resources/EnemyUI/bossHpTank.png",
            "resources/EnemyUI/WARNING.png",
            "resources/stage/stageGraunod.png",
            "resources/stage/stageCube.png",
            "resources/UI/MissionCompleted1.png",
            "resources/UI/MissionCompleted2.png",
            "resources/UI/MissionCompleted3.png",
            "resources/UI/MissionCompleted4.png",
            "resources/UI/PauseUI1.png",
            "resources/UI/PauseUI2.png",
            "resources/UI/PauseUI3.png",
            "resources/UI/PauseUI4.png",
            "resources/UI/intro/IntroStage1.png",
            "resources/UI/intro/IntroStage2.png",
            "resources/UI/intro/IntroMission.png",
            "resources/UI/black1x1.png",
            "resources/UI/Game/GameOverUI.png",
            "resources/UI/Game/guide_a.png",
            "resources/UI/Game/guide_b.png",
            "resources/UI/Game/RetirementUI.png",
            "resources/UI/Game/RetryUI.png",
            "resources/UI/Game/EnemyHighLighting.png",
            "resources/UI/Game/number/HitUI.png",
            "resources/UI/Game/number/HitUINumber0.png",
            "resources/UI/Game/number/HitUINumber1.png",
            "resources/UI/Game/number/HitUINumber2.png",
            "resources/UI/Game/number/HitUINumber3.png",
            "resources/UI/Game/number/HitUINumber4.png",
            "resources/UI/Game/number/HitUINumber5.png",
            "resources/UI/Game/number/HitUINumber6.png",
            "resources/UI/Game/number/HitUINumber7.png",
            "resources/UI/Game/number/HitUINumber8.png",
            "resources/UI/Game/number/HitUINumber9.png",
        };
    case SceneAssetGroup::kTutorial:
        return {
            "resources/UI/number/number0.png",
            "resources/UI/number/number1.png",
            "resources/UI/number/number2.png",
            "resources/UI/number/number3.png",
            "resources/UI/number/number4.png",
            "resources/UI/number/number5.png",
            "resources/UI/number/number6.png",
            "resources/UI/number/number7.png",
            "resources/UI/number/number8.png",
            "resources/UI/number/number9.png",
            "resources/UI/number/numberComma.png",
            "resources/UI/number/numberSlash.png",
            "resources/UI/Game/tutorial/step1UI.png",
            "resources/UI/Game/tutorial/step2controllerUI.png",
            "resources/UI/Game/tutorial/step2keyboardUI.png",
            "resources/UI/Game/tutorial/step3controllerUI.png",
            "resources/UI/Game/tutorial/step3keyboardUI.png",
            "resources/UI/Game/tutorial/step4controllerUI.png",
            "resources/UI/Game/tutorial/step4keyboardUI.png",
            "resources/UI/Game/tutorial/step5controllerUI.png",
            "resources/UI/Game/tutorial/step5keyboardUI.png",
            "resources/UI/Game/tutorial/step5gaugeFrameUI.png",
            "resources/UI/Game/tutorial/step5gaugeUI.png",
            "resources/UI/Game/tutorial/step6UI.png",
            "resources/UI/intro/IntroMission0.png",
            "resources/UI/intro/IntroStage0.png",
        };

    case SceneAssetGroup::kResult:
        // リザルトシーン限定テクスチャ
        return {
            "resources/UI/ResultUI1.png",
            "resources/UI/ResultUI2.png",
            "resources/UI/ResultUI3.png",
            "resources/UI/ResultUI4_a.png",
            "resources/UI/ResultUI4_b.png",
            "resources/UI/ResultWindow.png",
            "resources/UI/medal.png",
        };
    }

    // 該当シーンなし
    return { };
}
}
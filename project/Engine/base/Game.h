#pragma once
#include <vector>

#include "../audio/Sound.h"
#include "../scene/SceneManager.h"
#include "Framework.h"

namespace MyEngine {
class Sprite;
class Object3d;
class Model;
class GamePlayScene;
class ParticleEmitter;

/**
 * @brief ゲームアプリケーション固有の初期化・更新・描画・終了処理を担うクラス
 *
 * Frameworkを継承し、シーン管理・オフスクリーン描画・ポストプロセス・ImGuiの連携を行う。
 */
class Game : public Framework {
public:
    // --- ライフサイクル ---
    /// <summary>
    /// フレームワークを初期化し、初期シーン（TITLE）へ遷移する
    /// </summary>
    void Initialize() override;

    /// <summary>
    /// ImGuiフレーム管理とともに基盤・シーン・ポストプロセスの更新を行う
    /// </summary>
    void Update() override;

    /// <summary>
    /// シーンをオフスクリーンへ描画し、ポストプロセス適用後にバックバッファとImGuiを描画する
    /// </summary>
    void Draw() override;

    /// <summary>
    /// フレームワークおよびシーンマネージャーの終了処理を行う
    /// </summary>
    void Finalize() override;
};
}
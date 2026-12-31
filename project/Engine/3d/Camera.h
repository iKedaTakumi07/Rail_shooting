#pragma once
#include "../base/Math.h"

namespace MyEngine {
class WinApp;

/**
 * @brief 3D描画用のカメラ（視点・投影）を管理するクラス
 *
 * 位置・回転および視野角・アスペクト比・クリップ面を保持し、
 * ワールド・ビュー・プロジェクション・ビュープロジェクションの各行列を算出する。
 */
class Camera {
public:
    // --- コンストラクタ ---
    /// <summary>
    /// デフォルトの投影設定および初期トランスフォームでカメラを初期化する
    /// </summary>
    Camera();

    // --- ライフサイクル ---
    /// <summary>
    /// 現在のパラメータからワールド・ビュー・プロジェクションの各行列を再計算する
    /// </summary>
    void Update();

    // --- Getter ---
    /// <summary>
    /// ワールド行列を取得する
    /// </summary>
    /// <returns>ワールド行列への参照</returns>
    const MyEngine::Matrix4x4& GetWorldMatrix() const { return worldMatrix_; }

    /// <summary>
    /// ビュー行列を取得する
    /// </summary>
    /// <returns>ビュー行列への参照</returns>
    const MyEngine::Matrix4x4& GetViewMatrix() const { return viewMatrix_; }

    /// <summary>
    /// プロジェクション行列を取得する
    /// </summary>
    /// <returns>プロジェクション行列への参照</returns>
    const MyEngine::Matrix4x4& GetProjectionMatrix() const { return projectionMatrix_; }

    /// <summary>
    /// ビュープロジェクション行列を取得する
    /// </summary>
    /// <returns>ビュープロジェクション行列への参照</returns>
    const MyEngine::Matrix4x4& GetViewProjectionMatrix() const { return viewProjectionMatrix_; }

    /// <summary>
    /// プロジェクション逆行列を取得する
    /// </summary>
    /// <returns>プロジェクション逆行列への参照</returns>
    const MyEngine::Matrix4x4& GetProjectionInverse() const { return projectionInverseMatrix_; }

    /// <summary>
    /// カメラの回転角を取得する
    /// </summary>
    /// <returns>回転角（ラジアン）</returns>
    MyEngine::Vector3 GetRotate() const { return transform_.rotate; }

    /// <summary>
    /// カメラの位置を取得する
    /// </summary>
    /// <returns>ワールド座標</returns>
    MyEngine::Vector3 GetTranslate() const { return transform_.translate; }

    // --- Setter ---
    /// <summary>
    /// カメラの回転角を設定する
    /// </summary>
    /// <param name="rotate">回転角（ラジアン）</param>
    void SetRotate(const MyEngine::Vector3& rotate) { transform_.rotate = rotate; }

    /// <summary>
    /// カメラの位置を設定する
    /// </summary>
    /// <param name="translate">ワールド座標</param>
    void SetTranslate(const MyEngine::Vector3& translate) { transform_.translate = translate; }

    /// <summary>
    /// 垂直視野角を設定する
    /// </summary>
    /// <param name="fovY">視野角（ラジアン）</param>
    void SetFovY(const float fovY) { horizontalFov_ = fovY; }

    /// <summary>
    /// アスペクト比を設定する
    /// </summary>
    /// <param name="aspectRatio">アスペクト比（幅 / 高さ）</param>
    void SetAspectRatio(const float aspectRatio) { aspectRatio_ = aspectRatio; }

    /// <summary>
    /// ニアクリップ距離を設定する
    /// </summary>
    /// <param name="nearClip">ニアクリップ距離</param>
    void SetNearClip(const float nearClip) { nearClip_ = nearClip; }

    /// <summary>
    /// ファークリップ距離を設定する
    /// </summary>
    /// <param name="farClip">ファークリップ距離</param>
    void SetFarClip(const float farClip) { farClip_ = farClip; }

private:
    // --- カメラトランスフォーム・投影パラメータ ---
    MyEngine::Transform transform_;
    float horizontalFov_;
    float aspectRatio_;
    float nearClip_;
    float farClip_;

    // --- 計算済み各種行列 ---
    MyEngine::Matrix4x4 worldMatrix_;
    MyEngine::Matrix4x4 viewMatrix_;
    MyEngine::Matrix4x4 projectionMatrix_;
    MyEngine::Matrix4x4 viewProjectionMatrix_;
    MyEngine::Matrix4x4 projectionInverseMatrix_;
};
}
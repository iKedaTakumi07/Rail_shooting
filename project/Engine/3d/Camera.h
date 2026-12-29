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
    Camera();

    // 更新
    void Update();

    // Setter
    void SetRotate(const MyEngine::Vector3& rotate) { transform_.rotate = rotate; }
    void SetTranslate(const MyEngine::Vector3& translate) { transform_.translate = translate; }
    void SetFovY(const float fovY) { horizontalFov_ = fovY; }
    void SetAspectRatio(const float aspectRatio) { aspectRatio_ = aspectRatio; };
    void SetNearClip(const float nearClip) { nearClip_ = nearClip; }
    void SetFarClip(const float farClip) { farClip_ = farClip; }

    // Getter
    const MyEngine::Matrix4x4& GetWorldMatrix() const { return worldMatrix_; }
    const MyEngine::Matrix4x4& GetViewMatrix() const { return viewMatrix_; }
    const MyEngine::Matrix4x4& GetProjectionMatrix() const { return projectionMatrix_; }
    const MyEngine::Matrix4x4& GetViewProjectionMatrix() const { return viewProjectionMatrix_; }
    const MyEngine::Matrix4x4& GetProjectionInverse() const { return projectionInverseMatrix_; }
    MyEngine::Vector3 GetRotate() const { return transform_.rotate; }
    MyEngine::Vector3 GetTranslate() const { return transform_.translate; }

private:
    MyEngine::Transform transform_;
    MyEngine::Matrix4x4 worldMatrix_;
    MyEngine::Matrix4x4 viewMatrix_;

    MyEngine::Matrix4x4 projectionMatrix_;
    float horizontalFov_;
    float aspectRatio_;
    float nearClip_;
    float farClip_;

    MyEngine::Matrix4x4 viewProjectionMatrix_;
    MyEngine::Matrix4x4 projectionInverseMatrix_;
};
}
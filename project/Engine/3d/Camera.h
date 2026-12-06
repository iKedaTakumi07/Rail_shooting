#pragma once
#include "../base/Math.h"

namespace MyEngine {
class WinApp;
class Camera {
public:
    Camera();

    // 更新
    void Update();

    // Setter
    void SetRotate(const MyEngine::Vector3& rotate) { transform.rotate = rotate; }
    void SetTranslate(const MyEngine::Vector3& translate) { transform.translate = translate; }
    void SetFovY(const float fovY) { horizontalFov_ = fovY; }
    void SetAspectRatio(const float aspectRatio) { aspectRatio_ = aspectRatio; };
    void SetNearClip(const float nearClip) { nearClip_ = nearClip; }
    void SetFarClip(const float farClip) { farClip_ = farClip; }

    // Getter
    const MyEngine::Matrix4x4& GetWorldMatrix() const { return worldMatrix; }
    const MyEngine::Matrix4x4& GetViewMatrix() const { return viewMatrix; }
    const MyEngine::Matrix4x4& GetProjectionMatrix() const { return projectionMatrix; }
    const MyEngine::Matrix4x4& GetViewProjectionMatrix() const { return viewProjectionMatrix; }
    const MyEngine::Matrix4x4& GetProjectionInverse() const { return projectionInverseMatrix; }
    MyEngine::Vector3 GetRotate() const { return transform.rotate; }
    MyEngine::Vector3 GetTranslate() const { return transform.translate; }

private:
    MyEngine::Transform transform;
    MyEngine::Matrix4x4 worldMatrix;
    MyEngine::Matrix4x4 viewMatrix;

    MyEngine::Matrix4x4 projectionMatrix;
    float horizontalFov_;
    float aspectRatio_;
    float nearClip_;
    float farClip_;

    MyEngine::Matrix4x4 viewProjectionMatrix;
    MyEngine::Matrix4x4 projectionInverseMatrix;
};
}
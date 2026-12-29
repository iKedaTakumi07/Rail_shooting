#include "../3d/Camera.h"
#include "../base/WinApp.h"

namespace MyEngine {
Camera::Camera()
    : transform_({ { 1.0f, 1.0f, 1.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } })
    , horizontalFov_(0.45f)
    , aspectRatio_(float(WinApp::kClientWidth) / float(WinApp::kClientHeight))
    , nearClip_(0.1f)
    , farClip_(1000.0f)
    , worldMatrix_(MakeAffineMatrix(transform_.scale, transform_.rotate, transform_.translate))
    , viewMatrix_(Inverse(worldMatrix_))
    , projectionMatrix_(MakePrespectiveFovMatrix(horizontalFov_, aspectRatio_, nearClip_, farClip_))
    , projectionInverseMatrix_(Inverse(projectionMatrix_))
    , viewProjectionMatrix_(Multiply(viewMatrix_, projectionMatrix_))
{
}

void Camera::Update()
{
    worldMatrix_ = MakeAffineMatrix(transform_.scale, transform_.rotate, transform_.translate);
    viewMatrix_ = Inverse(worldMatrix_);

    projectionMatrix_ = MakePrespectiveFovMatrix(horizontalFov_, aspectRatio_, nearClip_, farClip_);
    projectionInverseMatrix_ = Inverse(projectionMatrix_);

    viewProjectionMatrix_ = Multiply(viewMatrix_, projectionMatrix_);
}
}
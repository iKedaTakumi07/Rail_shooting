#include "Math.h"
#include "../3d/Camera.h"
#include "WinApp.h"
#include <assert.h>

namespace MyEngine {

// ============================================================================
// ベクトル演算・補間・イージング関数
// ============================================================================

float Dot(const Vector3& v1, const Vector3& v2)
{
    return v1.x * v2.x + v1.y * v2.y + v1.z * v2.z;
}

Vector3 Cross(const Vector3& v1, const Vector3& v2)
{
    return {
        v1.y * v2.z - v1.z * v2.y,
        v1.z * v2.x - v1.x * v2.z,
        v1.x * v2.y - v1.y * v2.x
    };
}

Vector3 Normalize(const Vector3& v)
{
    float length = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
    Vector3 result;
    result.x = v.x / length;
    result.y = v.y / length;
    result.z = v.z / length;
    return result;
}

Vector3 Multiply(const Vector3& m1, float m2)
{
    return { m1.x * m2, m1.y * m2, m1.z * m2 };
}

Vector3 GetForwardDirection(const Vector3& rotate)
{
    Matrix4x4 rotX = MakeRotateXMatrix(rotate.x);
    Matrix4x4 rotY = MakeRotateYMatrix(rotate.y);
    Matrix4x4 rotZ = MakeRotateZMatrix(rotate.z);
    Matrix4x4 rotMat = Multiply(rotX, Multiply(rotY, rotZ));

    // 行ベクトル形式におけるローカルZ軸（機首方向）を正規化して返す
    return Normalize({ rotMat.m[2][0], rotMat.m[2][1], rotMat.m[2][2] });
}

Vector3 ConvertZXYToXYZ(float rollZ, float pitchX, float yawY)
{
    Matrix4x4 rotZ = MakeRotateZMatrix(rollZ);
    Matrix4x4 rotX = MakeRotateXMatrix(pitchX);
    Matrix4x4 rotY = MakeRotateYMatrix(yawY);

    Matrix4x4 zxyMat = Multiply(Multiply(rotZ, rotX), rotY);

    // M = Rx * Ry * Rz の展開結果に基づき、M[0][2] = -sin(y) からY角を算出
    float sinY = std::clamp(-zxyMat.m[0][2], -1.0f, 1.0f);
    float outY = std::asin(sinY);
    float cosY = std::cos(outY);

    float outX = 0.0f;
    float outZ = 0.0f;
    if (std::abs(cosY) > 1e-5f) {
        outX = std::atan2(zxyMat.m[1][2], zxyMat.m[2][2]);
        outZ = std::atan2(zxyMat.m[0][1], zxyMat.m[0][0]);
    } else {
        // ジンバルロック時（z = 0）の算出
        outX = std::atan2(-zxyMat.m[2][1], zxyMat.m[1][1]);
        outZ = 0.0f;
    }

    return { outX, outY, outZ };
}

float Lerp(float start, float end, float t)
{
    return start + t * (end - start);
}

Vector3 Lerp(const Vector3& start, const Vector3& end, float t)
{
    return {
        start.x + t * (end.x - start.x),
        start.y + t * (end.y - start.y),
        start.z + t * (end.z - start.z),
    };
}

Vector4 Lerp(const Vector4& start, const Vector4& end, float t)
{
    return {
        start.x + t * (end.x - start.x),
        start.y + t * (end.y - start.y),
        start.z + t * (end.z - start.z),
        start.w + t * (end.w - start.w)
    };
}

Vector3 Slerp(const Vector3& start, const Vector3& end, float t)
{
    float dot = start.x * end.x + start.y * end.y + start.z * end.z;

    // 最短経路を通るよう、内積が負の場合は終点ベクトルを反転
    Vector3 targetEnd = end;
    if (dot < 0.0f) {
        dot = -dot;
        targetEnd.x = -end.x;
        targetEnd.y = -end.y;
        targetEnd.z = -end.z;
    }

    // ゼロ除算防止のため、角度が非常に小さい場合は線形補間して正規化
    if (dot > 0.9995f) {
        Vector3 result = {
            start.x + t * (targetEnd.x - start.x),
            start.y + t * (targetEnd.y - start.y),
            start.z + t * (targetEnd.z - start.z),
        };

        float len = std::sqrt(result.x * result.x + result.y * result.y + result.z * result.z);
        if (len > 0.0f) {
            result.x /= len;
            result.y /= len;
            result.z /= len;
        }
        return result;
    }

    float theta = std::acos(dot);
    float sinTheta = std::sin(theta);
    float scale0 = std::sin((1.0f - t) * theta) / sinTheta;
    float scale1 = std::sin(t * theta) / sinTheta;

    return {
        scale0 * start.x + scale1 * targetEnd.x,
        scale0 * start.y + scale1 * targetEnd.y,
        scale0 * start.z + scale1 * targetEnd.z,
    };
}

Vector4 Slerp(const Vector4& start, const Vector4& end, float t)
{
    float dot = start.x * end.x + start.y * end.y + start.z * end.z + start.w * end.w;

    // 最短経路を通るよう、内積が負の場合は終点クォータニオンを反転
    Vector4 targetEnd = end;
    if (dot < 0.0f) {
        dot = -dot;
        targetEnd.x = -end.x;
        targetEnd.y = -end.y;
        targetEnd.z = -end.z;
        targetEnd.w = -end.w;
    }

    // ゼロ除算防止のため、角度が非常に小さい場合は線形補間して正規化
    if (dot > 0.9995f) {
        Vector4 result = {
            start.x + t * (targetEnd.x - start.x),
            start.y + t * (targetEnd.y - start.y),
            start.z + t * (targetEnd.z - start.z),
            start.w + t * (targetEnd.w - start.w)
        };

        float len = std::sqrt(result.x * result.x + result.y * result.y + result.z * result.z + result.w * result.w);
        if (len > 0.0f) {
            result.x /= len;
            result.y /= len;
            result.z /= len;
            result.w /= len;
        }
        return result;
    }

    float theta = std::acos(dot);
    float sinTheta = std::sin(theta);
    float scale0 = std::sin((1.0f - t) * theta) / sinTheta;
    float scale1 = std::sin(t * theta) / sinTheta;

    return {
        scale0 * start.x + scale1 * targetEnd.x,
        scale0 * start.y + scale1 * targetEnd.y,
        scale0 * start.z + scale1 * targetEnd.z,
        scale0 * start.w + scale1 * targetEnd.w
    };
}

Vector3 CalculateValue(const std::vector<keyframeVector3>& keyframes, float time)
{
    assert(!keyframes.empty());
    if (keyframes.size() == 1 || time <= keyframes[0].time) {
        return keyframes[0].value;
    }

    // 時刻が含まれるキーフレーム区間を探索して線形補間
    for (size_t index = 0; index < keyframes.size() - 1; ++index) {
        size_t nextIndex = index + 1;
        if (keyframes[index].time <= time && time <= keyframes[nextIndex].time) {
            float t = (time - keyframes[index].time) / (keyframes[nextIndex].time - keyframes[index].time);
            return Lerp(keyframes[index].value, keyframes[nextIndex].value, t);
        }
    }

    // 末尾を超えている場合は最後のキーフレーム値を返す
    return (*keyframes.rbegin()).value;
}

Vector4 CalculateValue(const std::vector<keyframeQuaternion>& keyframes, float time)
{
    assert(!keyframes.empty());
    if (keyframes.size() == 1 || time <= keyframes[0].time) {
        return keyframes[0].value;
    }

    // 時刻が含まれるキーフレーム区間を探索して球面線形補間
    for (size_t index = 0; index < keyframes.size() - 1; ++index) {
        size_t nextIndex = index + 1;
        if (keyframes[index].time <= time && time <= keyframes[nextIndex].time) {
            float t = (time - keyframes[index].time) / (keyframes[nextIndex].time - keyframes[index].time);
            return Slerp(keyframes[index].value, keyframes[nextIndex].value, t);
        }
    }

    // 末尾を超えている場合は最後のキーフレーム値を返す
    return (*keyframes.rbegin()).value;
}

float EaseOutCubic(float t)
{
    float f = 1.0f - t;
    return 1.0f - (f * f * f);
}

float EaseInQuad(float t)
{
    return t * t;
}

Vector3 CatmullRom(const Vector3& p0, const Vector3& p1, const Vector3& p2, const Vector3& p3, float t)
{
    float t2 = t * t;
    float t3 = t2 * t;

    Vector3 result;
    result.x = 0.5f * ((2.0f * p1.x) + (-p0.x + p2.x) * t + (2.0f * p0.x - 5.0f * p1.x + 4.0f * p2.x - p3.x) * t2 + (-p0.x + 3.0f * p1.x - 3.0f * p2.x + p3.x) * t3);
    result.y = 0.5f * ((2.0f * p1.y) + (-p0.y + p2.y) * t + (2.0f * p0.y - 5.0f * p1.y + 4.0f * p2.y - p3.y) * t2 + (-p0.y + 3.0f * p1.y - 3.0f * p2.y + p3.y) * t3);
    result.z = 0.5f * ((2.0f * p1.z) + (-p0.z + p2.z) * t + (2.0f * p0.z - 5.0f * p1.z + 4.0f * p2.z - p3.z) * t2 + (-p0.z + 3.0f * p1.z - 3.0f * p2.z + p3.z) * t3);
    return result;
}

Vector3 CalcLookAtRotate(const Vector3& from, const Vector3& to, bool frontIsNegativeZ)
{
    Vector3 dir = frontIsNegativeZ ? (from - to) : (to - from);
    float len = std::sqrt(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
    if (len <= 1e-5f) {
        return { 0.0f, 0.0f, 0.0f };
    }
    dir.x /= len;
    dir.y /= len;
    dir.z /= len;

    // MakeRotateXMatrix * MakeRotateYMatrix の第3行(Z軸)と一致させる
    // Z = (sinY * cosX, -sinX, cosY * cosX)
    float horizontalLen = std::sqrt(dir.x * dir.x + dir.z * dir.z);
    float rotY = std::atan2(dir.x, dir.z);
    float rotX = std::atan2(-dir.y, horizontalLen);
    return { rotX, rotY, 0.0f };
}

float LerpAngle(float start, float end, float t)
{
    constexpr float kPi = 3.14159265358979323846f;
    constexpr float kTwoPi = kPi * 2.0f;

    float diff = std::fmod(end - start, kTwoPi);
    if (diff > kPi) {
        diff -= kTwoPi;
    } else if (diff < -kPi) {
        diff += kTwoPi;
    }
    return start + diff * t;
}

Vector3 LerpAngle(const Vector3& start, const Vector3& end, float t)
{
    return {
        LerpAngle(start.x, end.x, t),
        LerpAngle(start.y, end.y, t),
        LerpAngle(start.z, end.z, t)
    };
}

// ============================================================================
// 行列演算・座標変換関数
// ============================================================================

bool AreMatricesEqual(const Matrix4x4& a, const Matrix4x4& b, float epsilon)
{
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            if (std::abs(a.m[i][j] - b.m[i][j]) > epsilon) {
                return false;
            }
        }
    }
    return true;
}

Matrix4x4 MakeIdentity4x4()
{
    return { { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 } };
}

Matrix4x4 Multiply(const Matrix4x4& m1, const Matrix4x4& m2)
{
    Matrix4x4 num;
    num.m[0][0] = m1.m[0][0] * m2.m[0][0] + m1.m[0][1] * m2.m[1][0] + m1.m[0][2] * m2.m[2][0] + m1.m[0][3] * m2.m[3][0];
    num.m[0][1] = m1.m[0][0] * m2.m[0][1] + m1.m[0][1] * m2.m[1][1] + m1.m[0][2] * m2.m[2][1] + m1.m[0][3] * m2.m[3][1];
    num.m[0][2] = m1.m[0][0] * m2.m[0][2] + m1.m[0][1] * m2.m[1][2] + m1.m[0][2] * m2.m[2][2] + m1.m[0][3] * m2.m[3][2];
    num.m[0][3] = m1.m[0][0] * m2.m[0][3] + m1.m[0][1] * m2.m[1][3] + m1.m[0][2] * m2.m[2][3] + m1.m[0][3] * m2.m[3][3];

    num.m[1][0] = m1.m[1][0] * m2.m[0][0] + m1.m[1][1] * m2.m[1][0] + m1.m[1][2] * m2.m[2][0] + m1.m[1][3] * m2.m[3][0];
    num.m[1][1] = m1.m[1][0] * m2.m[0][1] + m1.m[1][1] * m2.m[1][1] + m1.m[1][2] * m2.m[2][1] + m1.m[1][3] * m2.m[3][1];
    num.m[1][2] = m1.m[1][0] * m2.m[0][2] + m1.m[1][1] * m2.m[1][2] + m1.m[1][2] * m2.m[2][2] + m1.m[1][3] * m2.m[3][2];
    num.m[1][3] = m1.m[1][0] * m2.m[0][3] + m1.m[1][1] * m2.m[1][3] + m1.m[1][2] * m2.m[2][3] + m1.m[1][3] * m2.m[3][3];

    num.m[2][0] = m1.m[2][0] * m2.m[0][0] + m1.m[2][1] * m2.m[1][0] + m1.m[2][2] * m2.m[2][0] + m1.m[2][3] * m2.m[3][0];
    num.m[2][1] = m1.m[2][0] * m2.m[0][1] + m1.m[2][1] * m2.m[1][1] + m1.m[2][2] * m2.m[2][1] + m1.m[2][3] * m2.m[3][1];
    num.m[2][2] = m1.m[2][0] * m2.m[0][2] + m1.m[2][1] * m2.m[1][2] + m1.m[2][2] * m2.m[2][2] + m1.m[2][3] * m2.m[3][2];
    num.m[2][3] = m1.m[2][0] * m2.m[0][3] + m1.m[2][1] * m2.m[1][3] + m1.m[2][2] * m2.m[2][3] + m1.m[2][3] * m2.m[3][3];

    num.m[3][0] = m1.m[3][0] * m2.m[0][0] + m1.m[3][1] * m2.m[1][0] + m1.m[3][2] * m2.m[2][0] + m1.m[3][3] * m2.m[3][0];
    num.m[3][1] = m1.m[3][0] * m2.m[0][1] + m1.m[3][1] * m2.m[1][1] + m1.m[3][2] * m2.m[2][1] + m1.m[3][3] * m2.m[3][1];
    num.m[3][2] = m1.m[3][0] * m2.m[0][2] + m1.m[3][1] * m2.m[1][2] + m1.m[3][2] * m2.m[2][2] + m1.m[3][3] * m2.m[3][2];
    num.m[3][3] = m1.m[3][0] * m2.m[0][3] + m1.m[3][1] * m2.m[1][3] + m1.m[3][2] * m2.m[2][3] + m1.m[3][3] * m2.m[3][3];

    return num;
}

Matrix4x4 Transpose(const Matrix4x4& m)
{
    Matrix4x4 num;
    num.m[0][0] = m.m[0][0];
    num.m[1][0] = m.m[0][1];
    num.m[2][0] = m.m[0][2];
    num.m[3][0] = m.m[0][3];

    num.m[0][1] = m.m[1][0];
    num.m[1][1] = m.m[1][1];
    num.m[2][1] = m.m[1][2];
    num.m[3][1] = m.m[1][3];

    num.m[0][2] = m.m[2][0];
    num.m[1][2] = m.m[2][1];
    num.m[2][2] = m.m[2][2];
    num.m[3][2] = m.m[2][3];

    num.m[0][3] = m.m[3][0];
    num.m[1][3] = m.m[3][1];
    num.m[2][3] = m.m[3][2];
    num.m[3][3] = m.m[3][3];

    return num;
}

Matrix4x4 Inverse(const Matrix4x4& m)
{
    float determinant = m.m[0][0] * m.m[1][1] * m.m[2][2] * m.m[3][3] + m.m[0][0] * m.m[1][2] * m.m[2][3] * m.m[3][1] + m.m[0][0] * m.m[1][3] * m.m[2][1] * m.m[3][2]
        - m.m[0][0] * m.m[1][3] * m.m[2][2] * m.m[3][1] - m.m[0][0] * m.m[1][2] * m.m[2][1] * m.m[3][3] - m.m[0][0] * m.m[1][1] * m.m[2][3] * m.m[3][2]
        - m.m[0][1] * m.m[1][0] * m.m[2][2] * m.m[3][3] - m.m[0][2] * m.m[1][0] * m.m[2][3] * m.m[3][1] - m.m[0][3] * m.m[1][0] * m.m[2][1] * m.m[3][2]
        + m.m[0][3] * m.m[1][0] * m.m[2][2] * m.m[3][1] + m.m[0][2] * m.m[1][0] * m.m[2][1] * m.m[3][3] + m.m[0][1] * m.m[1][0] * m.m[2][3] * m.m[3][2]
        + m.m[0][1] * m.m[1][2] * m.m[2][0] * m.m[3][3] + m.m[0][2] * m.m[1][3] * m.m[2][0] * m.m[3][1] + m.m[0][3] * m.m[1][1] * m.m[2][0] * m.m[3][2]
        - m.m[0][3] * m.m[1][2] * m.m[2][0] * m.m[3][1] - m.m[0][2] * m.m[1][1] * m.m[2][0] * m.m[3][3] - m.m[0][1] * m.m[1][3] * m.m[2][0] * m.m[3][2]
        - m.m[0][1] * m.m[1][2] * m.m[2][3] * m.m[3][0] - m.m[0][2] * m.m[1][3] * m.m[2][1] * m.m[3][0] - m.m[0][3] * m.m[1][1] * m.m[2][2] * m.m[3][0]
        + m.m[0][3] * m.m[1][2] * m.m[2][1] * m.m[3][0] + m.m[0][2] * m.m[1][1] * m.m[2][3] * m.m[3][0] + m.m[0][1] * m.m[1][3] * m.m[2][2] * m.m[3][0];

    // 特異行列の場合はそのまま返す
    if (determinant == 0.0f) {
        return m;
    }

    Matrix4x4 num;
    num.m[0][0] = (m.m[1][1] * m.m[2][2] * m.m[3][3] + m.m[1][2] * m.m[2][3] * m.m[3][1] + m.m[1][3] * m.m[2][1] * m.m[3][2] - m.m[1][3] * m.m[2][2] * m.m[3][1] - m.m[1][2] * m.m[2][1] * m.m[3][3] - m.m[1][1] * m.m[2][3] * m.m[3][2]) / determinant;
    num.m[0][1] = (-m.m[0][1] * m.m[2][2] * m.m[3][3] - m.m[0][2] * m.m[2][3] * m.m[3][1] - m.m[0][3] * m.m[2][1] * m.m[3][2] + m.m[0][3] * m.m[2][2] * m.m[3][1] + m.m[0][2] * m.m[2][1] * m.m[3][3] + m.m[0][1] * m.m[2][3] * m.m[3][2]) / determinant;
    num.m[0][2] = (m.m[0][1] * m.m[1][2] * m.m[3][3] + m.m[0][2] * m.m[1][3] * m.m[3][1] + m.m[0][3] * m.m[1][1] * m.m[3][2] - m.m[0][3] * m.m[1][2] * m.m[3][1] - m.m[0][2] * m.m[1][1] * m.m[3][3] - m.m[0][1] * m.m[1][3] * m.m[3][2]) / determinant;
    num.m[0][3] = (-m.m[0][1] * m.m[1][2] * m.m[2][3] - m.m[0][2] * m.m[1][3] * m.m[2][1] - m.m[0][3] * m.m[1][1] * m.m[2][2] + m.m[0][3] * m.m[1][2] * m.m[2][1] + m.m[0][2] * m.m[1][1] * m.m[2][3] + m.m[0][1] * m.m[1][3] * m.m[2][2]) / determinant;

    num.m[1][0] = (-m.m[1][0] * m.m[2][2] * m.m[3][3] - m.m[1][2] * m.m[2][3] * m.m[3][0] - m.m[1][3] * m.m[2][0] * m.m[3][2] + m.m[1][3] * m.m[2][2] * m.m[3][0] + m.m[1][2] * m.m[2][0] * m.m[3][3] + m.m[1][0] * m.m[2][3] * m.m[3][2]) / determinant;
    num.m[1][1] = (m.m[0][0] * m.m[2][2] * m.m[3][3] + m.m[0][2] * m.m[2][3] * m.m[3][0] + m.m[0][3] * m.m[2][0] * m.m[3][2] - m.m[0][3] * m.m[2][2] * m.m[3][0] - m.m[0][2] * m.m[2][0] * m.m[3][3] - m.m[0][0] * m.m[2][3] * m.m[3][2]) / determinant;
    num.m[1][2] = (-m.m[0][0] * m.m[1][2] * m.m[3][3] - m.m[0][2] * m.m[1][3] * m.m[3][0] - m.m[0][3] * m.m[1][0] * m.m[3][2] + m.m[0][3] * m.m[1][2] * m.m[3][0] + m.m[0][2] * m.m[1][0] * m.m[3][3] + m.m[0][0] * m.m[1][3] * m.m[3][2]) / determinant;
    num.m[1][3] = (m.m[0][0] * m.m[1][2] * m.m[2][3] + m.m[0][2] * m.m[1][3] * m.m[2][0] + m.m[0][3] * m.m[1][0] * m.m[2][2] - m.m[0][3] * m.m[1][2] * m.m[2][0] - m.m[0][2] * m.m[1][0] * m.m[2][3] - m.m[0][0] * m.m[1][3] * m.m[2][2]) / determinant;

    num.m[2][0] = (m.m[1][0] * m.m[2][1] * m.m[3][3] + m.m[1][1] * m.m[2][3] * m.m[3][0] + m.m[1][3] * m.m[2][0] * m.m[3][1] - m.m[1][3] * m.m[2][1] * m.m[3][0] - m.m[1][1] * m.m[2][0] * m.m[3][3] - m.m[1][0] * m.m[2][3] * m.m[3][1]) / determinant;
    num.m[2][1] = (-m.m[0][0] * m.m[2][1] * m.m[3][3] - m.m[0][1] * m.m[2][3] * m.m[3][0] - m.m[0][3] * m.m[2][0] * m.m[3][1] + m.m[0][3] * m.m[2][1] * m.m[3][0] + m.m[0][1] * m.m[2][0] * m.m[3][3] + m.m[0][0] * m.m[2][3] * m.m[3][1]) / determinant;
    num.m[2][2] = (m.m[0][0] * m.m[1][1] * m.m[3][3] + m.m[0][1] * m.m[1][3] * m.m[3][0] + m.m[0][3] * m.m[1][0] * m.m[3][1] - m.m[0][3] * m.m[1][1] * m.m[3][0] - m.m[0][1] * m.m[1][0] * m.m[3][3] - m.m[0][0] * m.m[1][3] * m.m[3][1]) / determinant;
    num.m[2][3] = (-m.m[0][0] * m.m[1][1] * m.m[2][3] - m.m[0][1] * m.m[1][3] * m.m[2][0] - m.m[0][3] * m.m[1][0] * m.m[2][1] + m.m[0][3] * m.m[1][1] * m.m[2][0] + m.m[0][1] * m.m[1][0] * m.m[2][3] + m.m[0][0] * m.m[1][3] * m.m[2][1]) / determinant;

    num.m[3][0] = (-m.m[1][0] * m.m[2][1] * m.m[3][2] - m.m[1][1] * m.m[2][2] * m.m[3][0] - m.m[1][2] * m.m[2][0] * m.m[3][1] + m.m[1][2] * m.m[2][1] * m.m[3][0] + m.m[1][1] * m.m[2][0] * m.m[3][2] + m.m[1][0] * m.m[2][2] * m.m[3][1]) / determinant;
    num.m[3][1] = (m.m[0][0] * m.m[2][1] * m.m[3][2] + m.m[0][1] * m.m[2][2] * m.m[3][0] + m.m[0][2] * m.m[2][0] * m.m[3][1] - m.m[0][2] * m.m[2][1] * m.m[3][0] - m.m[0][1] * m.m[2][0] * m.m[3][2] - m.m[0][0] * m.m[2][2] * m.m[3][1]) / determinant;
    num.m[3][2] = (-m.m[0][0] * m.m[1][1] * m.m[3][2] - m.m[0][1] * m.m[1][2] * m.m[3][0] - m.m[0][2] * m.m[1][0] * m.m[3][1] + m.m[0][2] * m.m[1][1] * m.m[3][0] + m.m[0][1] * m.m[1][0] * m.m[3][2] + m.m[0][0] * m.m[1][2] * m.m[3][1]) / determinant;
    num.m[3][3] = (m.m[0][0] * m.m[1][1] * m.m[2][2] + m.m[0][1] * m.m[1][2] * m.m[2][0] + m.m[0][2] * m.m[1][0] * m.m[2][1] - m.m[0][2] * m.m[1][1] * m.m[2][0] - m.m[0][1] * m.m[1][0] * m.m[2][2] - m.m[0][0] * m.m[1][2] * m.m[2][1]) / determinant;

    return num;
}

Matrix4x4 MakeScaleMatrix(const Vector3& scale)
{
    return { scale.x, 0.0f, 0.0f, 0.0f, 0.0f, scale.y, 0.0f, 0.0f, 0.0f, 0.0f, scale.z, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f };
}

Matrix4x4 MakeTranslateMatrix(const Vector3& translate)
{
    return { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, translate.x, translate.y, translate.z, 1.0f };
}

Matrix4x4 MakeRotateMatrix(const Vector4& q)
{
    Matrix4x4 m = MakeIdentity4x4();
    m.m[0][0] = 1.0f - 2.0f * (q.y * q.y + q.z * q.z);
    m.m[0][1] = 2.0f * (q.x * q.y + q.w * q.z);
    m.m[0][2] = 2.0f * (q.x * q.z - q.w * q.y);

    m.m[1][0] = 2.0f * (q.x * q.y - q.w * q.z);
    m.m[1][1] = 1.0f - 2.0f * (q.x * q.x + q.z * q.z);
    m.m[1][2] = 2.0f * (q.y * q.z + q.w * q.x);

    m.m[2][0] = 2.0f * (q.x * q.z + q.w * q.y);
    m.m[2][1] = 2.0f * (q.y * q.z - q.w * q.x);
    m.m[2][2] = 1.0f - 2.0f * (q.x * q.x + q.y * q.y);
    return m;
}

Matrix4x4 MakeRotateXMatrix(float radian)
{
    return { 1, 0, 0, 0,
        0, std::cos(radian), std::sin(radian), 0,
        0, std::sin(-radian), std::cos(radian), 0,
        0, 0, 0, 1 };
}

Matrix4x4 MakeRotateYMatrix(float radian)
{
    return { std::cos(radian), 0, std::sin(-radian), 0,
        0, 1, 0, 0,
        std::sin(radian), 0, std::cos(radian), 0,
        0, 0, 0, 1 };
}

Matrix4x4 MakeRotateZMatrix(float radian)
{
    return { std::cos(radian), std::sin(radian), 0, 0,
        std::sin(-radian), std::cos(radian), 0, 0,
        0, 0, 1, 0,
        0, 0, 0, 1 };
}

Matrix4x4 MakeAffineMatrix(const Vector3& scale, const Vector3& rotate, const Vector3& translate)
{
    Matrix4x4 rotateX = MakeRotateXMatrix(rotate.x);
    Matrix4x4 rotateY = MakeRotateYMatrix(rotate.y);
    Matrix4x4 rotateZ = MakeRotateZMatrix(rotate.z);
    Matrix4x4 rotateXYZ = Multiply(rotateX, Multiply(rotateY, rotateZ));

    Matrix4x4 num;
    num.m[0][0] = scale.x * rotateXYZ.m[0][0];
    num.m[0][1] = scale.x * rotateXYZ.m[0][1];
    num.m[0][2] = scale.x * rotateXYZ.m[0][2];
    num.m[0][3] = 0.0f;
    num.m[1][0] = scale.y * rotateXYZ.m[1][0];
    num.m[1][1] = scale.y * rotateXYZ.m[1][1];
    num.m[1][2] = scale.y * rotateXYZ.m[1][2];
    num.m[1][3] = 0.0f;
    num.m[2][0] = scale.z * rotateXYZ.m[2][0];
    num.m[2][1] = scale.z * rotateXYZ.m[2][1];
    num.m[2][2] = scale.z * rotateXYZ.m[2][2];
    num.m[2][3] = 0.0f;
    num.m[3][0] = translate.x;
    num.m[3][1] = translate.y;
    num.m[3][2] = translate.z;
    num.m[3][3] = 1.0f;
    return num;
}

Matrix4x4 MakeAffineMatrix(const Vector3& scale, const Vector4& rotate, const Vector3& translate)
{
    // S * R * T の順でアフィン行列を合成
    Matrix4x4 sc = MakeScaleMatrix(scale);
    Matrix4x4 rot = MakeRotateMatrix(rotate);
    Matrix4x4 trans = MakeTranslateMatrix(translate);
    return Multiply(Multiply(sc, rot), trans);
}

Matrix4x4 MakeOrthographicMatrix(float left, float top, float right, float bottom, float nearClip, float farClip)
{
    return { 2 / (right - left), 0, 0, 0,
        0, 2 / (top - bottom), 0, 0,
        0, 0, 1 / (farClip - nearClip), 0,
        (left + right) / (left - right), (top + bottom) / (bottom - top), nearClip / (nearClip - farClip), 1 };
}

Matrix4x4 MakePrespectiveFovMatrix(float fovY, float aspectRatio, float nearClip, float farClip)
{
    return { (1 / aspectRatio) * (1 / tanf(fovY / 2)), 0, 0, 0,
        0, (1 / tanf(fovY / 2)), 0, 0,
        0, 0, farClip / (farClip - nearClip), 1,
        0, 0, (-nearClip * farClip) / (farClip - nearClip), 0 };
}

Vector2 WorldToScreen(const Vector3& worldPos, Camera* camera)
{
    if (!camera) {
        return Vector2(0.0f, 0.0f);
    }

    // ビュープロジェクション行列でクリップ座標系へ変換
    const Matrix4x4& vp = camera->GetViewProjectionMatrix();
    float x = worldPos.x * vp.m[0][0] + worldPos.y * vp.m[1][0] + worldPos.z * vp.m[2][0] + vp.m[3][0];
    float y = worldPos.x * vp.m[0][1] + worldPos.y * vp.m[1][1] + worldPos.z * vp.m[2][1] + vp.m[3][1];
    float w = worldPos.x * vp.m[0][3] + worldPos.y * vp.m[1][3] + worldPos.z * vp.m[2][3] + vp.m[3][3];

    // カメラ背後の場合は原点付近を返して安全に抜ける
    if (w <= 0.0f) {
        return Vector2(0.0f, 0.0f);
    }

    // NDC座標からスクリーン座標へ変換
    float ndcX = x / w;
    float ndcY = y / w;
    return Vector2(
        (ndcX + 1.0f) * 0.5f * static_cast<float>(WinApp::kClientWidth),
        (1.0f - ndcY) * 0.5f * static_cast<float>(WinApp::kClientHeight));
}

OBB makeOBB(const Transform& tr, float size)
{
    OBB obb;
    obb.center = tr.translate;
    Matrix4x4 rotX = MakeRotateXMatrix(tr.rotate.x);
    Matrix4x4 rotY = MakeRotateYMatrix(tr.rotate.y);
    Matrix4x4 rotZ = MakeRotateZMatrix(tr.rotate.z);
    Matrix4x4 rotMat = Multiply(Multiply(rotY, rotX), rotZ);
    obb.orientations[0] = Normalize({ rotMat.m[0][0], rotMat.m[0][1], rotMat.m[0][2] });
    obb.orientations[1] = Normalize({ rotMat.m[1][0], rotMat.m[1][1], rotMat.m[1][2] });
    obb.orientations[2] = Normalize({ rotMat.m[2][0], rotMat.m[2][1], rotMat.m[2][2] });
    obb.size = { size * tr.scale.x, size * tr.scale.y, size * tr.scale.z };
    return obb;
}

// ============================================================================
// 衝突判定関数
// ============================================================================

bool IsCollision(const AABB& aabb, const Vector3& point)
{
    if ((aabb.min.x <= point.x && aabb.max.x >= point.x)
        && (aabb.min.y <= point.y && aabb.max.y >= point.y)
        && (aabb.min.z <= point.z && aabb.max.z >= point.z)) {
        return true;
    }
    return false;
}

// ============================================================================
// 演算子オーバーロード
// ============================================================================

Matrix4x4 operator*(const Matrix4x4& m1, const Matrix4x4& m2)
{
    return Multiply(m1, m2);
}

Vector3 operator*(const Vector3& m1, float m2)
{
    return Multiply(m1, m2);
}

Vector3& operator+=(Vector3& lhv, const Vector3& rhv)
{
    lhv.x += rhv.x;
    lhv.y += rhv.y;
    lhv.z += rhv.z;
    return lhv;
}

Vector3& operator-=(Vector3& lhv, const Vector3& rhv)
{
    lhv.x -= rhv.x;
    lhv.y -= rhv.y;
    lhv.z -= rhv.z;
    return lhv;
}

}
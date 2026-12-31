#pragma once
#include "../base/Math.h"
#include <d3d12.h>
#include <wrl.h>

namespace MyEngine {

/**
 * @brief パーティクル用メッシュ形状の基底インターフェースクラス
 *
 * 頂点バッファビューと頂点数を取得する共通インターフェースを定義する。
 */
class IParticleMesh {
public:
    // --- デストラクタ ---
    /// <summary>
    /// 仮想デストラクタ
    /// </summary>
    virtual ~IParticleMesh() = default;

    // --- Getter ---
    /// <summary>
    /// 頂点バッファビューを取得する
    /// </summary>
    /// <returns>頂点バッファビューへの参照</returns>
    virtual const D3D12_VERTEX_BUFFER_VIEW& GetVertexBufferView() const = 0;

    /// <summary>
    /// メッシュの頂点数を取得する
    /// </summary>
    /// <returns>頂点数</returns>
    virtual uint32_t GetVertexCount() const = 0;
};

/**
 * @brief パーティクル用の板ポリゴン（Plane）メッシュクラス
 */
class PlaneMesh : public IParticleMesh {
public:
    // --- コンストラクタ ---
    /// <summary>
    /// 板ポリゴンメッシュを生成する
    /// </summary>
    /// <param name="device">D3D12デバイス</param>
    PlaneMesh(ID3D12Device* device);

    // --- Getter ---
    /// <summary>
    /// 頂点バッファビューを取得する
    /// </summary>
    /// <returns>頂点バッファビューへの参照</returns>
    const D3D12_VERTEX_BUFFER_VIEW& GetVertexBufferView() const override { return vertexBufferView_; }

    /// <summary>
    /// メッシュの頂点数を取得する
    /// </summary>
    /// <returns>頂点数（6固定）</returns>
    uint32_t GetVertexCount() const override { return 6; }

private:
    // --- 頂点リソース ---
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView_ { };
};

/**
 * @brief パーティクル用のリング（Ring）メッシュクラス
 */
class RingMesh : public IParticleMesh {
public:
    // --- コンストラクタ ---
    /// <summary>
    /// リングメッシュを生成する
    /// </summary>
    /// <param name="device">D3D12デバイス</param>
    /// <param name="divide">円周の分割数</param>
    /// <param name="outerRadius">外径</param>
    /// <param name="innerRadius">内径</param>
    RingMesh(ID3D12Device* device, uint32_t divide = 32, float outerRadius = 1.0f, float innerRadius = 0.2f);

    // --- Getter ---
    /// <summary>
    /// 頂点バッファビューを取得する
    /// </summary>
    /// <returns>頂点バッファビューへの参照</returns>
    const D3D12_VERTEX_BUFFER_VIEW& GetVertexBufferView() const override { return vertexBufferView_; }

    /// <summary>
    /// メッシュの頂点数を取得する
    /// </summary>
    /// <returns>頂点数</returns>
    uint32_t GetVertexCount() const override { return vertexCount_; }

private:
    // --- 頂点リソース ---
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView_ { };
    uint32_t vertexCount_ = 0;
};

/**
 * @brief パーティクル用の円柱（Cylinder）メッシュクラス
 */
class CylinderMesh : public IParticleMesh {
public:
    // --- コンストラクタ ---
    /// <summary>
    /// 円柱メッシュを生成する
    /// </summary>
    /// <param name="device">D3D12デバイス</param>
    /// <param name="divide">円周の分割数</param>
    /// <param name="kTopRadius">上面半径</param>
    /// <param name="kBottomRadius">底面半径</param>
    /// <param name="kHeight">高さ</param>
    CylinderMesh(ID3D12Device* device, uint32_t divide = 32, float kTopRadius = 1.0f, float kBottomRadius = 1.0f, float kHeight = 3.0f);

    // --- Getter ---
    /// <summary>
    /// 頂点バッファビューを取得する
    /// </summary>
    /// <returns>頂点バッファビューへの参照</returns>
    const D3D12_VERTEX_BUFFER_VIEW& GetVertexBufferView() const override { return vertexBufferView_; }

    /// <summary>
    /// メッシュの頂点数を取得する
    /// </summary>
    /// <returns>頂点数</returns>
    uint32_t GetVertexCount() const override { return vertexCount_; }

private:
    // --- 頂点リソース ---
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView_ { };
    uint32_t vertexCount_ = 0;

    // --- UVパラメータ ---
    float vTop = 1.0f;
    float vBottom = 0.0f;
};

/**
 * @brief パーティクル用の球体（Sphere）メッシュクラス
 */
class SphereMesh : public IParticleMesh {
public:
    // --- コンストラクタ ---
    /// <summary>
    /// 球体メッシュを生成する
    /// </summary>
    /// <param name="device">D3D12デバイス</param>
    /// <param name="latDivide">緯度方向の分割数</param>
    /// <param name="longDivide">経度方向の分割数</param>
    /// <param name="radius">半径</param>
    SphereMesh(ID3D12Device* device, uint32_t latDivide = 16, uint32_t longDivide = 32, float radius = 1.0f);

    // --- Getter ---
    /// <summary>
    /// 頂点バッファビューを取得する
    /// </summary>
    /// <returns>頂点バッファビューへの参照</returns>
    const D3D12_VERTEX_BUFFER_VIEW& GetVertexBufferView() const override { return vertexBufferView_; }

    /// <summary>
    /// メッシュの頂点数を取得する
    /// </summary>
    /// <returns>頂点数</returns>
    uint32_t GetVertexCount() const override { return vertexCount_; }

private:
    // --- 頂点リソース ---
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView_ { };
    uint32_t vertexCount_ = 0;
};

/**
 * @brief パーティクル用のトーラス（Torus）メッシュクラス
 */
class TorusMesh : public IParticleMesh {
public:
    // --- コンストラクタ ---
    /// <summary>
    /// トーラスメッシュを生成する
    /// </summary>
    /// <param name="device">D3D12デバイス</param>
    /// <param name="tubularDivide">大円方向の分割数</param>
    /// <param name="radialDivide">断面円方向の分割数</param>
    /// <param name="majorRadius">大円半径</param>
    /// <param name="minorRadius">断面円半径</param>
    TorusMesh(ID3D12Device* device, uint32_t tubularDivide = 24, uint32_t radialDivide = 12, float majorRadius = 0.5f, float minorRadius = 0.2f);

    // --- Getter ---
    /// <summary>
    /// 頂点バッファビューを取得する
    /// </summary>
    /// <returns>頂点バッファビューへの参照</returns>
    const D3D12_VERTEX_BUFFER_VIEW& GetVertexBufferView() const override { return vertexBufferView_; }

    /// <summary>
    /// メッシュの頂点数を取得する
    /// </summary>
    /// <returns>頂点数</returns>
    uint32_t GetVertexCount() const override { return vertexCount_; }

private:
    // --- 頂点リソース ---
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView_ { };
    uint32_t vertexCount_ = 0;
};

/**
 * @brief パーティクル用の円錐（Cone）メッシュクラス
 */
class ConeMesh : public IParticleMesh {
public:
    // --- コンストラクタ ---
    /// <summary>
    /// 両面円錐メッシュを生成する
    /// </summary>
    /// <param name="device">D3D12デバイス</param>
    /// <param name="divide">円周の分割数</param>
    /// <param name="bottomRadius">底面半径</param>
    /// <param name="height">高さ</param>
    ConeMesh(ID3D12Device* device, uint32_t divide = 32, float bottomRadius = 1.0f, float height = 2.0f);

    // --- Getter ---
    /// <summary>
    /// 頂点バッファビューを取得する
    /// </summary>
    /// <returns>頂点バッファビューへの参照</returns>
    const D3D12_VERTEX_BUFFER_VIEW& GetVertexBufferView() const override { return vertexBufferView_; }

    /// <summary>
    /// メッシュの頂点数を取得する
    /// </summary>
    /// <returns>頂点数</returns>
    uint32_t GetVertexCount() const override { return vertexCount_; }

private:
    // --- 頂点リソース ---
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView_ { };
    uint32_t vertexCount_ = 0;
};

/**
 * @brief パーティクル用の半円錐（HalfCone）メッシュクラス
 */
class HalfConeMesh : public IParticleMesh {
public:
    // --- コンストラクタ ---
    /// <summary>
    /// 片面円錐メッシュを生成する
    /// </summary>
    /// <param name="device">D3D12デバイス</param>
    /// <param name="divide">円周の分割数</param>
    /// <param name="bottomRadius">底面半径</param>
    /// <param name="height">高さ</param>
    HalfConeMesh(ID3D12Device* device, uint32_t divide = 32, float bottomRadius = 1.0f, float height = 2.0f);

    // --- Getter ---
    /// <summary>
    /// 頂点バッファビューを取得する
    /// </summary>
    /// <returns>頂点バッファビューへの参照</returns>
    const D3D12_VERTEX_BUFFER_VIEW& GetVertexBufferView() const override { return vertexBufferView_; }

    /// <summary>
    /// メッシュの頂点数を取得する
    /// </summary>
    /// <returns>頂点数</returns>
    uint32_t GetVertexCount() const override { return vertexCount_; }

private:
    // --- 頂点リソース ---
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView_ { };
    uint32_t vertexCount_ = 0;
};

/**
 * @brief パーティクル用の線分（Line）メッシュクラス
 */
class LineMesh : public IParticleMesh {
public:
    // --- コンストラクタ ---
    /// <summary>
    /// 十字交差リボン型の線分メッシュを生成する
    /// </summary>
    /// <param name="device">D3D12デバイス</param>
    /// <param name="width">幅</param>
    /// <param name="length">長さ</param>
    LineMesh(ID3D12Device* device, float width = 0.05f, float length = 1.0f);

    // --- Getter ---
    /// <summary>
    /// 頂点バッファビューを取得する
    /// </summary>
    /// <returns>頂点バッファビューへの参照</returns>
    const D3D12_VERTEX_BUFFER_VIEW& GetVertexBufferView() const override { return vertexBufferView_; }

    /// <summary>
    /// メッシュの頂点数を取得する
    /// </summary>
    /// <returns>頂点数</returns>
    uint32_t GetVertexCount() const override { return vertexCount_; }

private:
    // --- 頂点リソース ---
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView_ { };
    uint32_t vertexCount_ = 0;
};

/**
 * @brief パーティクル用の直方体（Box）メッシュクラス
 */
class BoxMesh : public IParticleMesh {
public:
    // --- コンストラクタ ---
    /// <summary>
    /// 直方体メッシュを生成する
    /// </summary>
    /// <param name="device">D3D12デバイス</param>
    /// <param name="width">幅（X軸）</param>
    /// <param name="height">高さ（Y軸）</param>
    /// <param name="depth">奥行き（Z軸）</param>
    BoxMesh(ID3D12Device* device, float width = 1.0f, float height = 1.0f, float depth = 1.0f);

    // --- Getter ---
    /// <summary>
    /// 頂点バッファビューを取得する
    /// </summary>
    /// <returns>頂点バッファビューへの参照</returns>
    const D3D12_VERTEX_BUFFER_VIEW& GetVertexBufferView() const override { return vertexBufferView_; }

    /// <summary>
    /// メッシュの頂点数を取得する
    /// </summary>
    /// <returns>頂点数</returns>
    uint32_t GetVertexCount() const override { return vertexCount_; }

private:
    // --- 頂点リソース ---
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView_ { };
    uint32_t vertexCount_ = 0;
};
}
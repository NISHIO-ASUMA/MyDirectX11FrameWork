//=========================================================
//
// 物理のデバッグ描画処理 [ physics_debug_renderer.h ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// インクルードガード
//*********************************************************
#pragma once

//*********************************************************
// 前方宣言
//*********************************************************
class CShader;

//*********************************************************
// デバッグ描画の色
//*********************************************************
namespace PhysicsDebugColor
{
	const D3DXCOLOR Active = D3DXCOLOR(1.0f, 0.2f, 0.2f, 1.0f);		// 動いている ( 赤 )
	const D3DXCOLOR Sleep = D3DXCOLOR(0.3f, 0.5f, 1.0f, 1.0f);		// 眠っている ( 青 )
	const D3DXCOLOR Static = D3DXCOLOR(0.2f, 1.0f, 0.3f, 1.0f);		// 動かない ( 緑 )
	const D3DXCOLOR Trigger = D3DXCOLOR(1.0f, 0.9f, 0.2f, 1.0f);	// トリガー ( 黄 )
}

//*********************************************************
// 物理のデバッグ描画クラスを定義 ( 線をためて最後にまとめて描く )
//*********************************************************
class CPhysicsDebugRenderer final
{
public:

	HRESULT Init(ID3D11Device* pDevice);
	void Uninit(void);
	void Update(void);
	void Draw(void);

	void AddLine(const D3DXVECTOR3& start, const D3DXVECTOR3& end, const D3DXCOLOR& col);	// 線
	void AddBox(const D3DXMATRIX& mtx, const D3DXVECTOR3& halfSize, const D3DXCOLOR& col);	// 箱
	void AddSphere(const D3DXMATRIX& mtx, float fRadius, const D3DXCOLOR& col);				// 球
	void AddCapsule(const D3DXMATRIX& mtx, float fRadius, float fHalfHeight, const D3DXCOLOR& col);	// カプセル

	bool IsVisible(void) const { return m_isVisible; }			// 表示するか
	void SetVisible(bool isVisible) { m_isVisible = isVisible; }	// 表示の設定

	static CPhysicsDebugRenderer* GetInstance(void)
	{
		static CPhysicsDebugRenderer Instance;
		return &Instance;
	}

private:

	CPhysicsDebugRenderer();
	~CPhysicsDebugRenderer();

	// コピー禁止
	CPhysicsDebugRenderer(const CPhysicsDebugRenderer&) = delete;
	CPhysicsDebugRenderer& operator=(const CPhysicsDebugRenderer&) = delete;

	HRESULT CreateVertexBuffer(UINT nNumVertex);

	// 円 ( 中心 + 軸2本で決まる面に描く。fStart～fEnd は角度 )
	void AddArc(const D3DXMATRIX& mtx, const D3DXVECTOR3& center, const D3DXVECTOR3& axis1, const D3DXVECTOR3& axis2,
		float fRadius, float fStart, float fEnd, const D3DXCOLOR& col);

	static constexpr UINT INIT_VERTEX = 8192;	// 最初に確保する頂点数
	static constexpr int CIRCLE_DIVISION = 24;	// 円の分割数

	ID3D11Device* m_pDevice;					// デバイス
	std::unique_ptr<CShader> m_pShader;			// 線用シェーダー
	ComPtr<ID3D11Buffer> m_pVtxBuffer;			// 頂点バッファ
	ComPtr<ID3D11Buffer> m_pWorldBuffer;		// 単位行列の定数バッファ
	UINT m_nCapacity;							// 頂点バッファの大きさ
	std::vector<VERTEX_3D> m_vertices;			// ためた線
	bool m_isVisible;							// 表示するか
};

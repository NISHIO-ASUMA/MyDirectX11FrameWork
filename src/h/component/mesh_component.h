//=========================================================
//
// メッシュの土台コンポーネント [ mesh_component.h ]
// Author : Asuma Nishio
//
// NOTE : 頂点・インデックスバッファを作って描く共通部分
//        派生クラスは BuildMesh で形の頂点を作るだけでよい
//        GetComponent は型そのままで探すので 派生クラスの型で取得すること
//
//=========================================================

//*********************************************************
// インクルードガード
//*********************************************************
#pragma once

//*********************************************************
// インクルードファイル
//*********************************************************
#include "component/component.h"
#include "component/mesh_config.h"

//*********************************************************
// 前方宣言
//*********************************************************
class CTransformComponent;
struct ColliderShape;

//*********************************************************
// メッシュの土台コンポーネントクラスを定義
//*********************************************************
class CMeshComponent : public CComponent
{
public:

	/// <summary>
	/// コンストラクタ
	/// </summary>
	/// <param name="desc">メッシュ共通の設定</param>
	explicit CMeshComponent(const Mesh::Desc& desc = Mesh::Desc());
	~CMeshComponent() override;

	HRESULT Init(void) override;
	void Uninit(void) override;
	void Update(void) override;
	void Draw(void) override;

	void SetColor(const D3DXCOLOR& col) { m_desc.col = col; }							// 色の設定
	void SetEmissive(const D3DXCOLOR& emissive) { m_desc.emissive = emissive; }		// 自己発光色の設定
	void SetTexture(const char* pFileName);											// テクスチャの設定
	void SetTexRepeat(const D3DXVECTOR2& repeat) { m_desc.texRepeat = repeat; RequestRebuild(); }	// テクスチャの繰り返し回数の設定
	void SetFace(Mesh::FACE face) { m_desc.face = face; RequestRebuild(); }			// 見える面の設定
	void SetBlend(CRenderer::BLEND blend) { m_desc.blend = blend; }					// ブレンドの設定
	void SetDepth(CRenderer::DEPTH depth) { m_desc.depth = depth; }					// 深度の設定
	void SetGlow(bool isGlow) { m_desc.isGlow = isGlow; }								// 光るシェーダーで描くか
	void SetUVScroll(const D3DXVECTOR2& scroll) { m_desc.uvScroll = scroll; }			// 1フレームに流す UV の設定
	void SetUVOffset(const D3DXVECTOR2& offset) { m_uvOffset = offset; }				// UV のずれを直接決める
	void SetEdgeFade(const D3DXVECTOR4& fade) { m_desc.edgeFade = fade; }				// 端をぼかす幅の設定
	void SetIntensity(float fIntensity) { m_desc.fIntensity = fIntensity; }			// 明るさの倍率の設定
	void RequestRebuild(void) { m_isRebuild = true; }								// 次の描画で形を作り直す
	HRESULT ApplyRebuild(void) { return m_isRebuild ? Rebuild() : S_OK; }			// 作り直しをすぐ反映
	virtual ColliderShape CreateColliderShape(void);											// 今の形で三角形の当たり判定の形を作る

	const Mesh::Desc& GetDesc(void) const { return m_desc; }					// 設定の取得
	const std::vector<VERTEX_3D>& GetVertices(void) const { return m_vtx; }		// 頂点の取得 ( ローカル座標 )
	const std::vector<UINT>& GetIndices(void) const { return m_idx; }			// インデックスの取得
	int GetNumPolygon(void) const { return static_cast<int>(m_idx.size() / 3); }	// ポリゴン数の取得

protected:

	/// <summary>
	/// 形の頂点とインデックスを作る
	/// </summary>
	/// <param name="outVtx">頂点</param>
	/// <param name="outIdx">インデックス</param>
	virtual void BuildMesh(std::vector<VERTEX_3D>& outVtx, std::vector<UINT>& outIdx) = 0;

	/// <summary>
	/// 三角形から法線を計算する
	/// </summary>
	static void CalcNormal(std::vector<VERTEX_3D>& vtx, const std::vector<UINT>& idx);

	virtual void SetShaderLit(CRenderer* pRenderer);	// ライトありのシェーダーを準備

private:

	HRESULT Rebuild(void);		// 形を作り直してバッファへ入れる
	void ApplyDesc(void);		// 見える面・UV の繰り返し・色を頂点へ反映
	void SetShaderGlow(CRenderer* pRenderer);	// 光るシェーダーを準備

	//*************************
	// 光るメッシュの定数バッファ ( mesh_effect3d.hlsl と合わせる )
	//*************************
	struct EffectBuffer
	{
		D3DXCOLOR col;			// 全体に掛ける色
		D3DXVECTOR4 edgeFade;	// 端をぼかす幅
		D3DXVECTOR2 uvOffset;	// UV のずれ
		D3DXVECTOR2 texRepeat;	// テクスチャの繰り返し回数
		float fIntensity;		// 明るさの倍率
		float fAlphaClip;		// 描かない透明度
		float fPadding[2];		// 16バイトに合わせる
	};

	ComPtr<ID3D11Buffer> m_pVtxBuffer;		// 頂点バッファ
	ComPtr<ID3D11Buffer> m_pIdxBuffer;		// インデックスバッファ
	ComPtr<ID3D11Buffer> m_pWorldBuffer;	// ワールド行列の定数バッファ
	ComPtr<ID3D11Buffer> m_pEffectBuffer;	// 光るメッシュの定数バッファ
	D3DXVECTOR2 m_uvOffset;					// 流した UV のずれ
	std::vector<VERTEX_3D> m_vtx;			// 頂点 ( 当たり判定でも使う )
	std::vector<UINT> m_idx;				// インデックス
	UINT m_nVtxCapacity;					// 頂点バッファに入る数
	UINT m_nIdxCapacity;					// インデックスバッファに入る数
	Mesh::Desc m_desc;						// 設定
	int m_nTexIdx;							// テクスチャ番号
	bool m_isRebuild;						// 形を作り直すか
	CTransformComponent* m_pTransform;		// 空間情報
};

//=========================================================
//
// 3Dポリゴンに関するコンポーネント [ polygon_3d_component.h ]
// Author : Asuma Nishio
//
// NOTE : XZ平面 ( 床 ) の四角形 / 壁にする場合はトランスフォームで回転させる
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

//*********************************************************
// 3Dポリゴンコンポーネントクラスを定義
//*********************************************************
class CPolygon3DComponent : public CComponent
{
public:

	/// <summary>
	/// コンストラクタ
	/// </summary>
	/// <param name="size">大きさ</param>
	/// <param name="col">色</param>
	/// <param name="pTexName">テクスチャのファイル名</param>
	CPolygon3DComponent(const D3DXVECTOR2& size = D3DXVECTOR2(100.0f, 100.0f), const D3DXCOLOR& col = COLOR_WHITE, const char* pTexName = nullptr);
	~CPolygon3DComponent() override;

	HRESULT Init(void) override;
	void Uninit(void) override;
	void Update(void) override;
	void Draw(void) override;

	void SetSize(const D3DXVECTOR2& size) { m_size = size; m_isDirty = true; }	// 大きさの設定
	void SetColor(const D3DXCOLOR& col) { m_col = col; m_isDirty = true; }		// 色の設定
	void SetTexture(const char* pFileName);										// テクスチャの設定
	void SetTexIdx(int nIdx) { m_nTexIdx = nIdx; }								// テクスチャの設定

	const D3DXVECTOR2& GetSize(void) const { return m_size; }	// 大きさの取得
	const D3DXCOLOR& GetColor(void) const { return m_col; }		// 色の取得
	int GetTexIdx(void) const { return m_nTexIdx; }				// テクスチャ番号の取得

private:

	void SetVertex(VERTEX_3D* pVtx) const;	// 頂点情報の作成

	ComPtr<ID3D11Buffer> m_pVtxBuffer;		// 頂点バッファ
	ComPtr<ID3D11Buffer> m_pWorldBuffer;	// ワールド行列の定数バッファ
	D3DXVECTOR2 m_size;						// 大きさ
	D3DXCOLOR m_col;						// 色
	std::string m_texName;					// テクスチャのファイル名
	int m_nTexIdx;							// テクスチャ番号
	bool m_isDirty;							// 頂点を作り直すか
};

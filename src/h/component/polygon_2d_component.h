//=========================================================
//
// 2Dポリゴンに関するコンポーネント [ polygon_2d_component.h ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// インクルードガード
//*********************************************************
#pragma once

//*********************************************************
// インクルードファイル
//*********************************************************
#include <functional>
#include "component/component.h"

//*********************************************************
// 前方宣言
//*********************************************************
class CShader;

//*********************************************************
// 2Dポリゴンコンポーネントクラスを定義
//*********************************************************
class CPolygon2DComponent : public CComponent
{
public:

	/// <summary>
	/// 生成処理
	/// </summary>
	/// <param name="size">大きさ</param>
	/// <param name="col">色</param>
	/// <param name="pTexName">テクスチャのファイル名</param>
	CPolygon2DComponent(const D3DXVECTOR2& size = D3DXVECTOR2(10.0f, 10.0f), const D3DXCOLOR& col = COLOR_WHITE, const char* pTexName = nullptr);
	~CPolygon2DComponent() override;

	HRESULT Init(void) override;
	void Uninit(void) override;
	void Update(void) override;
	void Draw(void) override;

	void SetSize(const D3DXVECTOR2& size) { m_size = size; m_isDirty = true; }	// 大きさの設定
	void SetColor(const D3DXCOLOR& col) { m_col = col; m_isDirty = true; }		// 色の設定
	void SetTexture(const char* pFileName);										// テクスチャの設定
	void SetTexIdx(int nIdx) { m_nTexIdx = nIdx; }								// テクスチャの設定

	/// <summary>
	/// ファイルの画像の代わりに、描画した画像などを直接貼る
	/// </summary>
	/// <param name="pSRV">貼る画像 ( nullptr でファイルの画像に戻す )</param>
	void SetTextureView(ID3D11ShaderResourceView* pSRV) { m_pTextureView = pSRV; }

	void SetShader(CShader* pShader) { m_pShader = pShader; }	// 描くシェーダーの設定 ( nullptr で普通の 2D シェーダー )
	CShader* GetShader(void) const { return m_pShader; }		// 描くシェーダーの取得 ( 決めていなければ nullptr )

	/// <summary>
	/// 描く直前に呼ぶ処理を決める ( 自分のシェーダーに値を渡したい時に使う )
	/// </summary>
	/// <param name="func">呼ぶ処理 ( nullptr で無し )</param>
	void SetOnDraw(std::function<void(ID3D11DeviceContext*)> func) { m_onDraw = std::move(func); }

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
	ComPtr<ID3D11ShaderResourceView> m_pTextureView;	// 直接貼る画像 ( 無ければファイルの画像 )
	CShader* m_pShader;						// 描くシェーダー ( 無ければ普通の 2D シェーダー )
	std::function<void(ID3D11DeviceContext*)> m_onDraw;	// 描く直前に呼ぶ処理
};

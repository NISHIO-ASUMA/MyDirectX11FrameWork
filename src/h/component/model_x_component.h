//=========================================================
//
// Xファイルモデルコンポーネント処理 [ model_x_component.h ]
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
#include "component/component.h"

//*********************************************************
// Xファイルモデルコンポーネントクラスを定義
//*********************************************************
class CModelXComponent : public CComponent
{
public:

	/// <summary>
	/// コンストラクタ
	/// </summary>
	/// <param name="pModelName">モデルのファイル名</param>
	/// <param name="col">モデル全体に掛ける色</param>
	CModelXComponent(const char* pModelName, const D3DXCOLOR& col = COLOR_WHITE);
	~CModelXComponent() override;

	HRESULT Init(void) override;
	void Uninit(void) override;
	void Update(void) override;
	void Draw(void) override;

	void SetModel(const char* pModelName);					// モデルの設定
	void SetModelIdx(int nIdx) { m_nModelIdx = nIdx; }		// モデルの設定
	void SetColor(const D3DXCOLOR& col) { m_col = col; }	// 色の設定

	int GetModelIdx(void) const { return m_nModelIdx; }		// モデル番号の取得
	const D3DXCOLOR& GetColor(void) const { return m_col; }	// 色の取得
	D3DXVECTOR3 GetSize(void) const;						// モデルの大きさの取得

private:

	ComPtr<ID3D11Buffer> m_pWorldBuffer;	// ワールド行列の定数バッファ
	std::string m_modelName;				// モデルのファイル名
	D3DXCOLOR m_col;						// モデル全体に掛ける色
	int m_nModelIdx;						// モデル番号
};

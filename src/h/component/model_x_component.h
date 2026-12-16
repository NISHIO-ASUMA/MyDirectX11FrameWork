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
// 前方宣言
//*********************************************************
class CTransformComponent;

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
	/// <param name="isInstancing">true ならインスタンシングでまとめて描く</param>
	CModelXComponent(const char* pModelName, const D3DXCOLOR& col = COLOR_WHITE, bool isInstancing = false);
	~CModelXComponent() override;

	HRESULT Init(void) override;
	void Uninit(void) override;
	void Update(void) override;
	void Draw(void) override;

	void SetModel(const char* pModelName);					// モデルの設定
	void SetModelIdx(int nIdx) { m_nModelIdx = nIdx; }		// モデルの設定
	void SetColor(const D3DXCOLOR& col) { m_col = col; }	// 色の設定
	void SetInstancing(bool isInstancing) { m_isInstancing = isInstancing; }	// インスタンシングで描くかの設定

	int GetModelIdx(void) const { return m_nModelIdx; }		// モデル番号の取得
	const D3DXCOLOR& GetColor(void) const { return m_col; }	// 色の取得
	D3DXVECTOR3 GetSize(void) const;						// モデルの大きさの取得
	bool IsInstancing(void) const { return m_isInstancing; }	// インスタンシングで描くか

private:

	ComPtr<ID3D11Buffer> m_pWorldBuffer;	// ワールド行列の定数バッファ
	std::string m_modelName;				// モデルのファイル名
	D3DXCOLOR m_col;						// モデル全体に掛ける色
	int m_nModelIdx;						// モデル番号
	bool m_isInstancing;					// インスタンシングで描くか
	CTransformComponent* m_pTransform;		// 持ち主の空間情報 ( 毎回探さないように覚えておく )
};

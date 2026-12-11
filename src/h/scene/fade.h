//=========================================================
//
// フェード処理 [ fade.h ]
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
#include <memory>

//*********************************************************
// 前方宣言
//*********************************************************
class CScene;

//*********************************************************
// フェードクラスを定義
//*********************************************************
class CFade final
{
public:

	//**********************
	// フェード状態
	//**********************
	enum FADE
	{
		FADE_NONE,	// 何もない
		FADE_IN,	// フェードイン
		FADE_OUT,	// フェードアウト
		FADE_MAX
	};

	CFade();
	~CFade();

	HRESULT Init(ID3D11Device* pDevice);
	void Uninit(void);
	void Update(void);
	void Draw(void);

	/// <summary>
	/// フェードアウトしてシーンを切り替える
	/// </summary>
	/// <param name="pNewScene">次のシーン</param>
	void SetFade(std::unique_ptr<CScene> pNewScene);

	FADE GetFade(void) const { return m_fade; }

private:

	void SetVertex(VERTEX_3D* pVtx) const;

	static constexpr float AlphaFade = 0.025f;	// 1フレームで変化するα値

	ComPtr<ID3D11Buffer> m_pVtxBuffer;		// 頂点バッファ
	ComPtr<ID3D11Buffer> m_pWorldBuffer;	// ワールド行列の定数バッファ
	D3DXCOLOR m_col;						// フェードの色
	FADE m_fade;							// フェードの状態
	bool m_isDirty;							// 頂点の更新が必要か
	std::unique_ptr<CScene> m_pScene;		// 次のシーン
};

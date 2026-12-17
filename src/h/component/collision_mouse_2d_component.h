//=========================================================
//
// マウスと2Dポリゴンの当たり判定処理 [ collision_mouse_2d_component.h ]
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
#include "utility/tween.h"

//*********************************************************
// 前方宣言
//*********************************************************
class CTransformComponent;
class CPolygon2DComponent;
class CUIColorAnimComponent;
class CUIScaleAnimComponent;

//*********************************************************
// マウスと2Dポリゴンの当たり判定コンポーネントクラスを定義
//*********************************************************
class CCollisionMouse2DComponent : public CComponent
{
public:

	using Callback = std::function<void(void)>;	// 呼ばれる処理

	CCollisionMouse2DComponent();
	~CCollisionMouse2DComponent() override;

	HRESULT Init(void) override;
	void Uninit(void) override;
	void Update(void) override;

	// イベント関数を追加する
	void SetOnClick(const Callback& callback) { m_onClick = callback; }	// クリックした時の処理
	void SetOnEnter(const Callback& callback) { m_onEnter = callback; }	// カーソルが乗った時の処理
	void SetOnExit(const Callback& callback) { m_onExit = callback; }		// カーソルが外れた時の処理

	/// <summary>
	/// カーソルが乗っている間の色 ( 外れると呼んだ時の色に戻る )
	/// </summary>
	/// <param name="col">乗っている間の色</param>
	/// <param name="nFrame">変わるまでのフレーム数 ( 0 ですぐ変わる )</param>
	void SetHoverColor(const D3DXCOLOR& col, int nFrame = 0);

	/// <summary>
	/// カーソルが乗っている間の拡大率 ( 外れると呼んだ時の拡大率に戻る )
	/// </summary>
	/// <param name="scale">乗っている間の拡大率</param>
	/// <param name="nFrame">変わるまでのフレーム数</param>
	/// <param name="ease">イージング</param>
	void SetHoverScale(const D3DXVECTOR2& scale, int nFrame = 8, Tween::EASE ease = Tween::EASE_OUT_BACK);

	void SetButton(int nButton) { m_nButton = nButton; }			// 判定するボタン
	void SetHitSize(const D3DXVECTOR2& size) { m_hitSize = size; }	// 当たりの大きさ
	void SetEnable(bool isEnable);									// 判定するか

	bool IsHover(void) const { return m_isHover; }	// カーソルが乗っているか
	bool IsEnter(void) const { return m_isEnter; }	// このフレームで乗ったか
	bool IsExit(void) const { return m_isExit; }	// このフレームで外れたか
	bool IsClick(void) const { return m_isClick; }	// このフレームでクリックしたか
	bool IsPress(void) const { return m_isPress; }	// 乗ったまま押しているか
	bool IsEnable(void) const { return m_isEnable; }	// 判定しているか

private:

	bool IsHit(const D3DXVECTOR2& mousePos) const;	// カーソルがポリゴンの中か
	void ChangeHover(bool isHover);				// 乗った・外れたの切り替え
	void ApplyHoverColor(bool isHover);			// 乗った・外れた時の色
	void ApplyHoverScale(bool isHover);			// 乗った・外れた時の拡大率

	CTransformComponent* m_pTransform;	// 持ち主の空間情報
	CPolygon2DComponent* m_pPolygon;	// 持ち主の2Dポリゴン
	CUIColorAnimComponent* m_pColorAnim;	// 色をすっと変える ( SetHoverColor でフレーム数を決めた時 )
	CUIScaleAnimComponent* m_pScaleAnim;	// 拡大率を変える ( SetHoverScale を呼んだ時 )
	Callback m_onClick;					// クリックした時の処理
	Callback m_onEnter;					// カーソルが乗った時の処理
	Callback m_onExit;					// カーソルが外れた時の処理
	D3DXCOLOR m_hoverCol;				// 乗っている間の色
	D3DXCOLOR m_baseCol;				// 元の色
	D3DXVECTOR2 m_hoverScale;			// 乗っている間の拡大率
	D3DXVECTOR2 m_baseScale;			// 元の拡大率
	int m_nColorFrame;					// 色が変わるまでのフレーム数
	int m_nScaleFrame;					// 拡大率が変わるまでのフレーム数
	Tween::EASE m_scaleEase;			// 拡大率のイージング
	D3DXVECTOR2 m_hitSize;				// 当たりの大きさ
	int m_nButton;						// 判定するボタン
	bool m_isUseHoverColor;				// 乗っている間に色を変えるか
	bool m_isUseHoverScale;				// 乗っている間に拡大率を変えるか
	bool m_isEnable;					// 判定するか
	bool m_isHover;						// カーソルが乗っているか
	bool m_isEnter;						// このフレームで乗ったか
	bool m_isExit;						// このフレームで外れたか
	bool m_isClick;						// このフレームでクリックしたか
	bool m_isPress;						// 乗ったまま押しているか
};
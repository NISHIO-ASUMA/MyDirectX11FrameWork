//=========================================================
//
// コンボのコンポーネント [ combo_component.h ]
// Author : Asuma Nishio
//
// NOTE : 1撃ごとの設定 ( Attack ) を並べて渡すと、ボタンを押すたびに次の攻撃へつながる
//        流れ : 振りかぶり ( 踏み込む ) → 当たり判定 → 回避できる → 次へ移れる → 動ける
//        早めに押したボタンは覚えておいて、次へ移れるようになったらすぐ出す ( 先行入力 )
//        時間は全部モーションのフレームで見るので、ヒットストップで止まってもずれない
//
//=========================================================

//*********************************************************
// インクルードガード
//*********************************************************
#pragma once

//*********************************************************
// インクルードファイル
//*********************************************************
#include <vector>
#include "component/component.h"

//*********************************************************
// 前方宣言
//*********************************************************
class CCharacterComponent;
class CMotionComponent;
class CPlayerComponent;
class CTransformComponent;
class CWeaponHitComponent;

//*********************************************************
// コンボのコンポーネントクラスを定義
//*********************************************************
class CComboComponent : public CComponent
{
public:

	//*************************
	// 1撃の設定 ( 時間は全部、モーションの何フレーム目か )
	//*************************
	struct Attack
	{
		int nMotion = 0;		// モーション番号 ( ループしない物 )
		int nStart = 0;			// モーションを何フレーム目から始めるか ( 前の攻撃とつながる時に、止まっている所を飛ばす )
		int nHitStart = 0;		// 当たり判定と軌跡の始まり
		int nHitEnd = 0;		// 当たり判定と軌跡の終わり
		int nHitInterval = 0;	// 同じ相手にまた当たるまでの時間 ( 0 で1回だけ。1つのモーションで何回も斬る時に使う )
		int nMoveStart = 0;		// 踏み込みの始まり
		int nMoveEnd = 0;		// 踏み込みの終わり
		float fMove = 0.0f;		// 踏み込む距離 ( 0 で動かない。ロックオン中は敵の手前で止まる )
		int nInputStart = 0;	// 次の攻撃のボタンを受け付け始める ( これより前に押しても覚えない )
		int nDodge = 0;			// ここから回避できる ( それより前に押した回避も覚えていて、ここで出る )
		int nCancel = 0;		// ここから次の攻撃へ移れる
		int nEnd = 0;			// ここから動ける ( 次を押さなかった時 )
		int nNext = -1;			// 次の攻撃の番号 ( -1 で終わり )
		int nHitStop = 2;		// 当たった時に止まる時間 ( 長いほど重く感じる )
		float fPower = 1.0f;	// 軌跡と、当たった時の演出の強さ ( 1.5 以上で重い攻撃の演出になる )
	};

	explicit CComboComponent(const std::vector<Attack>& attacks);
	~CComboComponent() override;

	HRESULT Init(void) override;
	void Uninit(void) override;
	void Update(void) override;

	/// <summary>
	/// 攻撃ボタンが押された時に呼ぶ ( 攻撃中なら次の攻撃の予約になる )
	/// </summary>
	/// <returns>受け付けたか</returns>
	bool Input(void);

	bool IsActive(void) const { return m_nIdx >= 0; }	// 攻撃中か
	bool IsReserve(void) const { return m_isReserve; }	// 次の攻撃を予約しているか
	int GetIndex(void) const { return m_nIdx; }			// 今の攻撃の番号 ( 攻撃していなければ -1 )
	const Attack* GetAttack(void) const { return IsActive() ? &m_attacks[m_nIdx] : nullptr; }	// 今の攻撃の設定 ( 攻撃していなければ nullptr )
	int GetFrame(void) const;							// 今の攻撃のフレーム ( 時間の調整用 )

private:

	//*************************
	// 定数構造体宣言
	//*************************
	struct Config
	{
		static constexpr int BLEND_FRAME = 3;	// モーションを切り替える時のブレンド
		static constexpr float STOP_RANGE = 55.0f;	// ロックオン中の踏み込みは、敵の中心からこの距離で止まる
	};

	void StartAttack(int nIdx);					// 攻撃を出す
	void StartHit(const Attack& attack);		// 当たり判定と軌跡を出す
	void TurnToInput(void);						// 入力の方を向く ( ロックオンしていない時 )
	void StartStep(const Attack& attack);		// 踏み込みを始める
	void UpdateStep(const Attack& attack, int nFrame);	// 踏み込む
	void Reset(void);							// 攻撃していない状態に戻す

	std::vector<Attack> m_attacks;		// 1撃ごとの設定
	CPlayerComponent* m_pPlayer;		// 動けなくする相手
	CCharacterComponent* m_pCharacter;	// 踏み込みで動かすキャラクター
	CTransformComponent* m_pTransform;	// 空間情報
	CMotionComponent* m_pMotion;		// モーション
	CWeaponHitComponent* m_pWeaponHit;	// 武器の当たり判定 ( 無くても動く )
	D3DXVECTOR3 m_stepDir;				// 踏み込む向き
	float m_fStep;						// 踏み込む距離
	int m_nIdx;							// 今の攻撃の番号 ( -1 で攻撃していない )
	bool m_isHit;						// 今の攻撃の当たり判定をもう出したか
	bool m_isStep;						// 今の攻撃の踏み込みをもう始めたか
	bool m_isReserve;					// 次の攻撃を予約しているか
};

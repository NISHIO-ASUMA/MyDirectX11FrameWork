//=========================================================
//
// モーションコンポーネント処理 [ motion_component.h ]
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
#include <algorithm>
#include "component/component.h"
#include "core/motion_load.h"

//*********************************************************
// 前方宣言
//*********************************************************
class CTransformComponent;

//*********************************************************
// モーションコンポーネントクラスを定義
//*********************************************************
class CMotionComponent : public CComponent
{
public:

	/// <summary>
	/// コンストラクタ
	/// </summary>
	/// <param name="pMotionFile">モーションファイル名</param>
	CMotionComponent(const char* pMotionFile);
	~CMotionComponent() override;

	HRESULT Init(void) override;
	void Uninit(void) override;
	void Update(void) override;
	void UpdateSlow(float fRate) override;

	/// <summary>
	/// モーションの切り替え
	/// </summary>
	/// <param name="nType">モーション番号</param>
	/// <param name="nBlendFrame">今の姿勢から何フレームかけて切り替えるか</param>
	/// <param name="isRestart">同じモーションでも最初からやり直すか</param>
	void SetMotion(int nType, int nBlendFrame = 0, bool isRestart = false);

	void SkipFrame(int nFrame);		// 今のモーションを決めたフレーム数だけ先へ進める ( 振りかぶりを飛ばす時など )

	void SetLoop(bool isLoop) { m_isLoop = isLoop; }	// ループの上書き
	void SetPause(bool isPause) { m_isPause = isPause; }	// 一時停止
	void SetPlaySpeed(float fSpeed) { m_fPlaySpeed = (std::max)(fSpeed, 0.0f); }	// 再生の速さ ( 1 で普通、2 で2倍。別のモーションに切り替わると 1 に戻る )

	/// <summary>
	/// 今のモーションの経過フレームが範囲内か ( 攻撃判定のタイミングなど )
	/// </summary>
	/// <param name="nStart">開始フレーム</param>
	/// <param name="nEnd">終了フレーム</param>
	bool CheckFrame(int nStart, int nEnd) const;

	int GetMotionType(void) const { return m_nType; }		// 今のモーション番号
	int GetMotionCount(void) const;							// モーションの数
	int GetKey(void) const { return m_nKey; }				// 今のキー番号
	int GetFrame(void) const { return m_nFrame; }			// モーション開始からの経過フレーム
	int GetTotalFrame(void) const;							// 今のモーションの全体のフレーム数
	bool IsFinish(void) const { return m_isFinish; }		// 最後まで再生したか
	bool IsBlend(void) const { return m_nBlendFrame > 0; }	// ブレンド中か
	bool IsLoop(void) const { return m_isLoop; }			// ループするか
	float GetPlaySpeed(void) const { return m_fPlaySpeed; }	// 再生の速さ

	int GetPartCount(void) const { return static_cast<int>(m_parts.size()); }	// パーツの数
	CGameObject* GetPart(int nIdx) const;									// パーツのオブジェクト
	CGameObject* GetPartByType(CMotionLoad::PARTTYPE type) const;			// 種類からパーツを探す

private:

	//*************************
	// パーツ1つ分の姿勢
	//*************************
	struct POSE
	{
		D3DXVECTOR3 pos;	// 位置
		D3DXVECTOR3 rot;	// 向き
	};

	//*************************
	// パーツ
	//*************************
	struct PART
	{
		CGameObject* pObject;				// パーツのオブジェクト
		CTransformComponent* pTransform;	// パーツの空間情報
	};

	HRESULT CreateParts(void);								// パーツの生成
	void CalcPose(std::vector<POSE>& outPose) const;		// 今のキーから姿勢を計算
	void CalcBlendPose(std::vector<POSE>& outPose) const;	// ブレンドも入れた姿勢を計算
	void ApplyPose(const std::vector<POSE>& pose);			// パーツへ反映
	void AdvanceFrame(void);								// フレームを進める

	std::string m_fileName;			// モーションファイル名
	int m_nMotionIdx;				// モーション管理の番号
	std::vector<PART> m_parts;		// パーツ
	std::vector<POSE> m_pose;		// 今の姿勢
	std::vector<POSE> m_blendFrom;	// ブレンド開始時の姿勢
	std::vector<POSE> m_calcPose;	// 計算用
	std::vector<POSE> m_slowPose;	// 時間を遅くしている間の、途中の姿勢

	int m_nType;			// 今のモーション番号
	int m_nKey;				// 今のキー番号
	int m_nCounter;			// キー内の経過フレーム
	int m_nFrame;			// モーション開始からの経過フレーム
	int m_nBlendFrame;		// ブレンドにかけるフレーム数 ( 0 でブレンド無し )
	int m_nBlendCounter;	// ブレンドの経過フレーム
	float m_fPlaySpeed;		// 再生の速さ
	float m_fSubFrame;		// 次のフレームまでの途中 ( 0～1。再生の速さが 1 でない時に使う )
	bool m_isLoop;			// ループするか
	bool m_isFinish;		// 最後まで再生したか
	bool m_isPause;			// 一時停止中か
};

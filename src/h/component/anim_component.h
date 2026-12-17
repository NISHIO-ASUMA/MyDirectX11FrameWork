//=========================================================
//
// アニメーションコンポーネントの共通部分 [ anim_component.h ]
// Author : Asuma Nishio
//
// NOTE : 再生・停止などの操作をまとめたテンプレートの元クラス
//        派生クラスは「今の値の読み取り」と「値の書き込み」だけを作る
//
//=========================================================

//*********************************************************
// インクルードガード
//*********************************************************
#pragma once

//*********************************************************
// インクルードファイル
//*********************************************************
#include <cmath>
#include "component/component.h"
#include "utility/tween.h"

//*********************************************************
// アニメーションで使う計算
//*********************************************************
namespace AnimHelper
{
	// 角度を -π～π に収める
	inline float NormalAngle(float fAngle)
	{
		while (fAngle > D3DX_PI) fAngle -= D3DX_PI * 2.0f;
		while (fAngle < -D3DX_PI) fAngle += D3DX_PI * 2.0f;
		return fAngle;
	}

	// クォータニオンから角度 ( x:ピッチ y:ヨー z:ロール。D3DXQuaternionRotationYawPitchRoll の逆 )
	inline D3DXVECTOR3 QuaternionToEuler(const D3DXQUATERNION& quat)
	{
		D3DXMATRIX mtx;
		D3DXMatrixRotationQuaternion(&mtx, &quat);

		const float fSinPitch = (std::max)(-1.0f, (std::min)(1.0f, -mtx.m[2][1]));
		return D3DXVECTOR3(
			asinf(fSinPitch),
			atan2f(mtx.m[2][0], mtx.m[2][2]),
			atan2f(mtx.m[0][1], mtx.m[1][1]));
	}
}

//*********************************************************
// アニメーションコンポーネントの元クラスを定義
//*********************************************************
template<class T>
class CAnimComponent : public CComponent
{
public:

	CAnimComponent() : CComponent(), m_tween()
	{
		// 空間情報の行列を作る前に値を入れる
		SetPriority(PRIORITY_PRETRANSFORM);
	}
	~CAnimComponent() override {}

	void Uninit(void) override { m_tween.Stop(); }

	void Update(void) override
	{
		// 再生中・待ち中だけ書き込む
		if (m_tween.Update()) Apply(m_tween.GetValue());
	}

	//*************************
	// 再生
	//*************************

	// 今の値から目標へ
	void PlayTo(const T& to, int nFrame, Tween::EASE ease = Tween::EASE_LINEAR) { PlayTo(to, MakeSetting(nFrame, ease)); }
	void PlayTo(const T& to, const Tween::Setting& setting)
	{
		const T now = GetCurrent();
		Start(now, AdjustTo(now, to), setting);
	}

	// 開始と目標を決めて ( 開始の値にすぐ合わせる )
	void PlayFromTo(const T& from, const T& to, int nFrame, Tween::EASE ease = Tween::EASE_LINEAR) { PlayFromTo(from, to, MakeSetting(nFrame, ease)); }
	void PlayFromTo(const T& from, const T& to, const Tween::Setting& setting) { Start(from, AdjustTo(from, to), setting); }

	// 今の値からの相対
	void PlayBy(const T& offset, int nFrame, Tween::EASE ease = Tween::EASE_LINEAR) { PlayBy(offset, MakeSetting(nFrame, ease)); }
	void PlayBy(const T& offset, const Tween::Setting& setting)
	{
		const T now = GetCurrent();
		Start(now, now + offset, setting);
	}

	//*************************
	// 操作
	//*************************
	void Pause(void) { m_tween.Pause(); }	// 一時停止
	void Resume(void) { m_tween.Resume(); }	// 再開

	// 止める ( true なら目標の値にしてから止める )
	void Stop(bool isJumpToEnd = false)
	{
		m_tween.Stop(isJumpToEnd);
		if (isJumpToEnd) Apply(m_tween.GetValue());
	}

	// 最初からやり直す
	void Restart(void)
	{
		if (!CanPlay()) return;
		m_tween.Restart();
		Apply(m_tween.GetValue());
	}

	// 片道の途中へ飛ぶ ( 0～1 )
	void Seek(float fRate)
	{
		m_tween.Seek(fRate);
		Apply(m_tween.GetValue());
	}

	//*************************
	// 状態
	//*************************
	bool IsPlaying(void) const { return m_tween.IsPlaying(); }		// 再生中か
	bool IsPaused(void) const { return m_tween.IsPaused(); }		// 一時停止中か
	bool IsFinished(void) const { return m_tween.IsFinished(); }	// 最後まで終わったか
	float GetProgress(void) const { return m_tween.GetProgress(); }	// 片道の進んだ割合
	int GetLoopNum(void) const { return m_tween.GetLoopNum(); }		// くり返した回数
	const T& GetValue(void) const { return m_tween.GetValue(); }	// アニメーションの今の値
	const Tween::CTween<T>& GetTween(void) const { return m_tween; }	// 中身

protected:

	virtual T GetCurrent(void) const = 0;			// 動かす相手の今の値
	virtual void Apply(const T& value) = 0;			// 動かす相手へ書き込む
	virtual bool CanPlay(void) const { return true; }	// 再生してよいか
	virtual T AdjustTo(const T& /*from*/, const T& to) const { return to; }	// 目標の調整 ( 角度を近い方へ回す時など )

private:

	// 簡単な再生の設定
	static Tween::Setting MakeSetting(int nFrame, Tween::EASE ease)
	{
		Tween::Setting setting;
		setting.nFrame = nFrame;
		setting.ease = ease;
		return setting;
	}

	// 再生を始める
	void Start(const T& from, const T& to, const Tween::Setting& setting)
	{
		if (!CanPlay()) return;
		m_tween.Start(from, to, setting);
		Apply(m_tween.GetValue());
	}

	Tween::CTween<T> m_tween;	// 値を動かす本体
};

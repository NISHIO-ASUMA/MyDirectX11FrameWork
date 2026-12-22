//=========================================================
//
// モーション管理処理 [ motion_manager.h ]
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
#include "core/motion_load.h"

//*********************************************************
// モーション管理クラスを定義
//*********************************************************
class CMotionManager
{
public:

	//*************************
	// 登録したモーションファイル
	//*************************
	struct MOTION_FILE
	{
		CMotionLoad::MOTION_DATA Data;	// 読み込んだ内容
		std::vector<int> ModelIdx;		// パーツごとのモデル番号
	};

	CMotionManager();
	~CMotionManager();

	// コピー禁止
	CMotionManager(const CMotionManager&) = delete;
	CMotionManager& operator=(const CMotionManager&) = delete;

	HRESULT Init(void);
	void Uninit(void);

	/// <summary>
	/// モーションファイルを登録する
	/// </summary>
	/// <param name="pFileName">ファイル名</param>
	/// <returns>登録番号 ( 失敗は-1 )</returns>
	int Register(const char* pFileName);

	/// <summary>
	/// モーションファイルが使うパーツのモデルのパスを調べる ( モデルは読み込まない )
	/// </summary>
	/// <param name="pFileName">ファイル名</param>
	/// <returns>モデルのパス ( 読めなければ空 )</returns>
	std::vector<std::string> GetModelPath(const char* pFileName) const;

	/// <summary>
	/// 指定番号のモーションファイルを取得する
	/// </summary>
	/// <param name="nIdx">登録番号</param>
	/// <returns>無ければ nullptr</returns>
	const MOTION_FILE* GetData(int nIdx) const;

	const std::vector<MOTION_FILE>& GetList(void) const { return m_aMotionFile; }

private:

	//*************************
	// 定数構造体宣言
	//*************************
	struct Config
	{
		static constexpr const char* MOTION_FOLDER = "data/MOTION/";	// モーションのフォルダ
	};

	std::string MakeFilePath(const char* pFileName) const;	// フォルダを補ったパスを作る

	std::vector<MOTION_FILE> m_aMotionFile;	// 登録したモーションファイル
};

//=========================================================
//
// モーションファイル読み込み処理 [ motion_load.h ]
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
#include <string>
#include <vector>

//*********************************************************
// モーションファイル読み込みクラスを定義
//*********************************************************
class CMotionLoad final
{
public:

	//*************************
	// パーツの種類
	//*************************
	enum PARTTYPE
	{
		PARTTYPE_NONE,			// 無し
		PARTTYPE_HEAD,			// 頭
		PARTTYPE_CHEST,			// 体
		PARTTYPE_LEFT_HAND,		// 左手
		PARTTYPE_RIGHT_HAND,	// 右手
		PARTTYPE_LEFT_LEG,		// 左足
		PARTTYPE_RIGHT_LEG,		// 右足
		PARTTYPE_WEAPON,		// 武器
		PARTTYPE_MAX
	};

	//*************************
	// パーツ1つ分のキー
	//*************************
	struct KEY
	{
		D3DXVECTOR3 pos;	// 位置
		D3DXVECTOR3 rot;	// 向き
	};

	//*************************
	// キー1つ分
	//*************************
	struct KEY_INFO
	{
		int nFrame = 0;					// 次のキーまでのフレーム数
		std::vector<KEY> aKey;		// パーツごとのキー
	};

	//*************************
	// モーション1つ分
	//*************************
	struct MOTION_INFO
	{
		bool isLoop = false;				// ループするか
		std::vector<KEY_INFO> aKeyInfo;		// キー
	};

	//*************************
	// パーツの設定
	//*************************
	struct PART
	{
		std::string ModelPath;		// モデルのファイル名
		int nParent;				// 親のパーツ番号 ( -1 で無し )
		D3DXVECTOR3 offsetPos;		// 親からの位置
		D3DXVECTOR3 offsetRot;		// 親からの向き
		PARTTYPE type;				// 種類
	};

	//*************************
	// 読み込み結果
	//*************************
	struct MOTION_DATA
	{
		std::string FilePath;				// ファイル名
		std::vector<PART> Parts;			// パーツ
		std::vector<MOTION_INFO> Motions;	// モーション
	};

	/// <summary>
	/// モーションファイルを読み込む
	/// </summary>
	/// <param name="pFilePath">ファイルパス</param>
	/// <param name="outData">読み込み結果</param>
	/// <returns>成功ならS_OK</returns>
	static HRESULT Load(const char* pFilePath, MOTION_DATA& outData);

	/// <summary>
	/// パーツの種類を文字列から変換する
	/// </summary>
	static PARTTYPE ToPartType(const std::string& str);

private:

	CMotionLoad() = delete;
	~CMotionLoad() = delete;
};

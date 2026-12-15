//=========================================================
//
// モーションファイル読み込み処理 [ motion_load.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "core/motion_load.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include <fstream>
#include <sstream>

//*********************************************************
// このファイル内だけで使う処理
//*********************************************************
namespace
{
	//*****************************************************
	// 1行ずつ読む
	//*****************************************************
	class CLineReader
	{
	public:

		explicit CLineReader(std::ifstream& file) : m_file(file) {}

		// 次の行を読む
		bool Next(std::string& outCmd, std::istringstream& outArgs)
		{
			std::string line;
			while (std::getline(m_file, line))
			{
				// コメントを消す
				const size_t comment = line.find('#');
				if (comment != std::string::npos) line.erase(comment);

				std::istringstream iss(line);
				std::string cmd;
				if (!(iss >> cmd)) continue;

				// "=" を飛ばして値だけ残す
				std::string rest;
				std::getline(iss, rest);
				const size_t eq = rest.find('=');
				if (eq != std::string::npos) rest.erase(0, eq + 1);

				outCmd = cmd;
				outArgs.clear();
				outArgs.str(rest);
				return true;
			}
			return false;
		}

	private:
		std::ifstream& m_file;
	};

	// 3つの数値を読む
	D3DXVECTOR3 ReadVec3(std::istringstream& args)
	{
		D3DXVECTOR3 v(0.0f, 0.0f, 0.0f);
		args >> v.x >> v.y >> v.z;
		return v;
	}

	// 整数を読む
	int ReadInt(std::istringstream& args)
	{
		int n = 0;
		args >> n;
		return n;
	}

	// 文字列を読む
	std::string ReadString(std::istringstream& args)
	{
		std::string str;
		args >> str;
		return str;
	}

	//*****************************************************
	// PARTSSET ～ END_PARTSSET
	//*****************************************************
	void LoadPartsSet(CLineReader& reader, CMotionLoad::MOTION_DATA& data)
	{
		int nIdx = -1;
		std::string cmd;
		std::istringstream args;

		while (reader.Next(cmd, args))
		{
			if (cmd == "END_PARTSSET") break;

			if (cmd == "INDEX")
			{
				nIdx = ReadInt(args);

				// 足りなければ広げる
				if (nIdx >= 0 && nIdx >= static_cast<int>(data.Parts.size()))
				{
					data.Parts.resize(nIdx + 1, CMotionLoad::PART{ "", -1, D3DXVECTOR3(0.0f, 0.0f, 0.0f), D3DXVECTOR3(0.0f, 0.0f, 0.0f), CMotionLoad::PARTTYPE_NONE });
				}
				continue;
			}

			if (nIdx < 0) continue;
			CMotionLoad::PART& part = data.Parts[nIdx];

			if (cmd == "PARENT")		part.nParent = ReadInt(args);
			else if (cmd == "POS")		part.offsetPos = ReadVec3(args);
			else if (cmd == "ROT")		part.offsetRot = ReadVec3(args);
			else if (cmd == "PARTTYPE")	part.type = CMotionLoad::ToPartType(ReadString(args));
		}
	}

	//*****************************************************
	// KEYSET ～ END_KEYSET
	//*****************************************************
	void LoadKeySet(CLineReader& reader, CMotionLoad::KEY_INFO& keyInfo)
	{
		CMotionLoad::KEY* pKey = nullptr;
		std::string cmd;
		std::istringstream args;

		while (reader.Next(cmd, args))
		{
			if (cmd == "END_KEYSET") break;

			if (cmd == "FRAME")
			{
				keyInfo.nFrame = ReadInt(args);
			}
			else if (cmd == "KEY")
			{
				keyInfo.aKey.push_back(CMotionLoad::KEY{ VECTOR3_NULL, VECTOR3_NULL });
				pKey = &keyInfo.aKey.back();
			}
			else if (cmd == "END_KEY")
			{
				pKey = nullptr;
			}
			else if (pKey && cmd == "POS")
			{
				pKey->pos = ReadVec3(args);
			}
			else if (pKey && cmd == "ROT")
			{
				pKey->rot = ReadVec3(args);
			}
		}
	}

	//*****************************************************
	// MOTIONSET ～ END_MOTIONSET
	//*****************************************************
	void LoadMotionSet(CLineReader& reader, CMotionLoad::MOTION_INFO& motion)
	{
		std::string cmd;
		std::istringstream args;

		while (reader.Next(cmd, args))
		{
			if (cmd == "END_MOTIONSET") break;

			if (cmd == "LOOP")
			{
				motion.isLoop = (ReadInt(args) != 0);
			}
			else if (cmd == "KEYSET")
			{
				CMotionLoad::KEY_INFO keyInfo;
				keyInfo.nFrame = 1;
				LoadKeySet(reader, keyInfo);
				motion.aKeyInfo.push_back(std::move(keyInfo));
			}
		}
	}
}

//=========================================================
// モーションファイルの読み込み
//=========================================================
HRESULT CMotionLoad::Load(const char* pFilePath, MOTION_DATA& outData)
{
	outData = MOTION_DATA();
	if (pFilePath == nullptr) return E_FAIL;

	std::ifstream file(pFilePath);
	if (!file) return E_FAIL;

	outData.FilePath = pFilePath;

	std::vector<std::string> modelFiles;	// MODEL_FILENAME の順番
	CLineReader reader(file);
	std::string cmd;
	std::istringstream args;

	while (reader.Next(cmd, args))
	{
		if (cmd == "END_SCRIPT") break;

		if (cmd == "MODEL_FILENAME")
		{
			modelFiles.push_back(ReadString(args));
		}
		else if (cmd == "PARTSSET")
		{
			LoadPartsSet(reader, outData);
		}
		else if (cmd == "MOTIONSET")
		{
			MOTION_INFO motion;
			motion.isLoop = false;
			LoadMotionSet(reader, motion);
			outData.Motions.push_back(std::move(motion));
		}
	}

	// パーツの設定が無ければモデルの数だけ作る
	if (outData.Parts.size() < modelFiles.size())
	{
		outData.Parts.resize(modelFiles.size(), PART{ "", -1, D3DXVECTOR3(0.0f, 0.0f, 0.0f), D3DXVECTOR3(0.0f, 0.0f, 0.0f), PARTTYPE_NONE });
	}

	if (outData.Parts.empty()) return E_FAIL;

	const int nNumParts = static_cast<int>(outData.Parts.size());

	for (int nCnt = 0; nCnt < nNumParts; nCnt++)
	{
		PART& part = outData.Parts[nCnt];

		// パーツ番号とモデルの番号は同じ
		if (nCnt < static_cast<int>(modelFiles.size())) part.ModelPath = modelFiles[nCnt];

		// 親が範囲外・自分自身なら親無しにする
		if (part.nParent >= nNumParts || part.nParent == nCnt) part.nParent = -1;
	}

	// キーの数をパーツ数にそろえる
	for (auto& motion : outData.Motions)
	{
		for (auto& keyInfo : motion.aKeyInfo)
		{
			keyInfo.aKey.resize(nNumParts, KEY{ D3DXVECTOR3(0.0f, 0.0f, 0.0f), D3DXVECTOR3(0.0f, 0.0f, 0.0f) });
			if (keyInfo.nFrame <= 0) keyInfo.nFrame = 1;
		}
	}

	return S_OK;
}
//=========================================================
// パーツの種類を文字列から変換
//=========================================================
CMotionLoad::PARTTYPE CMotionLoad::ToPartType(const std::string& str)
{
	if (str == "HEAD")									return PARTTYPE_HEAD;
	if (str == "CHEST")									return PARTTYPE_CHEST;
	if (str == "LEFTHAND" || str == "LEFT_HAND")		return PARTTYPE_LEFT_HAND;
	if (str == "RIGHTHAND" || str == "RIGHT_HAND")		return PARTTYPE_RIGHT_HAND;
	if (str == "LEFTLEG" || str == "LEFT_LEG")			return PARTTYPE_LEFT_LEG;
	if (str == "RIGHTLEG" || str == "RIGHT_LEG")		return PARTTYPE_RIGHT_LEG;
	if (str == "WEAPON")								return PARTTYPE_WEAPON;

	return PARTTYPE_NONE;
}

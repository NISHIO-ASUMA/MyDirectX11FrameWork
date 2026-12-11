//=========================================================
//
// Xファイル読み込み処理 [ ModelXLoad.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "core/ModelXLoad.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include <fstream>
#include <sstream>
#include <unordered_map>
#include <cstdlib>
#include <cfloat>
#include <climits>

//*********************************************************
// このファイル内だけで使う処理
//*********************************************************
namespace
{
	//*****************************************************
	// 文字列を単語に分ける
	//*****************************************************
	class CTokenizer
	{
	public:

		explicit CTokenizer(const std::string& text) : m_text(text), m_nPos(0) {}

		// 次の単語を取得
		std::string Next(void)
		{
			SkipSpace();
			if (m_nPos >= m_text.size()) return "";

			const char c = m_text[m_nPos];

			// 括弧は1文字で区切る
			if (c == '{' || c == '}')
			{
				m_nPos++;
				return std::string(1, c);
			}

			// 文字列は""の中身を返す
			if (c == '"')
			{
				const size_t start = ++m_nPos;
				while (m_nPos < m_text.size() && m_text[m_nPos] != '"') m_nPos++;
				std::string str = m_text.substr(start, m_nPos - start);
				if (m_nPos < m_text.size()) m_nPos++;
				return str;
			}

			// 区切り文字まで読む
			const size_t start = m_nPos;
			while (m_nPos < m_text.size() && !IsDelimiter(m_text[m_nPos])) m_nPos++;
			return m_text.substr(start, m_nPos - start);
		}

		// 次の単語を見るだけ
		std::string Peek(void)
		{
			const size_t save = m_nPos;
			std::string token = Next();
			m_nPos = save;
			return token;
		}

		bool IsEnd(void) { SkipSpace(); return m_nPos >= m_text.size(); }

		// 数値の読み込み
		float NextFloat(void) { return static_cast<float>(std::atof(Next().c_str())); }
		int NextInt(void) { return std::atoi(Next().c_str()); }

		// 今の { から対応する } までを飛ばす
		void SkipBlock(void)
		{
			int nDepth = 1;
			while (nDepth > 0 && !IsEnd())
			{
				const std::string token = Next();
				if (token == "{") nDepth++;
				else if (token == "}") nDepth--;
			}
		}

	private:

		static bool IsDelimiter(char c)
		{
			return c == ' ' || c == '\t' || c == '\r' || c == '\n' ||
				c == ',' || c == ';' || c == '{' || c == '}' || c == '"';
		}

		// 空白・区切り記号・コメントを飛ばす
		void SkipSpace(void)
		{
			while (m_nPos < m_text.size())
			{
				const char c = m_text[m_nPos];

				if (c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == ',' || c == ';')
				{
					m_nPos++;
				}
				else if (c == '#' || (c == '/' && m_nPos + 1 < m_text.size() && m_text[m_nPos + 1] == '/'))
				{
					while (m_nPos < m_text.size() && m_text[m_nPos] != '\n') m_nPos++;
				}
				else
				{
					break;
				}
			}
		}

	private:
		const std::string& m_text;	// 対象の文字列
		size_t m_nPos;				// 読み込み位置
	};

	//*****************************************************
	// 読み込み途中のメッシュ
	//*****************************************************
	struct RAW_MESH
	{
		std::vector<D3DXVECTOR3> Positions;				// 頂点座標
		std::vector<std::vector<UINT>> Faces;			// 面ごとの頂点番号
		std::vector<D3DXVECTOR3> Normals;				// 法線
		std::vector<std::vector<UINT>> NormalFaces;		// 面ごとの法線番号
		std::vector<D3DXVECTOR2> TexCoords;				// UV
		std::vector<UINT> FaceMaterials;				// 面ごとのマテリアル番号
		std::vector<CModelXLoad::MATERIAL> Materials;	// マテリアル
	};

	//*****************************************************
	// Xファイルの解析
	//*****************************************************
	class CParser
	{
	public:

		CParser(CTokenizer& tokenizer, CModelXLoad::MODEL_DATA& out) : m_tok(tokenizer), m_out(out) {}

		bool Parse(void)
		{
			D3DXMATRIX mtxIdentity;

			while (!m_tok.IsEnd())
			{
				if (!ParseObject(mtxIdentity)) return false;
			}

			return true;
		}

	private:

		// 種類名{ を読む
		bool ReadHeader(std::string& type, std::string* pName = nullptr)
		{
			type = m_tok.Next();
			if (type.empty() || type == "{" || type == "}") return false;

			// 名前は省略されることがある
			std::string token = m_tok.Next();
			if (token != "{")
			{
				if (pName) *pName = token;
				token = m_tok.Next();
			}

			return token == "{";
		}

		// データを1つ読む
		bool ParseObject(const D3DXMATRIX& mtxParent)
		{
			// テンプレート定義は飛ばす
			if (m_tok.Peek() == "template")
			{
				m_tok.Next();
				m_tok.Next();
				if (m_tok.Next() != "{") return false;
				m_tok.SkipBlock();
				return true;
			}

			std::string type, name;
			if (!ReadHeader(type, &name)) return false;

			if (type == "Frame") return ParseFrame(mtxParent);
			if (type == "Mesh") return ParseMesh(mtxParent);

			if (type == "Material")
			{
				// 後から名前で参照されることがあるので、外側のマテリアルは覚えておく
				CModelXLoad::MATERIAL mat;
				ParseMaterial(mat);
				m_GlobalMaterials[name] = mat;
				return true;
			}

			// それ以外 ( Header等 ) は使わない
			m_tok.SkipBlock();
			return true;
		}

		// フレーム
		bool ParseFrame(const D3DXMATRIX& mtxParent)
		{
			D3DXMATRIX mtxLocal;

			while (!m_tok.IsEnd())
			{
				if (m_tok.Peek() == "}")
				{
					m_tok.Next();
					return true;
				}

				// 行列だけ先に処理する
				if (m_tok.Peek() == "FrameTransformMatrix")
				{
					std::string type;
					if (!ReadHeader(type)) return false;

					float af[16];
					for (int nCnt = 0; nCnt < 16; nCnt++) af[nCnt] = m_tok.NextFloat();
					mtxLocal = D3DXMATRIX(af[0], af[1], af[2], af[3], af[4], af[5], af[6], af[7],
						af[8], af[9], af[10], af[11], af[12], af[13], af[14], af[15]);

					if (m_tok.Next() != "}") return false;
					continue;
				}

				// 子は親の行列を掛けて読む
				const D3DXMATRIX mtxWorld = mtxLocal * mtxParent;
				if (!ParseObject(mtxWorld)) return false;
			}

			return false;
		}

		// マテリアル
		void ParseMaterial(CModelXLoad::MATERIAL& mat)
		{
			mat.Diffuse.r = m_tok.NextFloat();
			mat.Diffuse.g = m_tok.NextFloat();
			mat.Diffuse.b = m_tok.NextFloat();
			mat.Diffuse.a = m_tok.NextFloat();
			mat.fPower = m_tok.NextFloat();
			mat.Specular = D3DXCOLOR(m_tok.NextFloat(), m_tok.NextFloat(), m_tok.NextFloat(), 1.0f);
			mat.Emissive = D3DXCOLOR(m_tok.NextFloat(), m_tok.NextFloat(), m_tok.NextFloat(), 1.0f);

			// 子データ ( テクスチャ名 )
			while (!m_tok.IsEnd())
			{
				if (m_tok.Peek() == "}")
				{
					m_tok.Next();
					return;
				}

				std::string type;
				if (!ReadHeader(type)) return;

				if (type == "TextureFilename" || type == "TextureFileName")
				{
					mat.TexName = m_tok.Next();

					// "\\" と書かれていたら "\" にする
					for (size_t nPos = mat.TexName.find("\\\\"); nPos != std::string::npos; nPos = mat.TexName.find("\\\\", nPos + 1))
					{
						mat.TexName.erase(nPos, 1);
					}
					if (m_tok.Next() != "}") return;
				}
				else
				{
					m_tok.SkipBlock();
				}
			}
		}

		// マテリアルリスト
		bool ParseMaterialList(RAW_MESH& mesh)
		{
			const int nNumMat = m_tok.NextInt();
			const int nNumFace = m_tok.NextInt();

			mesh.FaceMaterials.resize(nNumFace);
			for (int nCnt = 0; nCnt < nNumFace; nCnt++)
			{
				mesh.FaceMaterials[nCnt] = static_cast<UINT>(m_tok.NextInt());
			}

			while (!m_tok.IsEnd())
			{
				std::string token = m_tok.Peek();

				if (token == "}")
				{
					m_tok.Next();
					break;
				}

				// { 名前 } で外側のマテリアルを参照
				if (token == "{")
				{
					m_tok.Next();
					const std::string name = m_tok.Next();
					if (m_tok.Next() != "}") return false;

					auto itr = m_GlobalMaterials.find(name);
					mesh.Materials.push_back(itr != m_GlobalMaterials.end() ? itr->second : DefaultMaterial());
					continue;
				}

				std::string type;
				if (!ReadHeader(type)) return false;

				if (type == "Material")
				{
					CModelXLoad::MATERIAL mat;
					ParseMaterial(mat);
					mesh.Materials.push_back(mat);
				}
				else
				{
					m_tok.SkipBlock();
				}
			}

			// 数が足りなければ白で埋める
			while (static_cast<int>(mesh.Materials.size()) < nNumMat)
			{
				mesh.Materials.push_back(DefaultMaterial());
			}

			return true;
		}

		// メッシュ
		bool ParseMesh(const D3DXMATRIX& mtxWorld)
		{
			RAW_MESH mesh;

			// 頂点座標
			const int nNumVtx = m_tok.NextInt();
			mesh.Positions.resize(nNumVtx);
			for (int nCnt = 0; nCnt < nNumVtx; nCnt++)
			{
				mesh.Positions[nCnt].x = m_tok.NextFloat();
				mesh.Positions[nCnt].y = m_tok.NextFloat();
				mesh.Positions[nCnt].z = m_tok.NextFloat();
			}

			// 面
			if (!ReadFaces(mesh.Faces, static_cast<UINT>(nNumVtx))) return false;

			// 子データ
			while (!m_tok.IsEnd())
			{
				if (m_tok.Peek() == "}")
				{
					m_tok.Next();
					break;
				}

				std::string type;
				if (!ReadHeader(type)) return false;

				if (type == "MeshNormals")
				{
					const int nNumNor = m_tok.NextInt();
					mesh.Normals.resize(nNumNor);
					for (int nCnt = 0; nCnt < nNumNor; nCnt++)
					{
						mesh.Normals[nCnt].x = m_tok.NextFloat();
						mesh.Normals[nCnt].y = m_tok.NextFloat();
						mesh.Normals[nCnt].z = m_tok.NextFloat();
					}

					if (!ReadFaces(mesh.NormalFaces, static_cast<UINT>(nNumNor))) return false;
					if (m_tok.Next() != "}") return false;
				}
				else if (type == "MeshTextureCoords")
				{
					const int nNumTex = m_tok.NextInt();
					mesh.TexCoords.resize(nNumTex);
					for (int nCnt = 0; nCnt < nNumTex; nCnt++)
					{
						mesh.TexCoords[nCnt].x = m_tok.NextFloat();
						mesh.TexCoords[nCnt].y = m_tok.NextFloat();
					}

					if (m_tok.Next() != "}") return false;
				}
				else if (type == "MeshMaterialList")
				{
					if (!ParseMaterialList(mesh)) return false;
				}
				else
				{
					m_tok.SkipBlock();
				}
			}

			AddMesh(mesh, mtxWorld);
			return true;
		}

		// 面のリストを読む
		bool ReadFaces(std::vector<std::vector<UINT>>& faces, UINT nMaxIdx)
		{
			const int nNumFace = m_tok.NextInt();
			faces.resize(nNumFace);

			for (int nCnt = 0; nCnt < nNumFace; nCnt++)
			{
				const int nNumIdx = m_tok.NextInt();
				if (nNumIdx < 0) return false;

				faces[nCnt].resize(nNumIdx);
				for (int nIdx = 0; nIdx < nNumIdx; nIdx++)
				{
					const int idx = m_tok.NextInt();
					if (idx < 0 || static_cast<UINT>(idx) >= nMaxIdx) return false;
					faces[nCnt][nIdx] = static_cast<UINT>(idx);
				}
			}

			return true;
		}

		// 読み込んだメッシュを出力に追加する
		void AddMesh(const RAW_MESH& mesh, const D3DXMATRIX& mtxWorld)
		{
			const bool hasNormal = !mesh.Normals.empty() && mesh.NormalFaces.size() == mesh.Faces.size();
			const bool hasTex = mesh.TexCoords.size() == mesh.Positions.size();

			// 法線が使えない面のために、面の向きから作った法線も用意しておく
			std::vector<D3DXVECTOR3> calcNormals;
			CalcNormals(mesh, calcNormals);

			// マテリアルを追加
			const UINT nMatOffset = static_cast<UINT>(m_out.Materials.size());
			if (mesh.Materials.empty())
			{
				m_out.Materials.push_back(DefaultMaterial());
			}
			else
			{
				m_out.Materials.insert(m_out.Materials.end(), mesh.Materials.begin(), mesh.Materials.end());
			}
			const UINT nNumMat = static_cast<UINT>(m_out.Materials.size()) - nMatOffset;

			// マテリアルごとのインデックス
			std::vector<std::vector<UINT>> matIndices(nNumMat);

			// 同じ組は頂点を使い回す
			std::unordered_map<unsigned long long, UINT> vtxMap;

			for (size_t nFace = 0; nFace < mesh.Faces.size(); nFace++)
			{
				const std::vector<UINT>& face = mesh.Faces[nFace];

				UINT nMat = (nFace < mesh.FaceMaterials.size()) ? mesh.FaceMaterials[nFace] : 0;
				if (nMat >= nNumMat) nMat = 0;

				// 法線の面が頂点数と合わなければ使わない
				const bool useFaceNormal = hasNormal && mesh.NormalFaces[nFace].size() == face.size();

				// 面の各頂点を出力用の頂点番号にする
				std::vector<UINT> corner(face.size());
				for (size_t nCnt = 0; nCnt < face.size(); nCnt++)
				{
					const UINT nPos = face[nCnt];
					const UINT nNor = useFaceNormal ? mesh.NormalFaces[nFace][nCnt] : UINT_MAX;
					const unsigned long long key = (static_cast<unsigned long long>(nPos) << 32) | nNor;

					auto itr = vtxMap.find(key);
					if (itr != vtxMap.end())
					{
						corner[nCnt] = itr->second;
						continue;
					}

					VERTEX_3D vtx;
					D3DXVec3TransformCoord(&vtx.pos, &mesh.Positions[nPos], &mtxWorld);

					D3DXVECTOR3 nor = useFaceNormal ? mesh.Normals[nNor] : calcNormals[nPos];
					D3DXVec3TransformNormal(&nor, &nor, &mtxWorld);
					D3DXVec3Normalize(&vtx.nor, &nor);

					vtx.col = COLOR_WHITE;
					vtx.tex = hasTex ? mesh.TexCoords[nPos] : D3DXVECTOR2(0.0f, 0.0f);

					corner[nCnt] = static_cast<UINT>(m_out.Vertices.size());
					vtxMap.emplace(key, corner[nCnt]);
					m_out.Vertices.push_back(vtx);
				}

				// 多角形は扇状に三角形へ分ける
				for (size_t nCnt = 1; nCnt + 1 < corner.size(); nCnt++)
				{
					matIndices[nMat].push_back(corner[0]);
					matIndices[nMat].push_back(corner[nCnt]);
					matIndices[nMat].push_back(corner[nCnt + 1]);
				}
			}

			// マテリアル順に並べて描画範囲を作る
			for (UINT nMat = 0; nMat < nNumMat; nMat++)
			{
				if (matIndices[nMat].empty()) continue;

				CModelXLoad::SUBSET subset;
				subset.nMaterialIdx = nMatOffset + nMat;
				subset.nIndexStart = static_cast<UINT>(m_out.Indices.size());
				subset.nIndexCount = static_cast<UINT>(matIndices[nMat].size());

				m_out.Indices.insert(m_out.Indices.end(), matIndices[nMat].begin(), matIndices[nMat].end());
				m_out.Subsets.push_back(subset);
			}
		}

		// 面の向きから頂点の法線を作る
		static void CalcNormals(const RAW_MESH& mesh, std::vector<D3DXVECTOR3>& out)
		{
			out.assign(mesh.Positions.size(), D3DXVECTOR3(0.0f, 0.0f, 0.0f));

			for (const auto& face : mesh.Faces)
			{
				for (size_t nCnt = 1; nCnt + 1 < face.size(); nCnt++)
				{
					const D3DXVECTOR3& p0 = mesh.Positions[face[0]];
					const D3DXVECTOR3& p1 = mesh.Positions[face[nCnt]];
					const D3DXVECTOR3& p2 = mesh.Positions[face[nCnt + 1]];

					D3DXVECTOR3 v1, v2, nor;
					D3DXVec3Subtract(&v1, &p1, &p0);
					D3DXVec3Subtract(&v2, &p2, &p0);
					D3DXVec3Cross(&nor, &v1, &v2);

					D3DXVec3Add(&out[face[0]], &out[face[0]], &nor);
					D3DXVec3Add(&out[face[nCnt]], &out[face[nCnt]], &nor);
					D3DXVec3Add(&out[face[nCnt + 1]], &out[face[nCnt + 1]], &nor);
				}
			}

			for (auto& nor : out)
			{
				D3DXVec3Normalize(&nor, &nor);
			}
		}

		static CModelXLoad::MATERIAL DefaultMaterial(void)
		{
			CModelXLoad::MATERIAL mat;
			mat.Diffuse = COLOR_WHITE;
			mat.Specular = D3DXCOLOR(0.0f, 0.0f, 0.0f, 1.0f);
			mat.Emissive = D3DXCOLOR(0.0f, 0.0f, 0.0f, 1.0f);
			mat.fPower = 0.0f;
			return mat;
		}

	private:
		CTokenizer& m_tok;									// 単語の読み込み
		CModelXLoad::MODEL_DATA& m_out;						// 出力先
		std::unordered_map<std::string, CModelXLoad::MATERIAL> m_GlobalMaterials;	// 外側で定義されたマテリアル
	};
}

//=========================================================
// Xファイルの読み込み
//=========================================================
HRESULT CModelXLoad::Load(const char* pFilePath, MODEL_DATA& outData)
{
	outData = MODEL_DATA();

	if (pFilePath == nullptr) return E_FAIL;

	// ファイルを全部読み込む
	std::ifstream file(pFilePath, std::ios::binary);
	if (!file) return E_FAIL;

	std::stringstream ss;
	ss << file.rdbuf();
	const std::string text = ss.str();

	// "xof 0302txt 0064" のヘッダー確認
	if (text.size() < 16 || text.compare(0, 4, "xof ") != 0 || text.compare(8, 3, "txt") != 0) return E_FAIL;

	// ヘッダーの後ろから解析
	const std::string body = text.substr(16);
	CTokenizer tokenizer(body);
	CParser parser(tokenizer, outData);

	if (!parser.Parse() || outData.Vertices.empty() || outData.Indices.empty())
	{
		outData = MODEL_DATA();
		return E_FAIL;
	}

	// 大きさを求める
	outData.VtxMin = D3DXVECTOR3(FLT_MAX, FLT_MAX, FLT_MAX);
	outData.VtxMax = D3DXVECTOR3(-FLT_MAX, -FLT_MAX, -FLT_MAX);

	for (const auto& vtx : outData.Vertices)
	{
		if (vtx.pos.x < outData.VtxMin.x) outData.VtxMin.x = vtx.pos.x;
		if (vtx.pos.y < outData.VtxMin.y) outData.VtxMin.y = vtx.pos.y;
		if (vtx.pos.z < outData.VtxMin.z) outData.VtxMin.z = vtx.pos.z;
		if (vtx.pos.x > outData.VtxMax.x) outData.VtxMax.x = vtx.pos.x;
		if (vtx.pos.y > outData.VtxMax.y) outData.VtxMax.y = vtx.pos.y;
		if (vtx.pos.z > outData.VtxMax.z) outData.VtxMax.z = vtx.pos.z;
	}

	D3DXVec3Subtract(&outData.Size, &outData.VtxMax, &outData.VtxMin);

	return S_OK;
}

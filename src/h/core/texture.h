//=========================================================
//
// テクスチャ管理処理 [ texture.h ]
// Author : Asuma Nishio
//
// NOTE : DX9版と同じく Register で登録番号を受け取り、GetAddress で取り出す
//        画像の読み込みは WIC ( Windows標準の画像読み込み機能 ) を使う
//        対応形式 : png / jpg / bmp / gif / tiff など ( dds / tga は非対応 )
//
//=========================================================

//*********************************************************
// インクルードガード
//*********************************************************
#pragma once

//*********************************************************
// 前方宣言
//*********************************************************
struct IWICImagingFactory;

//*********************************************************
// テクスチャ管理クラスを定義
//*********************************************************
class CTexture
{
public:

	CTexture();
	~CTexture();

	// コピー禁止
	CTexture(const CTexture&) = delete;
	CTexture& operator=(const CTexture&) = delete;

	HRESULT Init(ID3D11Device* pDevice);
	void Uninit(void);

	/// <summary>
	/// テクスチャを配列に登録する ( 登録済みなら同じ番号を返す )
	/// </summary>
	/// <param name="pFileName">ファイル名 ( data/ から始まらなければ data/TEXTURE/ を付ける )</param>
	/// <returns>登録番号 </returns>
	int Register(const char* pFileName);

	/// <summary>
	/// 指定番号のテクスチャを取得する
	/// </summary>
	/// <param name="nIdx">登録番号</param>
	/// <returns>テクスチャ ( 無ければ nullptr )</returns>
	ID3D11ShaderResourceView* GetAddress(int nIdx) const;

private:

	//*************************
	// テクスチャデータ構造体
	//*************************
	struct TEXDATA
	{
		std::string TexName;							// テクスチャ名
		ComPtr<ID3D11ShaderResourceView> TexData;		// テクスチャ
	};

	//*************************
	// 定数構造体宣言
	//*************************
	struct Config
	{
		static constexpr const char* TEXTURE_FOLDER = "data/TEXTURE/";	// テクスチャのフォルダ
	};

	std::string MakeFilePath(const char* pFileName) const;	// フォルダを補ったパスを作る
	HRESULT LoadFromFile(const char* pFileName, ID3D11ShaderResourceView** ppTexture);

	std::vector<TEXDATA> m_pTextures;				// テクスチャの動的配列
	ComPtr<IWICImagingFactory> m_pWICFactory;		// 画像読み込み用
	ID3D11Device* m_pDevice;						// デバイス
};

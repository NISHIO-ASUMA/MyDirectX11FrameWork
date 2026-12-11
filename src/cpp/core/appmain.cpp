//=========================================================
//
// アプリケーションメイン処理 [ appmain.cpp ]
// Author : Asuma Nishio
//
//=========================================================

//*********************************************************
// クラス定義ヘッダーファイル
//*********************************************************
#include "core/appmain.h"

//*********************************************************
// インクルードファイル
//*********************************************************
#include "core/manager.h"
#include "core/renderer.h"

//*********************************************************
// 定数宣言空間
//*********************************************************
namespace MAIN
{
	constexpr DWORD FPS_INTERVAL = 500;			// FPS計測間隔 ( ミリ秒 )
	constexpr DWORD FRAME_TIME = 1000 / 60;		// 1フレームの時間 ( ミリ秒 )
}

//*********************************************************
// プロトタイプ宣言
//*********************************************************
LRESULT CALLBACK WindowProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
void ToggleFullScreen(HWND hWnd);

//=========================================================
// メイン関数
//=========================================================
int WINAPI WinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE /*hInstancePrev*/, _In_ LPSTR /*lpCmdLine*/, _In_ int nCmdShow)
{
#ifdef _DEBUG
	_CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF | _CRTDBG_CHECK_ALWAYS_DF);		// メモリリーク検知用のフラグ
#endif // _DEBUG

	// 高DPI対応 ( Windowsの表示スケールで画面が引き伸ばされてぼやけるのを防ぐ )
	SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

	// COMの初期化 ( テクスチャ読み込み(WIC)やサウンドで必要 )
	if (FAILED(CoInitializeEx(nullptr, COINIT_MULTITHREADED))) return -1;

	WNDCLASSEX wcex =
	{
		sizeof(WNDCLASSEX),					// WNDCLASSEXのメモリサイズ
		CS_CLASSDC,							// ウインドウのスタイル
		WindowProc,							// ウインドウプロシージャ
		0,									// 0にする
		0,									// 0にする
		hInstance,							// インスタンスハンドル
		LoadIcon(nullptr, IDI_APPLICATION),	// タスクバーアイコン
		LoadCursor(nullptr, IDC_ARROW),		// マウスカーソル
		(HBRUSH)(COLOR_WINDOW + 1),			// クライアント領域の背景色
		nullptr,							// メニューバー
		CLASS_NAME,					// ウインドウクラスの名前
		LoadIcon(nullptr, IDI_APPLICATION),	// ファイルアイコン
	};

	// ウインドウクラスの登録
	if (RegisterClassEx(&wcex) == 0)
	{
		CoUninitialize();
		return -1;
	}

	// 表示スケールの取得 ( 100% = 96 / 150% = 144 )
	const UINT nDpi = GetDpiForSystem();
	const float fScale = static_cast<float>(nDpi) / static_cast<float>(USER_DEFAULT_SCREEN_DPI);

	// クライアント領域がゲーム画面サイズ × スケールになるように調整 ( 150% なら 1920x1080 )
	RECT rect = { 0, 0,
		static_cast<LONG>(SCREEN_WIDTH * fScale + 0.5f),
		static_cast<LONG>(SCREEN_HEIGHT * fScale + 0.5f) };
	AdjustWindowRectExForDpi(&rect, WS_OVERLAPPEDWINDOW, FALSE, 0, nDpi);

	// ウインドウを生成
	HWND hWnd = CreateWindowEx(0,		// 拡張ウインドウスタイル
		CLASS_NAME,						// ウインドウクラスの名前
		WINDOW_NAME,					// ウインドウの名前
		WS_OVERLAPPEDWINDOW,			// ウインドウスタイル
		CW_USEDEFAULT,					// ウインドウの左上のX座標
		CW_USEDEFAULT,					// ウインドウの左上のY座標
		(rect.right - rect.left),		// ウインドウ幅
		(rect.bottom - rect.top),		// ウインドウの高さ
		nullptr,
		nullptr,
		hInstance,						// インスタンスハンドル
		nullptr);						// ウインドウ作成データ

	if (hWnd == nullptr)
	{
		UnregisterClass(CLASS_NAME, hInstance);
		CoUninitialize();
		return -1;
	}

	// マネージャーの初期化処理
	if (FAILED(CManager::GetInstance()->Init(hInstance, hWnd, TRUE)))
	{
		// 途中まで作った物を片付けて終了
		CManager::GetInstance()->Uninit();
		UnregisterClass(CLASS_NAME, hInstance);
		CoUninitialize();
		return -1;
	}

	// 分解能を設定
	timeBeginPeriod(1);

	ShowWindow(hWnd, nCmdShow);			// ウインドウの表示状態の設定
	UpdateWindow(hWnd);					// クライアント領域の更新

	MSG msg = {};								// メッセージを格納する変数
	DWORD dwExecLastTime = timeGetTime();		// 最後に処理した時刻
	DWORD dwFPSLastTime = dwExecLastTime;		// 最後にFPSを計測した時刻
	DWORD dwFrameCount = 0;						// フレームカウント

	// メッセージループ
	while (true)
	{
		if (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE) != 0)
		{// Windowsの処理

			// WM_QUITメッセージを受け取ったらループ抜ける
			if (msg.message == WM_QUIT) break;

			TranslateMessage(&msg);		// 仮想キーメッセージを文字メッセージへ変換
			DispatchMessage(&msg);		// ウインドウプロシージャへメッセージを送出
		}
		else
		{// DirectXの処理

			// 現在時刻の取得
			DWORD dwCurrentTime = timeGetTime();

			if ((dwCurrentTime - dwFPSLastTime) >= MAIN::FPS_INTERVAL)
			{// 0.5秒経過

				// FPSを計測
				int nCountFPS = static_cast<int>((dwFrameCount * 1000) / (dwCurrentTime - dwFPSLastTime));

				dwFPSLastTime = dwCurrentTime;	// 保存
				dwFrameCount = 0;				// 0に戻す

				// TODO : レンダラーへFPSを渡す
				//CManager::GetInstance()->GetRenderer()->SetFps(nCountFPS);

#ifdef _DEBUG
				// デバッグ表示が出来るまではタイトルバーにFPSを表示
				TCHAR szTitle[MAX_WORD] = {};
				_stprintf_s(szTitle, TEXT("%s [ FPS : %d ]"), WINDOW_NAME, nCountFPS);
				SetWindowText(hWnd, szTitle);
#endif // _DEBUG
			}

			if ((dwCurrentTime - dwExecLastTime) >= MAIN::FRAME_TIME)
			{// 60分の1秒経過

				// 処理開始の時刻
				dwExecLastTime = dwCurrentTime;

				// フレームカウントを加算
				dwFrameCount++;

				// マネージャー更新処理
				CManager::GetInstance()->Update();

				// マネージャー描画処理
				CManager::GetInstance()->Draw();
			}
		}
	}

	// マネージャー終了処理
	CManager::GetInstance()->Uninit();

	// 分解能を戻す
	timeEndPeriod(1);

	// ウインドウクラスの登録を解除
	UnregisterClass(CLASS_NAME, hInstance);

	// COMの終了
	CoUninitialize();

	// メッセージを返す
	return static_cast<int>(msg.wParam);
}
//=========================================================
// ウインドウプロシージャ
//=========================================================
LRESULT CALLBACK WindowProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	switch (uMsg)
	{
	case WM_DESTROY: // ウインドウ破棄メッセージ

		// WM_QUITメッセージを送る
		PostQuitMessage(0);
		return 0;

	case WM_SIZE: // ウィンドウサイズ変更

		if (wParam == SIZE_MINIMIZED) return 0;

		// TODO : レンダラー作成後に画面サイズを送る
		//CManager::GetInstance()->GetRenderer()->SetSize(LOWORD(lParam), HIWORD(lParam));
		return 0;

	case WM_KEYDOWN: // キー押下のメッセージ

		switch (wParam)
		{
		case VK_ESCAPE: // [ESC]キーが押された

			if (MessageBox(hWnd, TEXT("終了しますか?"), TEXT("終了メッセージ"), MB_YESNO) == IDYES)
			{
				// ウインドウ破棄メッセージ
				DestroyWindow(hWnd);
			}
			return 0;

		case VK_F11: // [F11]キーが押された

			// フルスクリーン切り替え
			ToggleFullScreen(hWnd);
			return 0;
		}
		break;
	}

	// 既定の処理を繰り返す
	return DefWindowProc(hWnd, uMsg, wParam, lParam);
}
//=========================================================
// ウィンドウフルスクリーン化処理
//=========================================================
void ToggleFullScreen(HWND hWnd)
{
	static bool isFullScreen = false;	// フルスクリーン中か
	static RECT windowRect = {};		// ウィンドウモード時の位置とサイズ

	// 現在のウィンドウスタイルを取得
	LONG_PTR style = GetWindowLongPtr(hWnd, GWL_STYLE);

	if (isFullScreen)
	{
		// ウィンドウモードに切り替え
		SetWindowLongPtr(hWnd, GWL_STYLE, style | WS_OVERLAPPEDWINDOW);
		SetWindowPos(hWnd, HWND_TOP, windowRect.left, windowRect.top,
			windowRect.right - windowRect.left, windowRect.bottom - windowRect.top,
			SWP_FRAMECHANGED | SWP_NOACTIVATE);
		ShowWindow(hWnd, SW_NORMAL);
	}
	else
	{
		// フルスクリーンモードに切り替え ( 元の位置を保存しておく )
		GetWindowRect(hWnd, &windowRect);
		SetWindowLongPtr(hWnd, GWL_STYLE, style & ~WS_OVERLAPPEDWINDOW);
		SetWindowPos(hWnd, HWND_TOP, 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN),
			SWP_FRAMECHANGED | SWP_NOACTIVATE);
		ShowWindow(hWnd, SW_MAXIMIZE);
	}

	// フラグを変更
	isFullScreen = !isFullScreen;
}

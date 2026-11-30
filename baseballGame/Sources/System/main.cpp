#include "pch.h"
#include <time.h>

#include "framework.h"

LRESULT CALLBACK window_procedure(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
	framework* p{ reinterpret_cast<framework*>(GetWindowLongPtr(hwnd, GWLP_USERDATA)) };
	return p ? p->handle_message(hwnd, msg, wparam, lparam) : DefWindowProc(hwnd, msg, wparam, lparam);
}

int WINAPI WinMain(_In_ HINSTANCE instance, _In_opt_  HINSTANCE prev_instance, _In_ LPSTR cmd_line, _In_ int cmd_show)
{
	HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);

	if (FAILED(hr))
	{
		MessageBoxW(nullptr, L"COMの初期化に失敗しました", L"Error", MB_OK);
		return -1;
	}

	srand(static_cast<unsigned int>(time(nullptr)));

#if defined(DEBUG) | defined(_DEBUG)
	_CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);
	//_CrtSetBreakAlloc();
#endif

	//LoadImageW・・.アイコンを読み込む関数
	//LoadImageWの引数の意味
	//hInst・・アプリケーションのインスタンスハンドル
	//name・・読み込む画像のパス
	//type・・読み込む画像の種類（IMAGE_BITMAP, IMAGE_ICON, IMAGE_CURSOR）
	//cx・・読み込む画像の幅（0の場合は元のサイズを使用）
	//cy・・読み込む画像の高さ（0の場合は元のサイズを使用）
	//fuLoad・・読み込み方法（LR_LOADFROMFILE, LR_DEFAULTSIZEなど）


	WNDCLASSEXW wcex{};
	wcex.cbSize = sizeof(WNDCLASSEX);
	wcex.style = CS_HREDRAW | CS_VREDRAW;
	wcex.lpfnWndProc = window_procedure;
	wcex.cbClsExtra = 0;
	wcex.cbWndExtra = 0;
	wcex.hInstance = instance;
	wcex.hIcon = (HICON)LoadImageW(NULL, L".\\resources\\textures\\titleLogo.ico", IMAGE_ICON, 0, 0, LR_LOADFROMFILE | LR_DEFAULTSIZE);// アイコンを指定する場合は、サイズを0に設定してデフォルトサイズを使用
	wcex.hCursor = LoadCursor(NULL, IDC_ARROW);
	wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
	wcex.lpszMenuName = NULL;
	wcex.lpszClassName = APPLICATION_NAME;
	wcex.hIconSm = (HICON)LoadImageW(NULL, L".\\resources\\textures\\titleLogo.ico", IMAGE_ICON, 16, 16, LR_LOADFROMFILE);// 小さいアイコンを指定する場合は、サイズを16x16に設定
	RegisterClassExW(&wcex);

	RECT rc{ 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT };
	AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);
	HWND hwnd = CreateWindowExW(0, APPLICATION_NAME, L"", WS_OVERLAPPEDWINDOW ^ WS_MAXIMIZEBOX ^ WS_THICKFRAME | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top, NULL, NULL, instance, NULL);
	ShowWindow(hwnd, cmd_show);

	framework framework(hwnd);
	SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(&framework));
	return framework.run();
}

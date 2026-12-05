#pragma once
#include "scene.h"
#include "Player.h"
#include "ScrollView.h"
#include "ButtonManager.h"
#include "FontRenderer.h"
#include "sprite.h"
#include "Pitcher.h"
#include "Hextransitioneffect.h"
#include "SpecialAbility.h"
#include "..\Sources\Audio\AudioSource.h"
#include "..\Sources\Audio\Audio.h"

#define PITCHER_IMAGE_COUNT 4 // ピッチャー画像の数
#define PITCHER_COUNT 21 // ピッチャーの数

//パッシブ能力の数
#define PASSIVE_ABILITY_COUNT 7 // 仮の数値、実際の数に置き換えてください

using json = nlohmann::json;

class batterSelectScene : public scene
{
public:
	batterSelectScene() {};
	~batterSelectScene() = default;
	void initialize() override;
	void update(float elapsed_time) override;
	void render(float elapsedTime) override;
	void uninitialize() override;
	void DrawGUI() override;
	void SaveSetting();
	void LoadSetting();

	int GetCurrentChangePitcherCount() const { return currentChangePitcherCount; }
	int GetMaxChangePitcherCount() const { return maxChangePitcherCount; }

private:

	HexTransitionEffect hexTransitionEffect; // ヘックス遷移エフェクトのインスタンス

	//	選手のリスト
	std::unique_ptr<ScrollView> playerScrollView;

	static const int fontCount = 2; // フォントの数
	
	ButtonManager buttonManager; // ボタンマネージャーのインスタンス
	FontRenderer fontRenderer;
	DirectX::XMFLOAT2 fontPosition[fontCount] = { {1720.0f, 857.0f}, {1090.0f, 915.0f} };
	float fontSize = 1.0f;
	DirectX::XMFLOAT4 fontColor = { 1.0f,1.0f,1.0f,1.0f };

	struct BatterSelectSpriteData
	{
		std::wstring texturePath;
		DirectX::XMFLOAT2 position;
		DirectX::XMFLOAT2 size;
		float rotation;
		DirectX::XMFLOAT4 color;
	};


	std::unique_ptr<BatterSelectSpriteData> backGroundData;
	std::unique_ptr<sprite> backGroundSprite;

	DirectX::XMFLOAT2 scrollViewPosition = { 100.0f, 100.0f };
	DirectX::XMFLOAT2 scrollViewSize = { 400.0f, 400.0f };

	//シェーダー関係
	Microsoft::WRL::ComPtr<ID3D11VertexShader> vertex_shader;
	Microsoft::WRL::ComPtr<ID3D11PixelShader> pixel_shader;
	Microsoft::WRL::ComPtr<ID3D11InputLayout> input_layout;

	
	//21人のピッチャーのスプライトデータを保持する配列
	std::unique_ptr<BatterSelectSpriteData> pitcherSpriteDataArray[PITCHER_COUNT];
	std::unique_ptr<sprite> pitcherSprites[PITCHER_COUNT];
	
	std::unique_ptr<BatterSelectSpriteData> pitcherNameSpriteData[PITCHER_COUNT];
	std::unique_ptr<sprite> pitcherNameSprite[PITCHER_COUNT];
	DirectX::XMFLOAT2 pitcherNamePosition = { 960.0f, 100.0f };
	DirectX::XMFLOAT2 pitcherNameSize = { 400.0f, 100.0f };
	DirectX::XMFLOAT4 pitcherNameColor = { 1.0f, 1.0f, 1.0f, 1.0f };

	std::unique_ptr<BatterSelectSpriteData> pitcherImageSpriteDataArray[PITCHER_IMAGE_COUNT];
	std::unique_ptr<sprite> pitcherImageSprites[PITCHER_IMAGE_COUNT];
	int randomPitcherImageIndex = 0;
	
	Pitcher::RealPitcher selectedPitcher = Pitcher::RealPitcher::None; // 選択されたピッチャーの初期値をNoneに設定
	size_t selectedPitcherIndex = 0; // 選択されたピッチャーのインデックスを保持する変数

	std::unique_ptr<BatterSelectSpriteData> pitcherParamBackGroundData; // 選択されたピッチャーのパラメータ画像データを保持するポインタ
	std::unique_ptr<sprite> pitcherParamBackGroundSprite; // 選択されたピッチャーのパラメータ画像スプライトを保持するスマートポインタ

	DirectX::XMFLOAT2 paramBackGroundPosition = { 75.0f, 30.0f };

	std::unique_ptr<BatterSelectSpriteData> VSSpriteData; // 選択されたピッチャーのパラメータ画像データを保持するポインタ
	std::unique_ptr<sprite> VSSprite; // 選択されたピッチャーのパラメータ画像スプライトを保持するスマートポインタ

	DirectX::XMFLOAT2 VSPosition = { 960.0f, 540.0f };
	DirectX::XMFLOAT2 VSSize = { 400.0f, 100.0f };
	DirectX::XMFLOAT4 VSColor = { 1.0f, 1.0f, 1.0f, 1.0f };

public:
	void SelectRandomPitcher(); // ランダムにピッチャーを選択する関数


	Microsoft::WRL::ComPtr<ID3D11VertexShader> burstVertexShader;
	Microsoft::WRL::ComPtr<ID3D11PixelShader> burstPixelShader;
	Microsoft::WRL::ComPtr<ID3D11Buffer> burstTransformBuffer; // VS用
	Microsoft::WRL::ComPtr<ID3D11Buffer> burstColorBuffer;     // PS用

	struct BurstTransformBuffer
	{
		DirectX::XMFLOAT2 center;
		DirectX::XMFLOAT2 size;
		DirectX::XMFLOAT2 screenSize;
		DirectX::XMFLOAT2 padding; // 16バイト境界に合わせるためのパディング
	};

	struct BurstBuffer
	{
		float time;
		float aspectRatio;
		float progress;
		float padding; // 16バイト境界に合わせるためのパディング
	};

	struct BurstEffectParam
	{
		DirectX::XMFLOAT2 position;
		DirectX::XMFLOAT2 size;
		float alpha;
		float time;
	};

	std::vector<BurstEffectParam> burstList; // バーストエフェクトのパラメータを格納するベクター

	bool isNameTagClicked = false;// 名前タグがクリックされたかどうかのフラグ

private:

	enum class SequenceState
	{
		Selecting,// 選手選択中
		Transition,// 決定ボタン押下後のフェード演出
		Finished,// 遷移準備完了
		Reverting,// 戻るボタン押下後のフェード演出
		ShowPitcherParam,// ピッチャーのパラメータ表示中
		ChangeScene,// シーン遷移中
		ShowBatterParam,// バッターのパラメータ表示中
	};

	SequenceState currentState = SequenceState::Selecting;

	float transitionTimer = 0.0f;// 遷移演出の経過時間

	float buttonAlpha = 1.0f; // ボタンの透明度
	float uiAlpha = 1.0f; // UIの透明度
	float returnAlpha = 0.0f; // 戻るボタンの透明度
	float batterImageAlpha = 0.0f;
	float paramImageAlpha = 0.0f; // パラメータ画像の透明度

	bool isChangingScene = false; // 設定がロードされたかどうかのフラグ
	bool isTitleChanging = false; // タイトルに戻る処理中かどうかのフラグ

	DirectX::XMFLOAT2 modalPitcherPos = { 200.0f,150.0f };
	DirectX::XMFLOAT2 modalPitcherSize = { 600.0f,800.0f };

	DirectX::XMFLOAT2 modalBurstPosition = { 500.0f,550.0f };
	DirectX::XMFLOAT2 modalBurstSize = { 700.0f,700.0f };

	int currentChangePitcherCount = 0;
	int maxChangePitcherCount = 3;

	int currentPitcherIndex = 0; // 現在のピッチャーのインデックスを保持する変数
	bool initializationFailed = false;
	int previousPitcherIndex = -1; // 前回のピッチャーのインデックスを保持する変数
	bool showGUI = false; // GUIを表示するかどうかのフラグ

	DirectX::XMFLOAT2 abilityIconPosition = { 1500.0f, 100.0f };
	DirectX::XMFLOAT2 abilityIconSize = { 100.0f, 100.0f };
	DirectX::XMFLOAT2 abilityIconTextPosition = { 1500.0f, 210.0f };
	DirectX::XMFLOAT2 abilityIconTextSize = { 200.0f, 50.0f };

	AudioSource* batterSelectBGM = nullptr;
	bool isBGMPlaying = false; // BGMが再生中かどうかのフラグ
};
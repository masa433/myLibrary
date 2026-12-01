#pragma once
#include "FontRenderer.h"
#include "sprite.h"
#include "Player.h"
#include "UiEasing.h"
#include "GameIntroSequence.h"
#include "..\Sources\Audio\AudioSource.h"
#include "..\Sources\Audio\Audio.h"

#define ABILITY_COUNT 24
#define BATTER_COUNT 24

using json = nlohmann::json;

class SpecialAbility
{
public:
	static SpecialAbility& Instance()
	{
		static SpecialAbility instance;
		return instance;
	}

	enum class AbilityID
	{
		WideAngleBatting,//広角打法
		CenterReturn,//センター返し
		PullHitter,//プルヒッター
		OppositeHitter,//流し打ち
		RomanCannon,//ロマン砲
		HighBallHitter,//ハイボールヒッター
		LowBallHitter,//ローボールヒッター
		LastStand,//背水の陣
		FullSwing,//フルスイング
		LastBall,//ラストボール
		FirstPitcher,//初球
		Combo,//連発
		MoneyMaker,//マネーメーカー
		JackPot,//一攫千金
		Intimidation,//威圧感
		VsFastBall,//対速球
		VsBreakingBall,//対変化球
		LateBloomer,//大器晩成
		RapidGrowth,//急成長
		Excavation,//発掘
		WindBlessing,//風の加護
		Sale,//割引セール
		SelectEye,//選球眼
		IndomitableSpirit,//不屈の精神
		Count
	};
	static_assert(static_cast<int>(AbilityID::Count) == ABILITY_COUNT, "ABILITY_COUNTとenumの数が一致していません");

	void Initialize(ID3D11Device* device);
	void Uninitialize();
	void Update(float elapsedTime);
	void Render();
	void DrawGUI();
	void SaveToJson(json& j);
	void LoadFromJson(const json& j);

	void InitializeAbilities(ID3D11Device* device, ID3D11DeviceContext* context);
	void BuildAbility();

	//能力を所持しているかを判定する関数
	bool IsOwned() const
	{
		for (const auto& ability : abilities)
		{
			if (ability.isOwned)
			{
				return true; // 1つでも所有していればtrueを返す
			}
		}
		return false; // 所有している能力がなければfalseを返す
	}

	bool IsOwned(AbilityID id) const { return abilities[(int)id].isOwned; }
	void SetOwned(AbilityID id, bool owned) { abilities[(int)id].isOwned = owned; }

	bool RollActivation(float ratePercent);// 能力の発動判定を行う関数
	void RollRoundActivation(); // ラウンドごとの能力発動判定を行う関数

	//ランダムな3つの特殊能力のIDを表示する関数
	std::vector<AbilityID> GetRandomAbilities(int count)
	{
		std::vector<AbilityID> allAbilities;
		for (int i = 0; i < ABILITY_COUNT; ++i)
		{
			// 所有していない能力のみを対象にする
			if (!abilities[i].isOwned)
			{
				allAbilities.push_back(static_cast<AbilityID>(i));
			}

			//パッシブは除外する
			if(abilities[i].type == AbilityType::Passive)
			{
				allAbilities.erase(std::remove(allAbilities.begin(), allAbilities.end(), static_cast<AbilityID>(i)), allAbilities.end());
			}

			//方向系、高低系、球種系は同タイプのものをすでに持っていたら除外する
			if (abilities[i].type == AbilityType::Directional)
			{
				bool hasDirectional = false;
				for (const auto& ability : abilities)
				{
					if (ability.type == AbilityType::Directional && ability.isOwned)
					{
						hasDirectional = true;
						break;
					}
				}
				if (hasDirectional)
				{
					allAbilities.erase(std::remove(allAbilities.begin(), allAbilities.end(), static_cast<AbilityID>(i)), allAbilities.end());
				}
			}
			else if (abilities[i].type == AbilityType::Height)
			{
				bool hasHeight = false;
				for (const auto& ability : abilities)
				{
					if (ability.type == AbilityType::Height && ability.isOwned)
					{
						hasHeight = true;
						break;
					}
				}
				if (hasHeight)
				{
					allAbilities.erase(std::remove(allAbilities.begin(), allAbilities.end(), static_cast<AbilityID>(i)), allAbilities.end());
				}
			}
			else if (abilities[i].type == AbilityType::PitchType)
			{
				bool hasPitchType = false;
				for (const auto& ability : abilities)
				{
					if (ability.type == AbilityType::PitchType && ability.isOwned)
					{
						hasPitchType = true;
						break;
					}
				}
				if (hasPitchType)
				{
					allAbilities.erase(std::remove(allAbilities.begin(), allAbilities.end(), static_cast<AbilityID>(i)), allAbilities.end());
				}
			}
		}
		std::shuffle(allAbilities.begin(), allAbilities.end(), rng);// ランダムにシャッフル
		if (static_cast<int>(allAbilities.size()) > count)
		{
			allAbilities.resize(count); // countがallAbilitiesのサイズより大きい場合、サイズを調整
		}
		return allAbilities;
	}

	//選択画面用のアイコンを描画する関数
	void RenderAbilityIcons(AbilityID id, const DirectX::XMFLOAT2& position, const DirectX::XMFLOAT2& size, bool isHighlighted);

	void RenderPassiveAbilityIcons(AbilityID id, const DirectX::XMFLOAT2& iconPosition, const DirectX::XMFLOAT2& iconSize,const DirectX::XMFLOAT2& descriptionPosition,const DirectX::XMFLOAT2& descriptionSize);

	const std::string& GetName(AbilityID id) const { return abilities[(int)id].name; }

	//打球速度ボーナスの増減関数
	float GetBallVelocityBonus() const;

	//マネーメーカー能力のボーナスを取得する関数
	float GetMoneyMakerBonus() const;

	//一攫千金ボーナスを発動するかの抽選
	float RollJackPotMultiplier();

	//マネーメーカーがアクティブかどうか
	bool IsMoneyMakerActive() const
	{ 
		const auto& ability = abilities[(int)AbilityID::MoneyMaker];
		return ability.isMoneyMakerActive && ability.isActiveThisRound && ability.isOwned; 
	}

	//一攫千金がアクティブかどうか
	bool IsJackPotActive() const
	{
		const auto& ability = abilities[(int)AbilityID::JackPot];
		return  ability.isJackPotActive && ability.isActiveThisRound && ability.isOwned;
	}

	void TriggerShowAbilities();

	//指定した能力の現在の発動率を取得する関数
	float GetActivationRate(AbilityID id) const
	{
		int index = static_cast<int>(id);
		if (index < 0 || index >= ABILITY_COUNT) return 0.0f;
		return abilities[index].activationRate;
	}

	//現在所持している特殊能力のIDを取得する関数
	std::vector<AbilityID> GetOwnedAbilities() const
	{
		std::vector<AbilityID> ownedAbilities;
		for (int i = 0; i < ABILITY_COUNT; ++i)
		{
			if (abilities[i].isOwned)
			{
				ownedAbilities.push_back(static_cast<AbilityID>(i));
			}
		}
		return ownedAbilities;
	}

	//すでに所持しているパッシブ能力があれば、現在のものと入れ替える関数
	void ReplacePassiveAbility(AbilityID newAbilityId)
	{
		for (int i = 0; i < ABILITY_COUNT; ++i)
		{
			if (abilities[i].type == AbilityType::Passive && abilities[i].isOwned)
			{
				abilities[i].isOwned = false; // 既存のパッシブ能力を削除
				break; // 1つだけ削除する
			}
		}
		abilities[static_cast<int>(newAbilityId)].isOwned = true; // 新しいパッシブ能力を追加
	}

	static constexpr float maxActivationRate = 50.0f; // 最大発動率の定数

	//発動率を増加させられる能力があるかどうかを判定する関数
	bool HasIncreasableAbility() const
	{
		for (const auto& ability : abilities)
		{
			if (ability.isOwned && ability.activationRate < maxActivationRate)
			{
				return true;
			}
		}
		return false;
	}

	//発動率を増加させる関数
	void IncreaseActivationRate(AbilityID id, float increment)
	{
		int index = static_cast<int>(id);
		if (index < 0 || index >= ABILITY_COUNT) return;
		auto& ability = abilities[index];
		if (ability.isOwned)
		{
			ability.activationRate += increment;
			if (ability.activationRate > maxActivationRate)
			{
				ability.activationRate = maxActivationRate; // 最大値を超えないようにする
			}
		}
	}

	//発動率をリセットする
	void ResetActivationRate()
	{
		int index = static_cast<int>(AbilityID::Count);
		if (index < 0 || index >= ABILITY_COUNT) return;
		auto& ability = abilities[index];
		if (ability.isOwned)
		{
			ability.activationRate = 0.0f; // 発動率をリセット
		}
	}

	//パッシブ能力をランダムで選ぶ
	AbilityID GetRandomPassiveAbility()
	{
		// パッシブ能力のIDを収集
		std::vector<AbilityID> passiveAbilities;

		for (int i = 0; i < ABILITY_COUNT; ++i)
		{
			//所有していないパッシブ能力のみを対象にする
			if (!abilities[i].isOwned && abilities[i].type == AbilityType::Passive)
			{
				passiveAbilities.push_back(static_cast<AbilityID>(i));
			}
		}
		//パッシブ能力が存在する場合はランダムで1つ選ぶ
		if (!passiveAbilities.empty())
		{
			std::uniform_int_distribution<int> dist(0, static_cast<int>(passiveAbilities.size()) - 1);
			return passiveAbilities[dist(rng)];

		}
		return AbilityID::Count; // パッシブ能力がない場合はCountを返す
	}

	//パッシブ能力の所持状態をクリアする
	void ClearPassiveAbilities()
	{
		for (int i = 0; i < ABILITY_COUNT; ++i)
		{
			if (abilities[i].type == AbilityType::Passive)
			{
				abilities[i].isOwned = false;
			}
		}
	}

	//ショップの出現率上昇関数
	float GetShopAppearanceRate() const;

	//ショップの商品を割引する関数
	float GetShopDisCountRate() const;

	//風の加護を所持しているかどうか
	bool HasWindBlessing() const
	{
		return abilities[static_cast<int>(AbilityID::WindBlessing)].isOwned;
	}

	//不屈の精神を発動しているかどうか
	bool HasIndomitableSpirit() const
	{
		return abilities[static_cast<int>(AbilityID::IndomitableSpirit)].isActiveThisRound;
	}

	//選球眼を所持しているかどうか
	bool HasSelectEye() const
	{
		return abilities[static_cast<int>(AbilityID::SelectEye)].isOwned;
	}

	//アニメーション用関数
	void TriggerActiveAbilityAnimation();
	void UpdateActiveAbilityAnimation(float elapsedTime);
	void TriggerActiveBoardAnimation();
	void UpdateActiveBoardAnimation(float elapsedTime);

private:

	//テクスチャ関連
	struct Sprite
	{
		std::wstring texturePath;
		DirectX::XMFLOAT2 position;
		DirectX::XMFLOAT2 size;
		float rotation;
		DirectX::XMFLOAT4 color;
	};

	std::unique_ptr<Sprite> batterSpriteData[BATTER_COUNT];
	std::unique_ptr<sprite> batterSprites[BATTER_COUNT];

	DirectX::XMFLOAT2 batterIconPosition = { 10.0f, 900.0f };
	DirectX::XMFLOAT2 batterIconSize = { 400.0f, 75.0f };

	Player::RealBatter selectedBatter = Player::RealBatter::None; // 選択されたバッターの種類
	int selectedBatterIndex = -1; // 選択されたバッターのインデックス

	FontRenderer fontRenderer;
	
	struct BatterParamFontData
	{
		DirectX::XMFLOAT2 position;
		float scale;
		DirectX::XMFLOAT4 color;
	};

	BatterParamFontData powerRankFontData;
	BatterParamFontData contactRankFontData;


	struct AbilitySprite
	{
		std::unique_ptr<Sprite> spriteData;
		std::unique_ptr<sprite> iconSprite;
		
		DirectX::XMFLOAT2 iconPosition = { 0.0f, 900.0f };
		DirectX::XMFLOAT2 iconSize = { 100.0f, 100.0f };

		std::unique_ptr<Sprite> descriptionSpriteData;
		std::unique_ptr<sprite> descriptionSprite;

		DirectX::XMFLOAT2 descriptionPosition = { 960.0f, 800.0f };
		DirectX::XMFLOAT2 descriptionSize = { 1200.0f, 350.0f };

	};

	std::unique_ptr<AbilitySprite> abilitySprites[ABILITY_COUNT];
	std::unique_ptr<AbilitySprite> activeAbilitySprites[ABILITY_COUNT];

	DirectX::XMFLOAT2 activeAbilityIconStartPosition[ABILITY_COUNT] = { {2000.0f, 0.0f} };
	DirectX::XMFLOAT2 activeAbilityIconTargetPosition[ABILITY_COUNT] = { {1500.0f, 0.0f} };
	DirectX::XMFLOAT2 activeAbilityIconCurrentPosition[ABILITY_COUNT] = { activeAbilityIconStartPosition[0] };

	std::unique_ptr<Sprite> activeAbilitySpriteData;
	std::unique_ptr<sprite> activeAbilitySprite;

	DirectX::XMFLOAT2 activeAbilityStartPosition = { 2000.0f, 0.0f };
	DirectX::XMFLOAT2 activeAbilityTargetPosition = { 1500.0f, 0.0f };
	DirectX::XMFLOAT2 activeAbilityCurrentPosition = activeAbilityStartPosition;

	//シェーダー関連
	Microsoft::WRL::ComPtr<ID3D11VertexShader>  spriteVS;
	Microsoft::WRL::ComPtr<ID3D11PixelShader>   spritePS;
	Microsoft::WRL::ComPtr<ID3D11InputLayout>   spriteInputLayout;

	//特殊能力のタイプ
	enum class AbilityType
	{
		None,        // 無し
		Directional, // 方向系能力
		Height,      // 高低系能力
		PitchType,   // 球種系能力
		Money,      // お金系能力
		PowerContact, // 打撃力・ミート力系能力
		Situation,    // 状況系能力
		PitcherPenalty, // 投手へのペナルティ系能力
		Passive,      // パッシブ系能力
	};

	struct AbilityData
	{
		
		std::wstring texturePath;//テクスチャのファイルパス
		std::wstring descriptionPath; // 能力の説明文
		std::string name; // 能力の名前
		float power = 0.0f; // 打撃力ボーナス
		float contact = 0.0f; // ミート力ボーナス
		std::function<bool()> condition; // 能力の発動条件

		float ballSpeed = 0.0f; // 球速ボーナス
		std::function<bool()> ballCondition; // 球速ボーナスの発動条件
		float ballSpeedPenalty = 0.0f; // 球速ボーナスのペナルティ
		std::function<bool()> ballPenaltyCondition; // 球速ボーナスのペナルティ条件

		float activationRate = 0.0f; // 能力の発動率(0～100)
		bool isOwned = false; // 能力を所有しているかどうか
		bool isHovered = false; // マウスオーバー状態かどうか

		float comboPowerPerStack = 0.0f; // 連発能力のスタックごとの打撃力ボーナス
		float moneyMakerBonus = 0.0f; // マネーメーカー能力のボーナス
		float jackPotMultiplier = 0.0f; // 一攫千金能力の倍率
		float jackPotChance = 0.0f; // 一攫千金能力の発動確率
		float pitcherPowerPenalty = 0.0f; // 威圧感能力の投手へのペナルティ
		float pitcherBreakBallPenalty = 0.0f; // 威圧感能力の変化球へのペナルティ
		float pitcherBallSpeedPenalty = 0.0f; // 威圧感能力の球速へのペナルティ

		bool isActiveThisRound = false; // 今回のラウンドで能力が発動したかどうか
		bool isMoneyMakerActive = false;
		bool isJackPotActive = false; // 一攫千金が発動したかどうか

		AbilityType type = AbilityType::None; // 能力のタイプ

		float shopAppearanceRate = 0.0f; // ショップでの出現率
		float shopDiscountRate = 0.0f; // ショップでの割引率
		int addBallCount = 0; // 追加ボール数
		bool isAlreadyActive = false; //すでにアクティブかどうか

	};

	//パッシブの効果が適用されたかどうか
	bool isPassiveEffectApplied = false;
	
	//不屈の精神が発動された回数
	int indomitableSpiritActivationCount = 0;


	AbilityData abilities[ABILITY_COUNT];

	std::mt19937 rng{ std::random_device{}() }; // 乱数生成器

	//特殊能力のUIアニメーション用変数
	float abilityIconAnimationTime = 0.0f;
	float abilityBoardAnimationTime = 0.0f;
	const float ANIMATION_DURATION = 2.0f; // アニメーションの総時間
	bool isAnimating = false; // アニメーション中かどうか
	bool isBoardAnimating = false; // ボードアニメーション中かどうか
	int animationCount = 0; // アニメーションの回数
	int activeCount = 0; // アクティブ能力の数
	bool wasActive[ABILITY_COUNT] = {  }; // 前回のフレームでアクティブだったかどうかを記録する配列
	bool showNewActiveAbility[ABILITY_COUNT] = {  }; // 新しいアクティブ能力を表示するかどうかを記録する配列
	int ResetAnimationCount() { return animationCount = 0; } // アニメーション回数をリセットする関数

private:

	enum class Direction { Pull, Center, Opposite };
	Direction direction = Direction::Center;

	//条件判定ヘルパー
	bool IsDirection(Direction direction) const;//方向判定
	bool IsHighBall() const;//高めのボール判定
	bool IsLowBall() const;//低めのボール判定
	bool IsFastBall() const;//速球判定
	bool IsBreakingBall() const;//変化球判定
	bool IsFirstPitch() const;//初球判定
	bool IsLastBall() const;//ラストボール判定
	bool ComboCount() const;//連発判定
	bool IsLastStandCondition() const;//背水の陣判定
	bool IsHomeRunCondition() const;//ホームラン判定
	bool IsRoundClear() const; //ラウンドクリア判定
	//現在のラウンドを取得する関数
	int GetCurrentRound() const;
	bool IsGameOver() const; // ゲームオーバー判定
public:
	// コンソールログへのポインタをセット
	void SetConsoleLog(std::vector<std::string>* log) { consoleLog = log; }

	void SetIntroSequence(const GameIntroSequence* sequence) { intro = sequence; }


private:
	std::vector<std::string>* consoleLog = nullptr;

	static const char* GetBatterPowerRankString(Player::BatterPowerRank rank)
	{
		switch (rank)
		{
		case Player::BatterPowerRank::F: return "F";
		case Player::BatterPowerRank::E: return "E";
		case Player::BatterPowerRank::D: return "D";
		case Player::BatterPowerRank::C: return "C";
		case Player::BatterPowerRank::B: return "B";
		case Player::BatterPowerRank::A: return "A";
		case Player::BatterPowerRank::S: return "S";
		default: return "";
		}
	}

	static const char* GetBatterContactRankString(Player::BatterContactRank rank)
	{
		switch (rank)
		{
		case Player::BatterContactRank::F: return "F";
		case Player::BatterContactRank::E: return "E";
		case Player::BatterContactRank::D: return "D";
		case Player::BatterContactRank::C: return "C";
		case Player::BatterContactRank::B: return "B";
		case Player::BatterContactRank::A: return "A";
		case Player::BatterContactRank::S: return "S";
		default: return "";
		}
	}

	const GameIntroSequence* intro = nullptr; // ゲームイントロシーケンスへのポインタ

	AudioSource* activeAbilitySound = nullptr; // アクティブ能力発動時のサウンド
};
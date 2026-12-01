#include "pch.h"
#include "SpecialAbility.h"
#include "Graphics.h"
#include "shader.h"
#include "physxManager.h"
#include "Pitcher.h"
#include "ballSprite.h"
#include "ballCount.h"
#include "HomeRunCount.h"
#include "RoundManager.h"
#include "Combo.h"

// 条件判定ヘルパー関数の実装
// ボールの方向を判定する関数
bool SpecialAbility::IsDirection(Direction dir) const
{
	float ballAngle = Physics::Instance().GetBallOriginalDirection();
	bool isRightBatter = Player::Instance().IsRightBatter();

	enum class FieldArea { Left, Center, Right, OutOfBounds };// フィールドのエリアを定義(
	FieldArea hitArea = FieldArea::OutOfBounds;

	if (ballAngle >= -15.0f && ballAngle <= 15.0f)
	{
		hitArea = FieldArea::Center;
	}
	if(ballAngle <-15.0f && ballAngle >= -45.0f)
	{
		hitArea = FieldArea::Left;
	}
	if (ballAngle > 15.0f && ballAngle <= 45.0f)
	{
		hitArea = FieldArea::Right;
	}

	switch (dir)
	{
	case Direction::Pull:
		return (isRightBatter && hitArea == FieldArea::Left) || (!isRightBatter && hitArea == FieldArea::Right);
	case Direction::Center:
		return (hitArea == FieldArea::Center);
	case Direction::Opposite:
		return (isRightBatter && hitArea == FieldArea::Right) || (!isRightBatter && hitArea == FieldArea::Left);
	}

	return false;
}

// 高めのボールかどうかを判定する関数
bool SpecialAbility::IsHighBall() const
{
	// 高めのボールの条件を定義
	return ballSprite::Instance().IsHighBall();
}

// 低めのボールかどうかを判定する関数
bool SpecialAbility::IsLowBall() const
{
	// 低めのボールの条件を定義
	return ballSprite::Instance().IsLowBall();
}

// 速球かどうかを判定する関数
bool SpecialAbility::IsFastBall() const
{
	// 速球の条件を定義
	return Pitcher::Instance().IsFastball();
}

// 変化球かどうかを判定する関数
bool SpecialAbility::IsBreakingBall() const
{
	// 変化球の条件を定義
	return Pitcher::Instance().IsBreakingBallBonus();
}

bool SpecialAbility::IsFirstPitch() const
{
	// 初球の条件を定義
	return ballCount::Instance().GetRemainingBalls() == ballCount::Instance().GetInitialBalls();
}

bool SpecialAbility::IsLastBall() const
{
	// ラストボールの条件を定義
	return ballCount::Instance().GetRemainingBalls() == 1;
}

// 残り球数が3球以下、かつ目標本塁打数まであと3以内のときに発動する
bool SpecialAbility::IsLastStandCondition() const
{
	int remainingBalls = ballCount::Instance().GetRemainingBalls();
	int homeRunTarget = RoundManager::Instance().GetCurrentTarget();
	int difference = HomeRunCount::Instance().GetHomeRunCountDifference(homeRunTarget);

	return remainingBalls <= 3 && difference > 0 && difference <= 3;
}

bool SpecialAbility::ComboCount() const
{
	// 連発の条件を定義
	// コンボが1以上であれば発動する
	return Combo::Instance().GetCurrentCombo() >= 1;
}

//ホームランかどうか
bool SpecialAbility::IsHomeRunCondition() const
{
	return (Ball::Instance().GetHasPassedHomeRunZone() && 
		(Ball::Instance().GetHasCollidedWithFence() || Ball::Instance().GetHasCollidedWithGround()))
		|| Ball::Instance().GetHasCollidedWithPole();
}

//現在のラウンドを取得する関数
int SpecialAbility::GetCurrentRound() const
{
	return RoundManager::Instance().GetCurrentRound();
}

bool SpecialAbility::IsGameOver() const
{
	return RoundManager::Instance().IsGameOver();
}

bool SpecialAbility::IsRoundClear() const
{
	return RoundManager::Instance().IsRoundCleared();
}

void SpecialAbility::Initialize(ID3D11Device* device)
{
	if (!device) return;
	ID3D11DeviceContext* context = Graphics::Instance().GetDeviceContext();
	// シェーダーの作成
	D3D11_INPUT_ELEMENT_DESC input_element_desc[] =
	{
		{ "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT,   0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{ "COLOR",    0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,       0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0 },
	};

	create_vs_from_cso(device, ".\\resources\\shader\\sprite_vs.cso", spriteVS.ReleaseAndGetAddressOf(), spriteInputLayout.ReleaseAndGetAddressOf(), input_element_desc, ARRAYSIZE(input_element_desc));
	create_ps_from_cso(device, ".\\resources\\shader\\sprite_ps.cso", spritePS.ReleaseAndGetAddressOf());

	for(int i = 0; i < BATTER_COUNT; ++i)
	{
		batterSpriteData[i] = std::make_unique<Sprite>();
		batterSpriteData[i]->texturePath = L".\\resources\\textures\\gameBatterParameter\\gameBatterParameter" + std::to_wstring(i + 1) + L".png";
		batterSpriteData[i]->position = batterIconPosition;
		batterSpriteData[i]->size = batterIconSize;
		batterSpriteData[i]->rotation = 0.0f;
		batterSpriteData[i]->color = { 1.0f, 1.0f, 1.0f, 1.0f };
		batterSprites[i] = std::make_unique<sprite>(device, context, batterSpriteData[i]->texturePath.c_str());
	}

	activeAbilitySpriteData = std::make_unique<Sprite>();
	activeAbilitySpriteData->texturePath = L".\\resources\\textures\\activeAbilityBoard.png";
	activeAbilitySpriteData->position = activeAbilityCurrentPosition;
	activeAbilitySpriteData->size = { 500.0f, 80.0f };
	activeAbilitySpriteData->rotation = 0.0f;
	activeAbilitySpriteData->color = { 1.0f, 1.0f, 1.0f, 1.0f };
	activeAbilitySprite = std::make_unique<sprite>(device, context, activeAbilitySpriteData->texturePath.c_str());

	const int screenWidth = static_cast<int>(Graphics::Instance().GetScreenWidth());
	const int screenHeight = static_cast<int>(Graphics::Instance().GetScreenHeight());

	std::vector<int> trackingDataCodepoints = FontRenderer::Utf8ToCodepoints(
		u8"0123456789"
		u8"ABCDEFGHIJKLMNOPQRSTUVWXYZ"
	);

	// フォントレンダラーの初期化
	fontRenderer.Initialize(device,
		L".\\resources\\fonts\\GarpSansNormalItalic.otf",
		100.0f,
		screenWidth, screenHeight,
		1024, 1024,
		&trackingDataCodepoints);

	activeAbilitySound = Audio::Instance().LoadAudioSource(".\\resources\\sounds\\SE\\ActiveAbility.wav", SoundType::SE);

	powerRankFontData.position = { 200.0f, 965.0f };
	powerRankFontData.scale = 1.0f;
	powerRankFontData.color = { 1.0f, 1.0f, 1.0f, 1.0f };

	contactRankFontData.position = { 340.0f, 965.0f };
	contactRankFontData.scale = 1.0f;
	contactRankFontData.color = { 1.0f, 1.0f, 1.0f, 1.0f };

	isPassiveEffectApplied = false;
	indomitableSpiritActivationCount = 0;
	InitializeAbilities(device, context);
	ResetActivationRate();
}

void SpecialAbility::InitializeAbilities(ID3D11Device* device, ID3D11DeviceContext* context)
{
	BuildAbility();


	// 各能力のスプライトを初期化
	for (int i = 0; i < ABILITY_COUNT; ++i)
	{
		
		abilitySprites[i] = std::make_unique<AbilitySprite>();
		abilitySprites[i]->spriteData = std::make_unique<Sprite>();
		abilitySprites[i]->spriteData->texturePath = abilities[i].texturePath;
		abilitySprites[i]->spriteData->position = abilitySprites[i]->iconPosition; // 適切な位置に配置
		abilitySprites[i]->spriteData->size = abilitySprites[i]->iconSize;
		abilitySprites[i]->spriteData->rotation = 0.0f;
		abilitySprites[i]->spriteData->color = { 1.0f, 1.0f, 1.0f, 1.0f };
		abilitySprites[i]->iconSprite = std::make_unique<sprite>(device, context, abilitySprites[i]->spriteData->texturePath.c_str());

		abilitySprites[i]->descriptionSpriteData = std::make_unique<Sprite>();
		abilitySprites[i]->descriptionSpriteData->texturePath = abilities[i].descriptionPath;
		abilitySprites[i]->descriptionSpriteData->position = abilitySprites[i]->descriptionPosition;
		abilitySprites[i]->descriptionSpriteData->size = abilitySprites[i]->descriptionSize;
		abilitySprites[i]->descriptionSpriteData->rotation = 0.0f;
		abilitySprites[i]->descriptionSpriteData->color = { 1.0f, 1.0f, 1.0f, 1.0f };
		abilitySprites[i]->descriptionSprite = std::make_unique<sprite>(device, context, abilitySprites[i]->descriptionSpriteData->texturePath.c_str());

		activeAbilitySprites[i] = std::make_unique<AbilitySprite>();
		activeAbilitySprites[i]->spriteData = std::make_unique<Sprite>();
		activeAbilitySprites[i]->spriteData->texturePath = abilities[i].texturePath;
		activeAbilitySprites[i]->spriteData->position = activeAbilityIconCurrentPosition[i]; // 適切な位置に配置
		activeAbilitySprites[i]->spriteData->size = { 400.0f, 70.0f };
		activeAbilitySprites[i]->spriteData->rotation = 0.0f;
		activeAbilitySprites[i]->spriteData->color = { 1.0f, 1.0f, 1.0f, 1.0f };
		activeAbilitySprites[i]->iconSprite = std::make_unique<sprite>(device, context, activeAbilitySprites[i]->spriteData->texturePath.c_str());

	}

	//パッシブ以外のすべての能力を未所持にする
	for (int i = 0; i < ABILITY_COUNT; ++i)
	{
		if(abilities[i].type != AbilityType::Passive)
		{
			abilities[i].isOwned = false;
		}
	}
}

void SpecialAbility::BuildAbility()
{
	auto& a = abilities;

	// 広角打法
	a[(int)AbilityID::WideAngleBatting].name = u8"広角打法";
	a[(int)AbilityID::WideAngleBatting].texturePath = L".\\resources\\textures\\specialAbilityList\\wideAngleBatting.png";
	a[(int)AbilityID::WideAngleBatting].descriptionPath = L".\\resources\\textures\\abilityDescription\\wideAngleBatting.png";
	a[(int)AbilityID::WideAngleBatting].ballSpeed = 5.0f;
	a[(int)AbilityID::WideAngleBatting].activationRate = 30.0f;
	a[(int)AbilityID::WideAngleBatting].ballCondition = [this]() { return true; }; // 常に発動可能
	a[(int)AbilityID::WideAngleBatting].power = 5.0f;// 打撃力ボーナス
	a[(int)AbilityID::WideAngleBatting].contact = 7.0f;// ミート力ボーナス
	a[(int)AbilityID::WideAngleBatting].condition = [this]() { return true; }; // 常に発動可能
	a[(int)AbilityID::WideAngleBatting].type = AbilityType::Directional;

	// センター返し
	a[(int)AbilityID::CenterReturn].name = u8"センター返し";
	a[(int)AbilityID::CenterReturn].texturePath = L".\\resources\\textures\\specialAbilityList\\centerReturn.png";
	a[(int)AbilityID::CenterReturn].descriptionPath = L".\\resources\\textures\\abilityDescription\\centerReturn.png";
	a[(int)AbilityID::CenterReturn].ballSpeed = 5.0f;
	a[(int)AbilityID::CenterReturn].activationRate = 30.0f;
	a[(int)AbilityID::CenterReturn].ballCondition = [this]() { return IsDirection(Direction::Center); }; // センター方向のボールで発動
	a[(int)AbilityID::CenterReturn].power = 3.0f;
	a[(int)AbilityID::CenterReturn].contact = 7.0f;
	a[(int)AbilityID::CenterReturn].condition = [this]() { return true; }; // 常に発動可能
	a[(int)AbilityID::CenterReturn].type = AbilityType::Directional;

	// プルヒッター
	a[(int)AbilityID::PullHitter].name = u8"プルヒッター";
	a[(int)AbilityID::PullHitter].texturePath = L".\\resources\\textures\\specialAbilityList\\pullHitter.png";
	a[(int)AbilityID::PullHitter].descriptionPath = L".\\resources\\textures\\abilityDescription\\pullHitter.png";
	a[(int)AbilityID::PullHitter].ballSpeed = 5.0f;
	a[(int)AbilityID::PullHitter].activationRate = 30.0f;
	a[(int)AbilityID::PullHitter].ballCondition = [this]() { return IsDirection(Direction::Pull); }; // プル方向のボールで発動
	a[(int)AbilityID::PullHitter].ballSpeedPenalty = 10.0f; // ペナルティとして球速を下げる
	a[(int)AbilityID::PullHitter].ballPenaltyCondition = [this]() { return IsDirection(Direction::Opposite); }; // 流し方向のボールでペナルティ
	a[(int)AbilityID::PullHitter].power = 5.0f;
	a[(int)AbilityID::PullHitter].condition = [this]() { return true; }; // 常に発動可能
	a[(int)AbilityID::PullHitter].type = AbilityType::Directional;

	// 流し打ち
	a[(int)AbilityID::OppositeHitter].name = u8"流し打ち";
	a[(int)AbilityID::OppositeHitter].texturePath = L".\\resources\\textures\\specialAbilityList\\oppositeHitter.png";
	a[(int)AbilityID::OppositeHitter].descriptionPath = L".\\resources\\textures\\abilityDescription\\oppositeHitter.png";
	a[(int)AbilityID::OppositeHitter].ballSpeed = 5.0f;
	a[(int)AbilityID::OppositeHitter].activationRate = 30.0f;
	a[(int)AbilityID::OppositeHitter].ballCondition = [this]() { return IsDirection(Direction::Opposite); }; // 流し方向のボールで発動
	a[(int)AbilityID::OppositeHitter].ballSpeedPenalty = 10.0f; // ペナルティとして球速を下げる
	a[(int)AbilityID::OppositeHitter].ballPenaltyCondition = [this]() { return IsDirection(Direction::Pull); }; // プル方向のボールでペナルティ
	a[(int)AbilityID::OppositeHitter].contact = 7.0f;
	a[(int)AbilityID::OppositeHitter].condition = [this]() { return true; }; // 常に発動可能
	a[(int)AbilityID::OppositeHitter].type = AbilityType::Directional;

	// ロマン砲
	a[(int)AbilityID::RomanCannon].name = u8"ロマン砲";
	a[(int)AbilityID::RomanCannon].texturePath = L".\\resources\\textures\\specialAbilityList\\romanCannon.png";
	a[(int)AbilityID::RomanCannon].descriptionPath = L".\\resources\\textures\\abilityDescription\\romanCannon.png";
	a[(int)AbilityID::RomanCannon].power = 10.0f;
	a[(int)AbilityID::RomanCannon].contact = -15.0f;
	a[(int)AbilityID::RomanCannon].activationRate = 30.0f;
	a[(int)AbilityID::RomanCannon].condition = [this]() { return true; }; // 常に発動可能
	a[(int)AbilityID::RomanCannon].type = AbilityType::PowerContact;

	// ハイボールヒッター
	a[(int)AbilityID::HighBallHitter].name = u8"ハイボールヒッター";
	a[(int)AbilityID::HighBallHitter].texturePath = L".\\resources\\textures\\specialAbilityList\\highBallHitter.png";
	a[(int)AbilityID::HighBallHitter].descriptionPath = L".\\resources\\textures\\abilityDescription\\highBallHitter.png";
	a[(int)AbilityID::HighBallHitter].ballSpeed = 5.0f;
	a[(int)AbilityID::HighBallHitter].ballCondition = [this]() { return IsHighBall(); }; // 高めのボールで発動
	a[(int)AbilityID::HighBallHitter].activationRate = 30.0f;
	a[(int)AbilityID::HighBallHitter].ballSpeedPenalty = 10.0f; // ペナルティとして球速を下げる
	a[(int)AbilityID::HighBallHitter].ballPenaltyCondition = [this]() { return IsLowBall(); }; // 低めのボールでペナルティ
	a[(int)AbilityID::HighBallHitter].type = AbilityType::Height;

	// ローボールヒッター
	a[(int)AbilityID::LowBallHitter].name = u8"ローボールヒッター";
	a[(int)AbilityID::LowBallHitter].texturePath = L".\\resources\\textures\\specialAbilityList\\lowBallHitter.png";
	a[(int)AbilityID::LowBallHitter].descriptionPath = L".\\resources\\textures\\abilityDescription\\lowBallHitter.png";
	a[(int)AbilityID::LowBallHitter].ballSpeed = 5.0f;
	a[(int)AbilityID::LowBallHitter].ballCondition = [this]() { return IsLowBall(); }; // 低めのボールで発動
	a[(int)AbilityID::LowBallHitter].activationRate = 30.0f;
	a[(int)AbilityID::LowBallHitter].ballSpeedPenalty = 10.0f; // ペナルティとして球速を下げる
	a[(int)AbilityID::LowBallHitter].ballPenaltyCondition = [this]() { return IsHighBall(); }; // 高めのボールでペナルティ
	a[(int)AbilityID::LowBallHitter].type = AbilityType::Height;

	// 背水の陣
	a[(int)AbilityID::LastStand].name = u8"背水の陣";
	a[(int)AbilityID::LastStand].texturePath = L".\\resources\\textures\\specialAbilityList\\lastStand.png";
	a[(int)AbilityID::LastStand].descriptionPath = L".\\resources\\textures\\abilityDescription\\lastStand.png";
	a[(int)AbilityID::LastStand].power = 15.0f;
	a[(int)AbilityID::LastStand].contact = 15.0f;
	a[(int)AbilityID::LastStand].activationRate = 100.0f;
	a[(int)AbilityID::LastStand].condition = [this]() { return IsLastStandCondition(); }; // 背水の陣の条件で発動
	a[(int)AbilityID::LastStand].type = AbilityType::Situation;

	// フルスイング
	a[(int)AbilityID::FullSwing].name = u8"フルスイング";
	a[(int)AbilityID::FullSwing].texturePath = L".\\resources\\textures\\specialAbilityList\\fullSwing.png";
	a[(int)AbilityID::FullSwing].descriptionPath = L".\\resources\\textures\\abilityDescription\\fullSwing.png";
	a[(int)AbilityID::FullSwing].power = 10.0f;
	a[(int)AbilityID::FullSwing].contact = -10.0f;
	a[(int)AbilityID::FullSwing].activationRate = 30.0f;
	a[(int)AbilityID::FullSwing].condition = [this]() { return true; }; // 常に発動可能
	a[(int)AbilityID::FullSwing].type = AbilityType::PowerContact;

	//ラストボール
	a[(int)AbilityID::LastBall].name = u8"ラストボール";
	a[(int)AbilityID::LastBall].texturePath = L".\\resources\\textures\\specialAbilityList\\lastBall.png";
	a[(int)AbilityID::LastBall].descriptionPath = L".\\resources\\textures\\abilityDescription\\lastBall.png";
	a[(int)AbilityID::LastBall].power = 10.0f;
	a[(int)AbilityID::LastBall].contact = 10.0f;
	a[(int)AbilityID::LastBall].activationRate = 100.0f;
	a[(int)AbilityID::LastBall].condition = [this]() { return IsLastBall(); }; // ラストボールの条件で発動
	a[(int)AbilityID::LastBall].type = AbilityType::Situation;

	// 初球
	a[(int)AbilityID::FirstPitcher].name = u8"初球";
	a[(int)AbilityID::FirstPitcher].texturePath = L".\\resources\\textures\\specialAbilityList\\firstPitcher.png";
	a[(int)AbilityID::FirstPitcher].descriptionPath = L".\\resources\\textures\\abilityDescription\\firstPitcher.png";
	a[(int)AbilityID::FirstPitcher].power = 10.0f;
	a[(int)AbilityID::FirstPitcher].contact = 10.0f;
	a[(int)AbilityID::FirstPitcher].activationRate = 100.0f;
	a[(int)AbilityID::FirstPitcher].condition = [this]() { return IsFirstPitch(); }; // 初球の条件で発動
	a[(int)AbilityID::FirstPitcher].type = AbilityType::Situation;

	// 連発
	a[(int)AbilityID::Combo].name = u8"連発";
	a[(int)AbilityID::Combo].texturePath = L".\\resources\\textures\\specialAbilityList\\combo.png";
	a[(int)AbilityID::Combo].descriptionPath = L".\\resources\\textures\\abilityDescription\\combo.png";
	a[(int)AbilityID::Combo].comboPowerPerStack = 2.0f;
	a[(int)AbilityID::Combo].activationRate = 100.0f;
	a[(int)AbilityID::Combo].condition = [this]() { return ComboCount(); }; // 連発の条件で発動
	a[(int)AbilityID::Combo].type = AbilityType::Situation;

	// マネーメーカー
	a[(int)AbilityID::MoneyMaker].name = u8"マネーメーカー";
	a[(int)AbilityID::MoneyMaker].texturePath = L".\\resources\\textures\\specialAbilityList\\moneyMaker.png";
	a[(int)AbilityID::MoneyMaker].descriptionPath = L".\\resources\\textures\\abilityDescription\\moneyMaker.png";
	a[(int)AbilityID::MoneyMaker].moneyMakerBonus = 20.0f; // 獲得金額の20%ボーナス
	a[(int)AbilityID::MoneyMaker].activationRate = 30.0f;
	a[(int)AbilityID::MoneyMaker].condition = [this]() { return true; }; // 常に発動可能
	a[(int)AbilityID::MoneyMaker].isMoneyMakerActive = true;
	a[(int)AbilityID::MoneyMaker].type = AbilityType::Money;

	// 一攫千金
	a[(int)AbilityID::JackPot].name = u8"一攫千金";
	a[(int)AbilityID::JackPot].texturePath = L".\\resources\\textures\\specialAbilityList\\jackPot.png";
	a[(int)AbilityID::JackPot].descriptionPath = L".\\resources\\textures\\abilityDescription\\jackPot.png";
	a[(int)AbilityID::JackPot].jackPotMultiplier = 5.0f; // 一攫千金の倍率
	a[(int)AbilityID::JackPot].jackPotChance = 10.0f;
	a[(int)AbilityID::JackPot].activationRate = 100.0f;
	a[(int)AbilityID::JackPot].condition = [this]() { return true; }; // 常に発動可能
	a[(int)AbilityID::JackPot].isJackPotActive = true;
	a[(int)AbilityID::JackPot].type = AbilityType::Money;

	// 威圧感
	a[(int)AbilityID::Intimidation].name = u8"威圧感";
	a[(int)AbilityID::Intimidation].texturePath = L".\\resources\\textures\\specialAbilityList\\intimidation.png";
	a[(int)AbilityID::Intimidation].descriptionPath = L".\\resources\\textures\\abilityDescription\\intimidation.png";
	a[(int)AbilityID::Intimidation].pitcherPowerPenalty = 1.0f; // 投手へのペナルティ(球威をワンランクダウンさせる)
	a[(int)AbilityID::Intimidation].pitcherBreakBallPenalty = 1.0f; // 変化球へのペナルティ(変化球をワンランクダウンさせる)
	a[(int)AbilityID::Intimidation].activationRate = 30.0f;
	a[(int)AbilityID::Intimidation].power = 3.0f; // 打撃力ボーナス
	a[(int)AbilityID::Intimidation].contact = 3.0f; // ミート力ボーナス
	a[(int)AbilityID::Intimidation].condition = [this]() { return true; }; // 常に発動可能
	a[(int)AbilityID::Intimidation].type = AbilityType::PitcherPenalty;
	
	// 対速球
	a[(int)AbilityID::VsFastBall].name = u8"対速球";
	a[(int)AbilityID::VsFastBall].texturePath = L".\\resources\\textures\\specialAbilityList\\vsFastBall.png";
	a[(int)AbilityID::VsFastBall].descriptionPath = L".\\resources\\textures\\abilityDescription\\vsFastBall.png";
	a[(int)AbilityID::VsFastBall].ballSpeed = 5.0f;
	a[(int)AbilityID::VsFastBall].ballCondition = [this]() { return IsFastBall(); }; // 速球の条件で発動
	a[(int)AbilityID::VsFastBall].activationRate = 30.0f; 
	a[(int)AbilityID::VsFastBall].ballSpeedPenalty = 10.0f; // ペナルティとして球速を下げる
	a[(int)AbilityID::VsFastBall].ballPenaltyCondition = [this]() { return IsBreakingBall(); }; // 変化球の条件でペナルティ
	a[(int)AbilityID::VsFastBall].type = AbilityType::PitchType;

	// 対変化球
	a[(int)AbilityID::VsBreakingBall].name = u8"対変化球";
	a[(int)AbilityID::VsBreakingBall].texturePath = L".\\resources\\textures\\specialAbilityList\\vsBreakingBall.png";
	a[(int)AbilityID::VsBreakingBall].descriptionPath = L".\\resources\\textures\\abilityDescription\\vsBreakingBall.png";
	a[(int)AbilityID::VsBreakingBall].ballSpeed = 5.0f;
	a[(int)AbilityID::VsBreakingBall].ballCondition = [this]() { return IsBreakingBall(); }; // 変化球の条件で発動
	a[(int)AbilityID::VsBreakingBall].activationRate = 30.0f;
	a[(int)AbilityID::VsBreakingBall].ballSpeedPenalty = 10.0f; // ペナルティとして球速を下げる
	a[(int)AbilityID::VsBreakingBall].ballPenaltyCondition = [this]() { return IsFastBall(); }; // 速球の条件でペナルティ
	a[(int)AbilityID::VsBreakingBall].type = AbilityType::PitchType;

	//大器晩成
	a[(int)AbilityID::LateBloomer].name = u8"大器晩成";
	a[(int)AbilityID::LateBloomer].texturePath = L".\\resources\\textures\\specialAbilityList\\lateBloomer.png";
	a[(int)AbilityID::LateBloomer].descriptionPath = L".\\resources\\textures\\abilityDescription\\lateBloomer.png";
	a[(int)AbilityID::LateBloomer].power = 2.0f;
	a[(int)AbilityID::LateBloomer].contact = 2.0f;
	a[(int)AbilityID::LateBloomer].activationRate = 100.0f;
	a[(int)AbilityID::LateBloomer].condition = [this]() { return true; }; // 常に発動可能
	a[(int)AbilityID::LateBloomer].type = AbilityType::Passive;

	//急成長
	a[(int)AbilityID::RapidGrowth].name = u8"急成長";
	a[(int)AbilityID::RapidGrowth].texturePath = L".\\resources\\textures\\specialAbilityList\\rapidGrowth.png";
	a[(int)AbilityID::RapidGrowth].descriptionPath = L".\\resources\\textures\\abilityDescription\\rapidGrowth.png";
	a[(int)AbilityID::RapidGrowth].power = 5.0f;
	a[(int)AbilityID::RapidGrowth].contact = 5.0f;
	a[(int)AbilityID::RapidGrowth].activationRate = 100.0f;
	a[(int)AbilityID::RapidGrowth].condition = [this]() { return GetCurrentRound() <= 3; }; //3ラウンド目まで発動
	a[(int)AbilityID::RapidGrowth].type = AbilityType::Passive;

	//発掘
	a[(int)AbilityID::Excavation].name = u8"発掘";
	a[(int)AbilityID::Excavation].texturePath = L".\\resources\\textures\\specialAbilityList\\excavation.png";
	a[(int)AbilityID::Excavation].descriptionPath = L".\\resources\\textures\\abilityDescription\\excavation.png";
	a[(int)AbilityID::Excavation].shopAppearanceRate = 5.0f; // ショップでの出現率上昇値
	a[(int)AbilityID::Excavation].activationRate = 100.0f;
	a[(int)AbilityID::Excavation].condition = [this]() { return GetCurrentRound() <= 3; }; //3ラウンド目まで発動
	a[(int)AbilityID::Excavation].type = AbilityType::Passive;

	//風の加護
	a[(int)AbilityID::WindBlessing].name = u8"風の加護";
	a[(int)AbilityID::WindBlessing].texturePath = L".\\resources\\textures\\specialAbilityList\\windBlessing.png";
	a[(int)AbilityID::WindBlessing].descriptionPath = L".\\resources\\textures\\abilityDescription\\windBlessing.png";
	a[(int)AbilityID::WindBlessing].activationRate = 100.0f;
	a[(int)AbilityID::WindBlessing].condition = [this]() { return true; }; // 常に発動可能
	a[(int)AbilityID::WindBlessing].type = AbilityType::Passive;

	//割引セール
	a[(int)AbilityID::Sale].name = u8"割引セール";
	a[(int)AbilityID::Sale].texturePath = L".\\resources\\textures\\specialAbilityList\\Sale.png";
	a[(int)AbilityID::Sale].descriptionPath = L".\\resources\\textures\\abilityDescription\\Sale.png";
	a[(int)AbilityID::Sale].shopDiscountRate = 30.0f; // ショップでの割引率
	a[(int)AbilityID::Sale].activationRate = 100.0f;
	a[(int)AbilityID::Sale].condition = [this]() { return GetCurrentRound() <= 3; }; // 3ラウンド目まで発動
	a[(int)AbilityID::Sale].type = AbilityType::Passive;

	//選球眼
	a[(int)AbilityID::SelectEye].name = u8"選球眼";
	a[(int)AbilityID::SelectEye].texturePath = L".\\resources\\textures\\specialAbilityList\\eyeForPitches.png";
	a[(int)AbilityID::SelectEye].descriptionPath = L".\\resources\\textures\\abilityDescription\\eyeForPitches.png";
	a[(int)AbilityID::SelectEye].activationRate = 100.0f;
	a[(int)AbilityID::SelectEye].condition = [this]() { return true; }; // 常に発動可能
	a[(int)AbilityID::SelectEye].type = AbilityType::Passive;

	//不屈の精神
	a[(int)AbilityID::IndomitableSpirit].name = u8"不屈の精神";
	a[(int)AbilityID::IndomitableSpirit].texturePath = L".\\resources\\textures\\specialAbilityList\\indomitableSpirit.png";
	a[(int)AbilityID::IndomitableSpirit].descriptionPath = L".\\resources\\textures\\abilityDescription\\indomitableSpirit.png";
	a[(int)AbilityID::IndomitableSpirit].addBallCount = 5;
	a[(int)AbilityID::IndomitableSpirit].power = 10.0f;
	a[(int)AbilityID::IndomitableSpirit].contact = 10.0f;
	a[(int)AbilityID::IndomitableSpirit].activationRate = 100.0f;
	a[(int)AbilityID::IndomitableSpirit].condition = [this]() { return IsGameOver(); }; // ゲームオーバー時に発動
	a[(int)AbilityID::IndomitableSpirit].type = AbilityType::Passive;
}

void SpecialAbility::Uninitialize()
{
	// シェーダーの解放
	spriteVS.Reset();
	spritePS.Reset();
	spriteInputLayout.Reset();
	// スプライトの解放
	for (int i = 0; i < ABILITY_COUNT; ++i)
	{
		if (abilitySprites[i])
		{
			abilitySprites[i]->iconSprite.reset();
			abilitySprites[i]->descriptionSprite.reset();
			abilitySprites[i]->spriteData.reset();
			abilitySprites[i]->descriptionSpriteData.reset();
		}
		abilitySprites[i].reset();
	}

	for (int i = 0; i < BATTER_COUNT; ++i)
	{
		batterSprites[i].reset();
		batterSpriteData[i].reset();
	}

	fontRenderer.Uninitialize();

	consoleLog = nullptr;
	intro = nullptr;
	delete activeAbilitySound;
	activeAbilitySound = nullptr;
}

void SpecialAbility::Update(float elapsedTime)
{
	int powerBonus = 0;
	int contactBonus = 0;
	int pitcherPowerPenalty = 0;
	int pitcherBreakPenalty = 0;
	int comboPowerBonus = 0;
	
	for (auto& ability : abilities)
	{
		//大器晩成と急成長は条件を満たせば、毎ラウンド発動するので、isActiveThisRoundをtrueにする
		if ((ability.name == u8"大器晩成" || ability.name == u8"急成長") && ability.isOwned && ability.isActiveThisRound && ability.condition && ability.condition() && !isPassiveEffectApplied)
		{
			if (IsRoundClear())
			{
				Player::Instance().IncreaseBaseBatterPower(ability.power);
				Player::Instance().IncreaseBaseBatterContact(ability.contact);
				isPassiveEffectApplied = true;
			}

		}
		if(ability.name == u8"不屈の精神"&& ability.isOwned && ability.isActiveThisRound && ability.condition && ability.condition())
		{
			if (indomitableSpiritActivationCount <= 0)
			{
				ballCount::Instance().IncreaseRemainingBalls(ability.addBallCount);
				isPassiveEffectApplied = true;

				
				indomitableSpiritActivationCount++;
			}
			

			if(IsGameOver() && indomitableSpiritActivationCount > 0)
			{
				
				powerBonus += ability.power;
				contactBonus += ability.contact;

				Player::Instance().ApplyRoundStatBonus(powerBonus + comboPowerBonus, contactBonus);

				if (ballCount::Instance().GetRemainingBalls() <= 0)
				{
					//不屈の精神発動後に、目標ホームラン数に達していたら、ゲームオーバー状態を解除する
					if(HomeRunCount::Instance().IsHomeRunCountExceeded(RoundManager::Instance().GetCurrentTarget()))
					{
						RoundManager::Instance().SetGameOver(false); // ゲームオーバー状態を解除する
						ability.isActiveThisRound = false; // ラウンド中の発動状態も解除する
					}
					//不屈の精神発動後に、目標ホームラン数に達していなかったら、ゲームオーバー状態を維持する
					else
					{
						if (Pitcher::Instance().GetCurrentState() == Pitcher::State::SelectingPitch)
						{
							ability.isActiveThisRound = false; // ラウンド中の発動状態も解除する
						}
					}
				}
			}
		}
		if (ability.type != AbilityType::Passive && ability.isOwned && ability.isActiveThisRound && ability.condition && ability.condition())
		{
			powerBonus += ability.power;
			contactBonus += ability.contact;
			comboPowerBonus += static_cast<int>(ability.comboPowerPerStack * Combo::Instance().GetCurrentCombo());
			pitcherPowerPenalty += static_cast<int>(ability.pitcherPowerPenalty);
			pitcherBreakPenalty += static_cast<int>(ability.pitcherBreakBallPenalty);

		}

		
	}

	Player::Instance().ApplyRoundStatBonus(powerBonus + comboPowerBonus, contactBonus);
	ballSprite::Instance().ApplyAbilityPowerRankDown(pitcherPowerPenalty);
	ballSprite::Instance().ApplyAbilityBreakRankDown(pitcherBreakPenalty);

	TriggerShowAbilities();
	

	if (intro && intro->IsPlaying() && Pitcher::Instance().GetCurrentState() == Pitcher::State::SelectingPitch)
	{
		
		TriggerActiveAbilityAnimation();
		UpdateActiveAbilityAnimation(elapsedTime);

		TriggerActiveBoardAnimation();
		UpdateActiveBoardAnimation(elapsedTime);
	}
	if (Pitcher::Instance().GetCurrentState() == Pitcher::State::Throwing)
	{
		isBoardAnimating = false;
	}

	if(RoundManager::Instance().IsShopState())
	{
		for (auto& ability : abilities)
		{
			ability.isActiveThisRound = false;
		}
	}
}

void SpecialAbility::Render()
{
	ID3D11DeviceContext* dc = Graphics::Instance().GetDeviceContext();
	RenderState* renderState = Graphics::Instance().GetRenderState();
	ScreenScaler& screenScaler = Graphics::Instance().GetScreenScaler();

	dc->VSSetShader(spriteVS.Get(), nullptr, 0);
	dc->PSSetShader(spritePS.Get(), nullptr, 0);
	dc->IASetInputLayout(spriteInputLayout.Get());

	dc->OMSetDepthStencilState(
		renderState->GetDepthStencilState(DepthState::TestOnly), 0);

	if (RoundManager::Instance().IsAbilitySelecting() && RoundManager::Instance().IsShopState()) return;// 能力選択中は描画しない

	//特殊能力のスプライトを描画
	for(int i = 0; i < ABILITY_COUNT; ++i)
	{
		if (abilities[i].isOwned && abilities[i].isActiveThisRound &&
			((abilities[i].condition && abilities[i].condition()) ||
				(abilities[i].ballCondition) ||
				(abilities[i].ballPenaltyCondition)) 
			&& Pitcher::Instance().GetCurrentState() == Pitcher::State::SelectingPitch && RoundManager::Instance().IsPlaying())
		{
			DirectX::XMFLOAT2 scaledIconPosition = screenScaler.Scale(abilitySprites[i]->iconPosition);
			DirectX::XMFLOAT2 scaledIconSize = screenScaler.ScaleSize(abilitySprites[i]->iconSize);

			abilitySprites[i]->iconSprite->render(dc,
				scaledIconPosition.x, scaledIconPosition.y,
				scaledIconSize.x, scaledIconSize.y,
				abilitySprites[i]->spriteData->color.x, abilitySprites[i]->spriteData->color.y, abilitySprites[i]->spriteData->color.z, abilitySprites[i]->spriteData->color.w,
				abilitySprites[i]->spriteData->rotation);
		}
	}

	//右側にアクティブになった特殊能力のアイコンを描画
	if(activeAbilitySpriteData && activeAbilitySprite)
	{
		for (int i = 0; i < ABILITY_COUNT; ++i)
		{
			if (!(showNewActiveAbility[i] && isAnimating && isBoardAnimating)) continue;
		
			//アクティブになった時に表示するボード
			DirectX::XMFLOAT2 scaledActiveBoardPosition = screenScaler.Scale(activeAbilityTargetPosition);
			DirectX::XMFLOAT2 scaledActiveBoardSize = screenScaler.ScaleSize(activeAbilitySpriteData->size);
			activeAbilitySprite->render(dc,
				scaledActiveBoardPosition.x, scaledActiveBoardPosition.y,
				scaledActiveBoardSize.x, scaledActiveBoardSize.y,
				activeAbilitySpriteData->color.x, activeAbilitySpriteData->color.y, activeAbilitySpriteData->color.z, activeAbilitySpriteData->color.w,
				activeAbilitySpriteData->rotation);

			//アクティブになった時に表示するアイコン
			DirectX::XMFLOAT2 scaledActiveIconPosition = screenScaler.Scale(activeAbilityIconCurrentPosition[i]);
			DirectX::XMFLOAT2 scaledActiveIconSize = screenScaler.ScaleSize(activeAbilitySprites[i]->spriteData->size);
			activeAbilitySprites[i]->iconSprite->render(dc,
				scaledActiveIconPosition.x, scaledActiveIconPosition.y,
				scaledActiveIconSize.x, scaledActiveIconSize.y,
				activeAbilitySpriteData->color.x, activeAbilitySpriteData->color.y, activeAbilitySpriteData->color.z, activeAbilitySpriteData->color.w,
				activeAbilitySpriteData->rotation);

			
		}
		
	}

	
	//現在選択されているバッターを取得
	Player::RealBatter currentBatterIndex = Player::Instance().GetSelectedRealBatter();
	selectedBatterIndex = static_cast<int>(currentBatterIndex) - 1;

	if(Pitcher::Instance().GetCurrentState() == Pitcher::State::SelectingPitch && RoundManager::Instance().IsPlaying())
	{
		if (selectedBatterIndex >= 0 && selectedBatterIndex < BATTER_COUNT)
		{
			DirectX::XMFLOAT2 scaledBatterIconPosition = screenScaler.Scale(batterIconPosition);
			DirectX::XMFLOAT2 scaledBatterIconSize = screenScaler.ScaleSize(batterIconSize);
			//選択されているバッターのアイコンを描画
			batterSprites[selectedBatterIndex]->render(dc,
				scaledBatterIconPosition.x, scaledBatterIconPosition.y,
				scaledBatterIconSize.x, scaledBatterIconSize.y,
				batterSpriteData[selectedBatterIndex]->color.x, batterSpriteData[selectedBatterIndex]->color.y, batterSpriteData[selectedBatterIndex]->color.z, batterSpriteData[selectedBatterIndex]->color.w,
				batterSpriteData[selectedBatterIndex]->rotation);
		}


		if (fontRenderer.IsValid())
		{
			/*fontRenderer.DrawTextW(dc, "55", 1300.0f, 200.0f, 1.5f, 1.0f, 1.0f, 1.0f, alpha);*/

			//選択中の選手のパワーとミートの値を取得
			if (selectedBatterIndex >= 0 && selectedBatterIndex < BATTER_COUNT)
			{
				int power = Player::Instance().GetSelectedRealBatterPower();
				int contact = Player::Instance().GetSelectedRealBatterContact();
				// 関数側が inline const RankData& GetPowerRank(int power) const のような場合
				Player::BatterPowerRank powerRank = Player::Instance().GetPowerRank(power);
				Player::BatterContactRank contactRank = Player::Instance().GetContactRank(contact);

				//ランクに応じて色を変える
				switch (powerRank)
				{
				case Player::BatterPowerRank::S:
					powerRankFontData.color = { 1.0f, 1.0f, 1.0f, 1.0f }; // 白
					break;
				case Player::BatterPowerRank::A:
					powerRankFontData.color = { 1.0f, 0.75f, 0.8f, 1.0f }; // 薄ピンク
					break;
				case Player::BatterPowerRank::B:
					powerRankFontData.color = { 1.0f, 0.0f, 0.0f, 1.0f }; // 赤
					break;
				case Player::BatterPowerRank::C:
					powerRankFontData.color = { 1.0f, 0.5f, 0.0f, 1.0f }; // オレンジ
					break;
				case Player::BatterPowerRank::D:
					powerRankFontData.color = { 1.0f, 1.0f, 0.0f, 1.0f }; // 黄色
					break;
				case Player::BatterPowerRank::E:
					powerRankFontData.color = { 0.0f, 1.0f, 0.0f, 1.0f }; // 緑
					break;
				case Player::BatterPowerRank::F:
					powerRankFontData.color = { 0.5f, 0.5f, 0.5f, 1.0f }; // グレー
					break;
				default:
					powerRankFontData.color = { 1.0f, 1.0f, 1.0f, 1.0f }; // デフォルトはホワイト
					break;
				}

				switch (contactRank)
				{
				case Player::BatterContactRank::S:
					contactRankFontData.color = { 1.0f, 1.0f, 1.0f, 1.0f }; // 白
					break;
				case Player::BatterContactRank::A:
					contactRankFontData.color = { 1.0f, 0.75f, 0.8f, 1.0f }; // 薄ピンク
					break;
				case Player::BatterContactRank::B:
					contactRankFontData.color = { 1.0f, 0.0f, 0.0f, 1.0f }; // 赤
					break;
				case Player::BatterContactRank::C:
					contactRankFontData.color = { 1.0f, 0.5f, 0.0f, 1.0f }; // オレンジ
					break;
				case Player::BatterContactRank::D:
					contactRankFontData.color = { 1.0f, 1.0f, 0.0f, 1.0f }; // 黄色
					break;
				case Player::BatterContactRank::E:
					contactRankFontData.color = { 0.0f, 1.0f, 0.0f, 1.0f }; // 緑
					break;
				case Player::BatterContactRank::F:
					contactRankFontData.color = { 0.5f, 0.5f, 0.5f, 1.0f }; // グレー
					break;
				default:
					contactRankFontData.color = { 1.0f, 1.0f, 1.0f, 1.0f }; // デフォルトはホワイト
					break;
				}

				//パワーとミートの値を描画
				auto scaledText = [&](const DirectX::XMFLOAT2& scaledPos, float scaledSize) -> std::pair<DirectX::XMFLOAT2, float>
					{
						return {
							screenScaler.Scale(scaledPos),
							scaledSize * screenScaler.GetUniformScale()
						};
					};

				auto [scaledPowerPos, scaledPowerSize] = scaledText(powerRankFontData.position, powerRankFontData.scale);
				auto [scaledContactPos, scaledContactSize] = scaledText(contactRankFontData.position, contactRankFontData.scale);

				fontRenderer.DrawTextW(dc, GetBatterPowerRankString(powerRank),
					scaledPowerPos.x, scaledPowerPos.y, scaledPowerSize,
					powerRankFontData.color.x, powerRankFontData.color.y, powerRankFontData.color.z, powerRankFontData.color.w);


				fontRenderer.DrawTextW(dc, GetBatterContactRankString(contactRank),
					scaledContactPos.x, scaledContactPos.y, scaledContactSize,
					contactRankFontData.color.x, contactRankFontData.color.y, contactRankFontData.color.z, contactRankFontData.color.w);

			}

		}
	}


	dc->VSSetShader(nullptr, nullptr, 0);
	dc->PSSetShader(nullptr, nullptr, 0);
	dc->IASetInputLayout(nullptr);

	dc->OMSetDepthStencilState(
		renderState->GetDepthStencilState(DepthState::TestAndWrite), 0);

}

void SpecialAbility::RenderAbilityIcons(AbilityID id, const DirectX::XMFLOAT2& position, const DirectX::XMFLOAT2& size, bool isHighlighted)
{
	ScreenScaler& screenScaler = Graphics::Instance().GetScreenScaler();

	int index = static_cast<int>(id);
	if (index < 0 || index >= ABILITY_COUNT) return;
	ID3D11DeviceContext* dc = Graphics::Instance().GetDeviceContext();
	// ハイライトの色を設定
	DirectX::XMFLOAT4 color = DirectX::XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);

	DirectX::XMFLOAT2 hoverSize = size;

	//ホバー中はサイズを少し大きくする
	if (isHighlighted)
	{	
		hoverSize.x *= 1.1f;
		hoverSize.y *= 1.1f;
	}

	
	abilitySprites[index]->iconSprite->render(dc,
		position.x - hoverSize.x / 2.0f, position.y - hoverSize.y / 2.0f,
		hoverSize.x, hoverSize.y,
		color.x, color.y, color.z, color.w,
		abilitySprites[index]->spriteData->rotation);

	//ホバー中に、対応している能力の説明を描画する
	if (isHighlighted)
	{
		DirectX::XMFLOAT2 scaledDescriptionPosition = screenScaler.Scale(abilitySprites[index]->descriptionPosition);
		DirectX::XMFLOAT2 scaledDescriptionSize = screenScaler.ScaleSize(abilitySprites[index]->descriptionSize);
		DirectX::XMFLOAT2 scaledDescriptionCenterPosition = { scaledDescriptionPosition.x - scaledDescriptionSize.x / 2.0f, scaledDescriptionPosition.y - scaledDescriptionSize.y / 2.0f };

		abilitySprites[index]->descriptionSprite->render(dc,
			scaledDescriptionCenterPosition.x, scaledDescriptionCenterPosition.y,
			scaledDescriptionSize.x, scaledDescriptionSize.y,
			color.x, color.y, color.z, color.w,
			abilitySprites[index]->spriteData->rotation);
	}
	
}

void SpecialAbility::RenderPassiveAbilityIcons(AbilityID id, 
	const DirectX::XMFLOAT2& iconPosition, const DirectX::XMFLOAT2& iconSize,
	const DirectX::XMFLOAT2& descriptionPosition, const DirectX::XMFLOAT2& descriptionSize)
{
	ScreenScaler& screenScaler = Graphics::Instance().GetScreenScaler();

	int index = static_cast<int>(id);
	if (index < 0 || index >= ABILITY_COUNT) return;
	ID3D11DeviceContext* dc = Graphics::Instance().GetDeviceContext();
	// ハイライトの色を設定
	DirectX::XMFLOAT4 color = DirectX::XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);

	DirectX::XMFLOAT2 hoverSize = iconSize;


	abilitySprites[index]->iconSprite->render(dc,
		iconPosition.x - hoverSize.x / 2.0f, iconPosition.y - hoverSize.y / 2.0f,
		hoverSize.x, hoverSize.y,
		color.x, color.y, color.z, color.w,
		abilitySprites[index]->spriteData->rotation);

	//ホバー中に、対応している能力の説明を描画する
	
	DirectX::XMFLOAT2 scaledDescriptionPosition = screenScaler.Scale(descriptionPosition);
	DirectX::XMFLOAT2 scaledDescriptionSize = screenScaler.ScaleSize(descriptionSize);
	DirectX::XMFLOAT2 scaledDescriptionCenterPosition = { scaledDescriptionPosition.x - scaledDescriptionSize.x / 2.0f, scaledDescriptionPosition.y - scaledDescriptionSize.y / 2.0f };

	abilitySprites[index]->descriptionSprite->render(dc,
		scaledDescriptionCenterPosition.x, scaledDescriptionCenterPosition.y,
		scaledDescriptionSize.x, scaledDescriptionSize.y,
		color.x, color.y, color.z, color.w,
		abilitySprites[index]->spriteData->rotation);
	
}

bool SpecialAbility::RollActivation(float ratePercent)
{
	if (ratePercent >= 100.0f) return true;
	std::uniform_real_distribution<float> dist(0.0f, 100.0f);
	return dist(rng) < ratePercent;
}

void SpecialAbility::DrawGUI()
{
	if (ImGui::CollapsingHeader("Special Abilities"))
	{
		for (int i = 0; i < ABILITY_COUNT; ++i)
		{
			ImGui::PushID(i);

			// 能力名を表示（16文字幅で整列）
			ImGui::Text("%-16s", abilities[i].name.c_str());
			ImGui::SameLine();

			// ===== 1. 所持 / 未所持ボタン =====
			const char* buttonText = abilities[i].isOwned ? u8"[所持中]" : u8"[未所持]";
			if (ImGui::Button(buttonText))
			{
				abilities[i].isOwned = !abilities[i].isOwned;
			}
			ImGui::SameLine();

			// ===== 2. 発動状態の表示（色分け） =====
			if (abilities[i].isActiveThisRound && abilities[i].condition && abilities[i].condition())
			{
				ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.2f, 1.0f), u8"発動中");
			}
			else
			{
				ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), u8"  --  ");
			}

			// ===== 3. パラメータ編集（折りたたみ） =====
			if (ImGui::TreeNode(u8"詳細設定"))
			{
				ImGui::DragFloat(u8"発動確率(%)", &abilities[i].activationRate, 0.5f, 0.0f, 100.0f, "%.1f");
				ImGui::DragFloat(u8"パワー上昇量", &abilities[i].power, 0.1f, -50.0f, 50.0f, "%.1f");
				ImGui::DragFloat(u8"ミート上昇量", &abilities[i].contact, 0.1f, -50.0f, 50.0f, "%.1f");
				ImGui::DragFloat(u8"連発パワー/スタック", &abilities[i].comboPowerPerStack, 0.1f, -20.0f, 20.0f, "%.1f");
				ImGui::DragFloat(u8"球速ボーナス", &abilities[i].ballSpeed, 0.1f, -20.0f, 20.0f, "%.1f");
				ImGui::DragFloat(u8"球速ペナルティ", &abilities[i].ballSpeedPenalty, 0.1f, 0.0f, 20.0f, "%.1f");
				ImGui::DragFloat(u8"マネーメーカー(%)", &abilities[i].moneyMakerBonus, 1.0f, 0.0f, 100.0f, "%.1f");
				ImGui::DragFloat(u8"一攫千金倍率", &abilities[i].jackPotMultiplier, 0.1f, 1.0f, 10.0f, "%.1f");
				ImGui::DragFloat(u8"威圧感:球威ダウン", &abilities[i].pitcherPowerPenalty, 1.0f, 0.0f, 6.0f, "%.0f");
				ImGui::DragFloat(u8"威圧感:変化量ダウン", &abilities[i].pitcherBreakBallPenalty, 1.0f, 0.0f, 6.0f, "%.0f");
				ImGui::DragFloat(u8"威圧感:球速ダウン", &abilities[i].pitcherBallSpeedPenalty, 0.5f, 0.0f, 30.0f, "%.1f");

				ImGui::TreePop();
			}

			ImGui::PopID();
		}
	}

	if (ImGui::CollapsingHeader("sprite"))
	{
		//バッターアイコン
		ImGui::DragFloat2("iconPosition", &batterIconPosition.x);
		ImGui::DragFloat2("iconSize", &batterIconSize.x);
		ImGui::Separator();

	}

	if (ImGui::CollapsingHeader("font"))
	{
		ImGui::DragFloat2("powerFontPos", &powerRankFontData.position.x);
		ImGui::DragFloat2("contactFontPos", &contactRankFontData.position.x);
		ImGui::Separator();
		ImGui::DragFloat("powerFontSize", &powerRankFontData.scale, 0.1f, 0.1f, 10.0f, "%.1f");
		ImGui::DragFloat("contactFontSize", &contactRankFontData.scale, 0.1f, 0.1f, 10.0f, "%.1f");
	}
}

void SpecialAbility::RollRoundActivation()
{
	for (auto& ability : abilities)
	{
		if (ability.isOwned)
		{
			ability.isActiveThisRound = RollActivation(ability.activationRate);
			isPassiveEffectApplied = false; // パッシブ効果の適用フラグをリセット
		}
		else
		{
			ability.isActiveThisRound = false;
		}
	}

	animationCount = 0; // アニメーションカウントをリセット
}

float SpecialAbility::GetBallVelocityBonus() const
{
	float ballSpeedBonus = 1.0f;

	for(auto& ability : abilities)
	{
		if (ability.isOwned && ability.isActiveThisRound)
		{
			if (ability.ballCondition && ability.ballCondition())
			{
				//ボーナスをパーセントに変換して加算する
				ballSpeedBonus += (ability.ballSpeed / 100.0f);

				if(consoleLog)
				{
					consoleLog->push_back(u8"球速ボーナス発動: " + ability.name);
				}

			}
			else if (ability.ballPenaltyCondition && ability.ballPenaltyCondition())
			{
				ballSpeedBonus -= (ability.ballSpeedPenalty / 100.0f);

				if(consoleLog)
				{
					consoleLog->push_back(u8"球速ペナルティ発動: " + ability.name);
				}
			}
		}
	}

	return ballSpeedBonus;
}

float SpecialAbility::GetShopAppearanceRate() const
{
	float shopRateBonus = 0.0f;
	for (auto& ability : abilities)
	{
		if (ability.isOwned)
		{
			//ショップ出現率ボーナスを加算する条件をチェック
			if (ability.condition && ability.condition())
			{
				if (IsRoundClear())
				{
					shopRateBonus += ability.shopAppearanceRate;
				}
			}
		}
	}
	return shopRateBonus;
}

float SpecialAbility::GetShopDisCountRate() const
{
	float shopDiscountBonus = 0.0f;
	for(auto& ability : abilities)
	{
		if(ability.isOwned)
		{
			if(ability.condition && ability.condition())
			{
				if (IsRoundClear())
				{
					shopDiscountBonus += (ability.shopDiscountRate / 100.0f);
				}
			}
		}
	}
	return shopDiscountBonus;
}

float SpecialAbility::GetMoneyMakerBonus() const
{
	float moneyBonus = 0.0f;
	
	for (auto& ability : abilities)
	{
		if (ability.isOwned && ability.isActiveThisRound)
		{
			if (ability.condition && ability.condition() && ability.isMoneyMakerActive)
			{
				moneyBonus += (ability.moneyMakerBonus / 100.0f);
				if (consoleLog)
				{
					consoleLog->push_back(u8"マネーメーカー発動: " + ability.name);
				}
			}
		}
	}
	
	return moneyBonus;
}

float SpecialAbility::RollJackPotMultiplier()
{
	float multiplier = 1.0f;
	for (auto& ability : abilities)
	{
		if (ability.isOwned && ability.isActiveThisRound)
		{
			if(RollActivation(ability.jackPotChance))
			{
				multiplier *= ability.jackPotMultiplier;
				if (consoleLog)
				{
					consoleLog->push_back(u8"一攫千金発動: " + ability.name);
				}
			}
		}
	}
	return multiplier;
}

void SpecialAbility::TriggerShowAbilities()
{
	float startX = 10.0f;
	float spacingX = 180.0f;

	for (int i = 0; i < ABILITY_COUNT; ++i)
	{
		auto& ability = abilities[i];
		if (ability.isOwned && ability.isActiveThisRound
			&& ((ability.condition && ability.condition()) || 
				(ability.ballCondition) || 
				(ability.ballPenaltyCondition)))
		{
			abilitySprites[i]->iconPosition = { startX, 1000.0f };
			abilitySprites[i]->iconSize = { 180.0f, 30.0f };
			startX += spacingX;
		}
	}
}

void SpecialAbility::TriggerActiveAbilityAnimation()
{
	//アクティブになった能力のアイコンを右側に表示する
	float startY = 400.0f;
	float spacingY = 90.0f;
	
	if (!isAnimating)
	{
		for (int i = 0; i < ABILITY_COUNT; ++i) showNewActiveAbility[i] = false;
	}

	bool newActive = false;
	bool showNewActive[ABILITY_COUNT] = {  };

	//アクティブになった能力のアイコンを右側に表示する
	for(int i = 0; i < ABILITY_COUNT; ++i)
	{
		auto& ability = abilities[i];

		bool now = ability.isOwned && ability.isActiveThisRound
			&& ((ability.condition && ability.condition())
				|| (ability.ballCondition)
				|| (ability.ballPenaltyCondition));

		//前回の状態と現在の状態を比較して、新しくアクティブになった能力を検出する
		//(前回は非アクティブで、現在はアクティブになった場合)
		if (now && !wasActive[i])
		{
			newActive = true;
			showNewActive[i] = true;
		}
		
		wasActive[i] = now;//前回の状態を保存する

	}

	//新しくアクティブになった能力がある場合、アニメーションを開始する
	if (newActive)
	{
		activeCount = 0;
		for(int i = 0; i < ABILITY_COUNT; ++i)
		{
			//新しくアクティブになった能力のアイコンを表示するフラグを更新する
			showNewActiveAbility[i] = showNewActive[i];

			if (showNewActive[i])
			{
				float targetY = startY + (activeCount * spacingY);
				activeAbilityIconStartPosition[i] = { 2000.0f, targetY };
				activeAbilityIconTargetPosition[i] = { 1435.0f, targetY };
				activeCount++;
			}
		}

		if(activeAbilitySound)
		{
			activeAbilitySound->PlayOneShot();
		}

		isAnimating = true;
		animationCount = 1;
		abilityIconAnimationTime = 0.0f;
	}

}

void SpecialAbility::UpdateActiveAbilityAnimation(float elapsedTime)
{
	if (isAnimating)
	{
		abilityIconAnimationTime += elapsedTime;

		float time = abilityIconAnimationTime / ANIMATION_DURATION;// アニメーションの進行度（0.0～1.0）

		for (int i = 0; i < ABILITY_COUNT; ++i)
		{
			if (time <= 0.0f)
			{
				activeAbilityIconCurrentPosition[i] = activeAbilityIconStartPosition[i];
			}

			if (time < 1.0f)
			{
				if (time < 0.2f)
				{
					float t = time / 0.2f;// 0.2秒で移動
					activeAbilityIconCurrentPosition[i] = UiEasing::Lerp(
						activeAbilityIconStartPosition[i],
						activeAbilityIconTargetPosition[i],
						t, UiEasing::EasingType::OutBack);
				}
				else if (time > 0.8f)
				{
					float t = (time - 0.8f) / 0.2f;// 0.2秒で移動
					activeAbilityIconCurrentPosition[i] = UiEasing::Lerp(
						activeAbilityIconTargetPosition[i],
						activeAbilityIconStartPosition[i],
						t, UiEasing::EasingType::InBack);
				}
				else
				{
					//アニメーションが終わったら、アイコンの位置をターゲット位置に固定する
					activeAbilityIconCurrentPosition[i] = activeAbilityIconTargetPosition[i];
				}
			}
			else
			{
				isAnimating = false;
				activeAbilityIconCurrentPosition[i] = activeAbilityIconStartPosition[i];
			}
		}
	}
}

void SpecialAbility::TriggerActiveBoardAnimation()
{
	float startY = 310.0f;

	//アクティブになった能力があれば、ボードのアニメーションを開始する
	if (!isBoardAnimating && isAnimating)
	{
		activeAbilityStartPosition = { 2000.0f, startY };
		activeAbilityTargetPosition = { 1400.0f, startY };
		isBoardAnimating = true;
		abilityBoardAnimationTime = 0.0f;
	}
	
}

void SpecialAbility::UpdateActiveBoardAnimation(float elapsedTime)
{
	if (isBoardAnimating)
	{
		abilityBoardAnimationTime += elapsedTime;
		float time = abilityBoardAnimationTime / ANIMATION_DURATION;// アニメーションの進行度（0.0～1.0）
		if (time < 1.0f)
		{
			if (time <= 0.0f)
			{
				activeAbilityCurrentPosition = activeAbilityStartPosition;
			}

			if (time < 0.2f)
			{
				float t = time / 0.2f;// 0.2秒で移動
				activeAbilityCurrentPosition = UiEasing::Lerp(
					activeAbilityStartPosition,
					activeAbilityTargetPosition,
					t, UiEasing::EasingType::OutBack);
			}
			else if (time > 0.8f)
			{
				float t = (time - 0.8f) / 0.2f;// 0.2秒で移動
				activeAbilityCurrentPosition = UiEasing::Lerp(
					activeAbilityTargetPosition,
					activeAbilityStartPosition,
					t, UiEasing::EasingType::InBack);
			}
			else
			{
				//アニメーションが終わったら、アイコンの位置をターゲット位置に固定する
				activeAbilityCurrentPosition = activeAbilityTargetPosition;
			}
		}
		else
		{
			isBoardAnimating = false;
			activeAbilityCurrentPosition = activeAbilityStartPosition;
		}
	}
}
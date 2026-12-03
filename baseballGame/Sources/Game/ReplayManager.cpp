#include "pch.h"
#include "ReplayManager.h"
#include "ballDistance.h"
#include "HomeRunCount.h"
#include "Ball.h"


void ReplayManager::Initialize()
{
	replayFrames.clear();
	savedReplayList.clear();
	recordingStartTime = 0.0f;
	homeRunHitTime = 0.0f;
	saveTimeRemaining = 0.0f;
	recordElapsedTime = 0.0f;
	isRecording = false;
	isPendingSave = false;
	hasLooped = false;
	hasEverLooped = false;
	hasClearedRecording = false;
	trailDelayTime = 0.0f;
	trailDelayDuration = 1.0f;
	StopPlayback();
	
}

void ReplayManager::Uninitialize()
{
	replayFrames.clear();
	savedReplayList.clear();
	recordingStartTime = 0.0f;
	homeRunHitTime = 0.0f;
	saveTimeRemaining = 0.0f;
	isRecording = false;
	isPendingSave = false;
	consoleLog = nullptr;
	StopPlayback();
}

void ReplayManager::StartRecording(float startTime)
{
	replayFrames.clear();//リプレイデータをクリア
	recordingStartTime = startTime;//記録開始時間を設定
	homeRunHitTime = 0.0f;//ホームラン着弾時間をリセット
	saveTimeRemaining = 0.0f;//保存までの残り時間をリセット
	isRecording = true;//記録中フラグを立てる
	isPendingSave = false;//保存待機中フラグをリセット
	recordElapsedTime = 0.0f;//記録中の経過時間をリセット
	hasClearedRecording = false;//録画をクリアしたかどうかのフラグをリセット

	if(consoleLog)
	{
		consoleLog->push_back(u8"録画を開始しました");
	}
}

void ReplayManager::RecordFrame(const ReplayFrame& frame, float elapsedTime)
{
	if (isRecording)
	{
		recordElapsedTime += elapsedTime;//記録中の経過時間を更新

		//2フレームに1回だけ記録する（フレームレートが144fpsの場合、約72fpsで記録される）
		if (replayFrames.empty() || recordElapsedTime - replayFrames.back().time >= 0.0139f)//0.0139秒ごとに記録する（72fps相当）
		{
			ReplayFrame f = frame;
			f.time = recordElapsedTime;//フレームの時間を記録中の経過時間に設定
			replayFrames.push_back(f);//リプレイデータを追加
		}

		
	}
}

void ReplayManager::OnHomeRunHit()
{
	if (isRecording)
	{
		homeRunHitTime = replayFrames.back().time;//ホームラン着弾時間を記録
		isPendingSave = true;//保存待機中フラグを立てる
		saveTimeRemaining = 1.0f;//1秒後に保存する

		if(consoleLog)
		{
			consoleLog->push_back(u8"ホームラン着弾！");
		}
	}
}

void ReplayManager::OnHit()
{
	if (isRecording)
	{
		homeRunHitTime = replayFrames.back().time;//ヒット着弾時間を記録
		isPendingSave = true;//保存待機中フラグを立てる
		saveTimeRemaining = 1.0f;//1秒後に保存する
		if(consoleLog)
		{
			consoleLog->push_back(u8"ヒット着弾！");
		}
	}
}

void ReplayManager::SaveRecording(float elapsedTime)
{
	if (isPendingSave)
	{
		//saveTimeRemaining -= elapsedTime;//保存までの残り時間を減らす

		bool isFinished = Ball::Instance().GetHasCollidedWithFence() || Ball::Instance().GetHasCollidedWithGround();

		bool isHomeRun = (Ball::Instance().GetHasPassedHomeRunZone() && isFinished) || Ball::Instance().GetHasCollidedWithPole();

		//普通のヒット判定
		bool isHit = isFinished && !Ball::Instance().GetIsFoulConfirmed();

		//ボールのコライダーの速度を取得
		Ball& ball = Ball::Instance();
		physx::PxVec3 ballVelocity = ball.GetBallCollider()->getLinearVelocity();

		//ボールの速度が2.0m/s以下になったら保存する
		if (ballVelocity.magnitude() <= 2.0f)
		{
			
			isPendingSave = false;//保存待機中フラグをリセット
			isRecording = false;//記録中フラグをリセット

			//最高飛距離を更新していたら録画データを保存する
			if(BallDistance::Instance().HasUpdatedMaxDistance())
			{
				//最高飛距離を更新していたら録画データを保存する
				savedReplayList = std::move(replayFrames);//保存の瞬間に一時的に2倍になるので、replayFramesをmoveすることでメモリの再確保を防ぐ
				replayFrames.clear();//保存後にreplayFramesをクリア
				if(consoleLog)
				{
					consoleLog->push_back(u8"最高飛距離を更新したため、録画を保存しました");
					consoleLog->push_back(u8"保存されたリプレイのフレーム数: " + std::to_string(savedReplayList.size()) + "\n");
				}
			}
			//ヒットの時に最高飛距離を更新しても、ホームランをすでに打っていれば保存しない
			else if(BallDistance::Instance().HasUpdatedMaxDistance() && HomeRunCount::Instance().GetTotalHomeRunCount() > 0 && isHit)
			{
				replayFrames.clear();//最高飛距離を更新していなければ保存しない
				if(consoleLog)
				{
					consoleLog->push_back(u8"ヒット時に最高飛距離を更新しても、ホームランをすでに打っているため、録画は保存されませんでした");
				}
			}
			else
			{
				replayFrames.clear();//最高飛距離を更新していなければ保存しない
				if(consoleLog)
				{
					consoleLog->push_back(u8"最高飛距離を更新していないため、録画は保存されませんでした");
				}
			}

		}
	}
}

void ReplayManager::ClearRecording()
{
	if(!hasClearedRecording)
	{
		hasClearedRecording = true;
		replayFrames.clear();//リプレイデータをクリア
		recordingStartTime = 0.0f;//記録開始時間をリセット
		homeRunHitTime = 0.0f;//ホームラン着弾時間をリセット
		saveTimeRemaining = 0.0f;//保存までの残り時間をリセット
		isRecording = false;//記録中フラグをリセット
		isPendingSave = false;//保存待機中フラグをリセット
		trailDelayTime = 0.0f; // トレイル遅延時間をリセット

		if (consoleLog)
		{
			consoleLog->push_back(u8"録画をクリアしました");
		}
	}
}

void ReplayManager::StartPlayback()
{
	if (!savedReplayList.empty())
	{
		isPlaying = true;
		playbackTime = 0.0f;
		playbackIndex = 0;
		hasLooped = false;
		hasEverLooped = false;
		trailDelayTime = 0.0f; // トレイル遅延時間をリセット
		currentPlaybackFrame = savedReplayList.front();//最初のフレームを設定
		if(consoleLog)
		{
			consoleLog->push_back(u8"リプレイ再生を開始しました");
		}
	}
	else
	{
		isPlaying = false;
		if(consoleLog)
		{
			consoleLog->push_back(u8"再生可能なリプレイがありません");
		}
		return;
	}
}

void ReplayManager::UpdatePlayback(float elapsedTime)
{
	if(!isPlaying || savedReplayList.empty()) return;

	hasLooped = false;

	playbackTime += elapsedTime * playbackSpeed;//再生時間・再生速度を更新

	const float lastTime = savedReplayList.back().time;//最後のフレームの時間


	if (playbackTime >= lastTime)
	{
		if (isLoopPlayback)
		{
			playbackTime = 0.0f;
			playbackIndex = 0;
			hasLooped = true;
			hasEverLooped = true;
			trailDelayTime = 0.0f; // トレイル遅延時間をリセット
			currentPlaybackFrame = savedReplayList.front();
			if(consoleLog)
			{
				consoleLog->push_back(u8"リプレイ再生をループしました");
			}
		}
		else
		{
			playbackTime = lastTime;
			currentPlaybackFrame = savedReplayList.back();
			isPlaying = false;
			if(consoleLog)
			{
				consoleLog->push_back(u8"リプレイ再生が終了しました");
			}
			return;
		}
	}

	//現在時間が含まれる区間のフレームを探す
	while(playbackIndex + 1 < savedReplayList.size() && savedReplayList[playbackIndex + 1].time <= playbackTime)
	{
		playbackIndex++;
	}

	const ReplayFrame& a = savedReplayList[playbackIndex];

	//次のフレームが存在する場合は補間を行う
	if(playbackIndex + 1 < savedReplayList.size())
	{
		const ReplayFrame& b = savedReplayList[playbackIndex + 1];
		float t = (playbackTime - a.time) / (b.time - a.time);
		currentPlaybackFrame = LerpFrame(a, b, t);
	}
	else
	{
		currentPlaybackFrame = a;
	}

	//リプレイ再生中にボールのトレイルを構築する処理

	if (currentPlaybackFrame.hasCollidedWithBat)
	{
		trailDelayTime += elapsedTime;

		if(trailDelayTime >= trailDelayDuration)
		{
			trailDelayTime = trailDelayDuration; // 遅延時間を最大値に制限

			std::deque<DirectX::XMFLOAT3> replayTrail;
			const size_t maxTrailPoints = 1000; // 最大トレイルポイント数

			for (int i = static_cast<int>(playbackIndex); i >= 0 && replayTrail.size() < maxTrailPoints; --i)
			{
				// 打球前のフレームに達したらトレイルの記録を中断
				if (!savedReplayList[i].hasCollidedWithBat) break;

				replayTrail.push_front(savedReplayList[i].ballPosition);
			}

			replayTrail.push_back(currentPlaybackFrame.ballPosition);
			Ball::Instance().SetBallTrail(replayTrail);//ボールのトレイルを設定
		}
	}
	else
	{
		Ball::Instance().ClearBallTrail();//ボールのトレイルをクリア
	}
}

//2つのフレーム間を補間する関数
ReplayFrame ReplayManager::LerpFrame(const ReplayFrame& frame1, const ReplayFrame& frame2, float t)
{
	using namespace DirectX;

	ReplayFrame result;
	result.time = frame1.time + (frame2.time - frame1.time) * t;//時間の線形補間

	//位置の線形補間
	XMStoreFloat3(&result.pitcherPosition, XMVectorLerp(XMLoadFloat3(&frame1.pitcherPosition), XMLoadFloat3(&frame2.pitcherPosition), t));
	//XMStoreFloat3(&result.pitcherRotation, XMVectorLerp(XMLoadFloat3(&frame1.pitcherRotation), XMLoadFloat3(&frame2.pitcherRotation), t));
	if(frame1.pitcherCurrentAnimationIndex == frame2.pitcherCurrentAnimationIndex)
	{
		//アニメーションインデックスが同じ場合は、アニメーションタイムを補間
		result.pitcherCurrentAnimationIndex = frame1.pitcherCurrentAnimationIndex;
		result.pitcherAnimationTime = frame1.pitcherAnimationTime + (frame2.pitcherAnimationTime - frame1.pitcherAnimationTime) * t;
	}
	else
	{
		result.pitcherCurrentAnimationIndex = (t < 0.5f) ? frame1.pitcherCurrentAnimationIndex : frame2.pitcherCurrentAnimationIndex;
		result.pitcherAnimationTime = (t < 0.5f) ? frame1.pitcherAnimationTime : frame2.pitcherAnimationTime;
	}
	result.hasThrownBall = (t < 0.5f) ? frame1.hasThrownBall : frame2.hasThrownBall;

	XMStoreFloat3(&result.batterPosition, XMVectorLerp(XMLoadFloat3(&frame1.batterPosition), XMLoadFloat3(&frame2.batterPosition), t));
	//XMStoreFloat3(&result.batterRotation, XMVectorLerp(XMLoadFloat3(&frame1.batterRotation), XMLoadFloat3(&frame2.batterRotation), t));
	if(frame1.batterCurrentAnimationIndex == frame2.batterCurrentAnimationIndex)
	{//アニメーションインデックスが同じ場合は、アニメーションタイムを補間
		result.batterCurrentAnimationIndex = frame1.batterCurrentAnimationIndex;
		result.batterAnimationTime = frame1.batterAnimationTime + (frame2.batterAnimationTime - frame1.batterAnimationTime) * t;
	}
	else
	{
		result.batterCurrentAnimationIndex = (t < 0.5f) ? frame1.batterCurrentAnimationIndex : frame2.batterCurrentAnimationIndex;
		result.batterAnimationTime = (t < 0.5f) ? frame1.batterAnimationTime : frame2.batterAnimationTime;
	}

	result.hasCollidedWithBat = (t < 0.5f) ? frame1.hasCollidedWithBat : frame2.hasCollidedWithBat;

	XMStoreFloat3(&result.ballPosition, XMVectorLerp(XMLoadFloat3(&frame1.ballPosition), XMLoadFloat3(&frame2.ballPosition), t));
	//XMStoreFloat3(&result.ballVelocity, XMVectorLerp(XMLoadFloat3(&frame1.ballVelocity), XMLoadFloat3(&frame2.ballVelocity), t));
	XMStoreFloat4(&result.ballRotation, XMQuaternionSlerp(XMLoadFloat4(&frame1.ballRotation), XMLoadFloat4(&frame2.ballRotation), t));

	//打球速度と打球角度の補間
	result.ballSpeedKmh = frame1.ballSpeedKmh + (frame2.ballSpeedKmh - frame1.ballSpeedKmh) * t;//打球速度の線形補間

	result.ballLaunchAngleDegrees = frame1.ballLaunchAngleDegrees + (frame2.ballLaunchAngleDegrees - frame1.ballLaunchAngleDegrees) * t;//打球角度の線形補間

	return result;
}

void ReplayManager::DrawGUI()
{
	if (ImGui::CollapsingHeader("Replay Manager"))
	{
		ImGui::Text("Recording: %s", isRecording ? "Yes" : "No");
		ImGui::Text("Pending Save: %s", isPendingSave ? "Yes" : "No");
		ImGui::Text("Save Time Remaining: %.2f", saveTimeRemaining);
		ImGui::Text("Saved Replay Frames: %zu", savedReplayList.size());
		ImGui::Text("Playback Time: %.2f", playbackTime);
		ImGui::Text("Is Playing: %s", isPlaying ? "Yes" : "No");
		ImGui::Text("Loop Playback: %s", isLoopPlayback ? "Yes" : "No");

		//バットに当たっているかを表示
		if (isPlaying && !savedReplayList.empty())
		{
			ImGui::Text("Has Collided With Bat: %s", currentPlaybackFrame.hasCollidedWithBat ? "Yes" : "No");
		}
		else
		{
			ImGui::Text("Has Collided With Bat: N/A");
		}
	}
}
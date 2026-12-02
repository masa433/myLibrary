#include "pch.h"
#include "scene_title.h"
#include "camera.h"
#include "Graphics.h"
#include "RenderContext.h"
#include "misc.h"
#include "stage.h"
#include "input.h"
#include "sceneTransition.h"
#include "devmidi.h"
#include "shader.h"
#include "GameModeManager.h"
#include "SettingManager.h"


void scene_title::initialize()
{
	initializationFailed = false;
	HRESULT hr = S_OK;
	ID3D11Device* device = Graphics::Instance().GetDevice();
	ID3D11DeviceContext* startupContext = Graphics::Instance().GetDeviceContext();
	if (!device || !startupContext) { initializationFailed = true; OutputDebugStringA("scene_title initialization failed: D3D device/context is null\n"); return; }

    // カメラ設定をここに移動
    float screenWidth = Graphics::Instance().GetScreenWidth();
    float screenHeight = Graphics::Instance().GetScreenHeight();

    Camera& camera = Camera::Instance();
    camera.SetPerspectiveFov(
        DirectX::XMConvertToRadians(45.0f),
        screenWidth / screenHeight,
        camera_near_z,
        camera_far_z
    );

    cameraController.SetEyeAndFocus(
        { 0.0f, 5.0f, -15.0f },   // eye
        { 0.0f, 1.0f, 10.0f }     // focus（ステージのどこを見せたいか）
    );
    cameraController.SetFov(DirectX::XMConvertToRadians(45.0f));
    cameraController.SyncControllerToCamera(camera);

	//	定数バッファ作成
	{
		D3D11_BUFFER_DESC buffer_desc{};
		buffer_desc.Usage = D3D11_USAGE_DEFAULT;
		buffer_desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;

		buffer_desc.ByteWidth = sizeof(scene_constants);
		hr = device->CreateBuffer(&buffer_desc, nullptr, constant_buffer.ReleaseAndGetAddressOf());
		_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

		buffer_desc.ByteWidth = sizeof(light_constants);
		hr = device->CreateBuffer(&buffer_desc, nullptr, light_constant_buffer.ReleaseAndGetAddressOf());
		_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

		buffer_desc.ByteWidth = sizeof(hemisphere_light_constants);
		hr = device->CreateBuffer(&buffer_desc, nullptr, hemisphere_light_constant_buffer.ReleaseAndGetAddressOf());
		_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

		buffer_desc.ByteWidth = sizeof(fog_constants);
		hr = device->CreateBuffer(&buffer_desc, nullptr, fog_constant_buffer.ReleaseAndGetAddressOf());
		_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

		buffer_desc.ByteWidth = sizeof(post_effect_constants);
		hr = device->CreateBuffer(&buffer_desc, nullptr, post_effect_constant_buffer.ReleaseAndGetAddressOf());
		_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

		buffer_desc.ByteWidth = sizeof(shadow_quality_constants);
		hr = device->CreateBuffer(&buffer_desc, nullptr, shadow_quality_constant_buffer.ReleaseAndGetAddressOf());
		_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));
	}

	//スカイレンダラーの初期化
	{
		skyRenderer.Initialize(device);

		skyRenderer.auto_advance_time = false;
		skyRenderer.time_of_day = 14.0f; // 初期の昼間設定（14時）
		skyRenderer.cloud_scale = 10.0f; // 雲のスケールを大きくして雲の模様をはっきりさせる
		skyRenderer.cloud_speed = 0.2f; // 雲の速度を少し速くする
	}

	//シャドウレンダラーの初期化
	shadowRenderer.Initialize();

	//シーン描画用のバッファ生成
	{
		Microsoft::WRL::ComPtr<ID3D11Texture2D> color_buffer{};
		D3D11_TEXTURE2D_DESC texture2d_desc{};
		texture2d_desc.Width = static_cast<UINT>(Graphics::Instance().GetScreenWidth());
		texture2d_desc.Height = static_cast<UINT>(Graphics::Instance().GetScreenHeight());
		texture2d_desc.MipLevels = 1;
		texture2d_desc.ArraySize = 1;
		texture2d_desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
		texture2d_desc.SampleDesc.Count = 1;
		texture2d_desc.SampleDesc.Quality = 0;
		texture2d_desc.Usage = D3D11_USAGE_DEFAULT;
		texture2d_desc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
		texture2d_desc.CPUAccessFlags = 0;
		texture2d_desc.MiscFlags = 0;
		hr = device->CreateTexture2D(&texture2d_desc, nullptr, color_buffer.ReleaseAndGetAddressOf());
		_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

		//レンダーターゲットビュー生成
		hr = device->CreateRenderTargetView(color_buffer.Get(), nullptr, scene_render_target_view.ReleaseAndGetAddressOf());
		_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

		//シェーダーリソースビュー生成
		hr = device->CreateShaderResourceView(color_buffer.Get(), nullptr, scene_shader_resource_view.ReleaseAndGetAddressOf());
		_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));
	}

	//ブルームレンダラー初期化
	bloomRenderer.Initialize(device, scene_shader_resource_view.Get(), Graphics::Instance().GetScreenWidth(), Graphics::Instance().GetScreenHeight());


	ID3D11DeviceContext* context = Graphics::Instance().GetDeviceContext();

	D3D11_INPUT_ELEMENT_DESC input_element_desc[] =
	{
		{ "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT,   0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{ "COLOR",    0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,       0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0 },
	};
	create_vs_from_cso(device, ".\\resources\\shader\\sprite_vs.cso", spriteVS.ReleaseAndGetAddressOf(), spriteInputLayout.ReleaseAndGetAddressOf(),
		input_element_desc, _countof(input_element_desc));
	create_ps_from_cso(device, ".\\resources\\shader\\sprite_ps.cso", spritePS.ReleaseAndGetAddressOf());
	if (!spriteVS || !spritePS || !spriteInputLayout) { initializationFailed = true; OutputDebugStringA("scene_title initialization failed: sprite shader unavailable\n"); return; }

	//FXAA用のシェーダーをロード
	create_ps_from_cso(device, ".\\resources\\shader\\fast_approximate_anti_aliasing_ps.cso", fast_approximate_anti_aliasing_pixel_shader.ReleaseAndGetAddressOf());

	fast_approximate_anti_aliasing_sprite = std::make_unique<sprite>(device, scene_shader_resource_view.Get());

	logoSpriteData = std::make_unique<SpriteData>();
	logoSpriteData->texturePath = L".\\resources\\textures\\titleLogo.png";
	logoSpriteData->position = { logoPosition.x, logoPosition.y };
	logoSpriteData->size = logoSize;
	logoSpriteData->rotation = 0.0f;
	logoSpriteData->color = logoColor;
	logoSprite = std::make_unique<sprite>(device, context, logoSpriteData->texturePath.c_str());

	logoInitialPosition = logoPosition;
	logoTargetPosition = { logoPosition.x,logoPosition.y + 75.0f };

	// ロゴ画像が見つからない場合はロゴだけを省略し、タイトル UI の初期化は続行する。
	if (!logoSprite || !logoSprite->IsValid())
	{
		OutputDebugStringW(L"scene_title: titleLogo texture unavailable; continuing without logo\n");

		// リリース時などに、ポップアップでエラーを明確に知らせてから落とす（または安全に処理する）
		MessageBoxW(nullptr, L"タイトルロゴのテクスチャが見つからないか、読み込みに失敗しました。\nresourcesフォルダを確認してください。", L"エラー", MB_OK | MB_ICONERROR);

		logoSprite.reset();
	}
	else
	{
		OutputDebugStringA("scene_title: titleLogo texture loaded successfully\n");
	}

	//	ステージ初期化
	//if (!Physics::Instance().Initialize()) { initializationFailed = true; return; }
	stage::Instance().initializeModel();
	//if (!stage::Instance().IsInitialized()) { initializationFailed = true; return; }


	hexTransitionEffect.Initialize();
	isChangingScene = false;
	enableShadows = true;
	enableShadowTime = 0.0f;
	enableShadowDuration = 1.0f;

	buttonManager.Initialize();

	SettingManager::Instance().Initialize(device, context);
	
	//devmidiInit();

	titleBGM = Audio::Instance().LoadAudioSource(".\\resources\\sounds\\BGM\\TitleBGM.wav", SoundType::BGM);
	isBGMPlaying = false;

	LoadSetting();
}

void scene_title::update(float elapsed_time)
{
	if (initializationFailed) return;
	// Ctrl + S で設定保存
	ImGuiIO& io = ImGui::GetIO();
	if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_S))
	{
		SaveSetting();
	}

	if (titleBGM && !isBGMPlaying)
	{
		titleBGM->StartFadeIn(0.5f, true);
		isBGMPlaying = true;
	}

	if(titleBGM)
	{
		titleBGM->Update();
		titleBGM->UpdateFadeIn(elapsed_time);
	}

	//HOMEキーを押したらIMGUIの表示・非表示を切り替える
	static bool prevHomePressed = false;
	bool homePressed = (GetKeyState(VK_HOME) & 0x8000) != 0;
	if (homePressed && !prevHomePressed)
	{
		showGUI = !showGUI;
	}
	prevHomePressed = homePressed;

	Camera& camera = Camera::Instance();
	float screenWidth = static_cast<float>(Graphics::Instance().GetScreenWidth());
	float screenHeight = static_cast<float>(Graphics::Instance().GetScreenHeight());

	cameraController.Update(elapsed_time);
	cameraController.SyncControllerToCamera(camera);
	camera.SetPerspectiveFov(
		cameraController.GetCurrentFov(),
		screenWidth / screenHeight,
		camera_near_z, camera_far_z
	);
	cameraPosition = camera.GetEye();

	//Physics::Instance().Update(elapsed_time);

	stage::Instance().update(elapsed_time);

	if(SettingManager::Instance().IsOpen())
	{
		SettingManager::Instance().Update(elapsed_time);
	}

	//	スカイレンダラー更新
	skyRenderer.Update(elapsed_time);
	//	太陽光の方向を取得してライト定数バッファに反映
	directional_light_direction = skyRenderer.GetSunDirectionToLight();

	//	シャドウレンダラー更新
	shadowRenderer.SetDirectionalLight(directional_light_direction, directional_light_color, directional_light_intensity);

	if(!isChangingScene && !SettingManager::Instance().IsOpen())
	{
		buttonManager.Update(elapsed_time);
	}


	if(!isChangingScene)
	{
		if (buttonManager.IsStartRequested())
		{
			GameModeManager::Instance().ChangeMode(GameMode::Game);
			isChangingScene = true;
			hexTransitionEffect.Start(1.0f);
			buttonManager.ResetStartRequest(false);
		}
		else if (buttonManager.IsFreeBattingRequested())
		{
			GameModeManager::Instance().ChangeMode(GameMode::FreeBatting);
			isChangingScene = true;
			hexTransitionEffect.Start(1.0f);
			buttonManager.ResetFreeBattingRequest(false);
		}
		else if(buttonManager.IsSettingsRequested())
		{
			SettingManager::Instance().Open();
			buttonManager.ResetSettingsRequest(false);
		}
		else if(buttonManager.IsQuitRequested())
		{
			buttonManager.ResetQuitRequest(false);
			//ゲームを終了する
			HWND hwnd = GetActiveWindow();
			PostMessage(hwnd, WM_CLOSE, 0, 0);
		}
	}
	else
	{
		hexTransitionEffect.Update(elapsed_time);

		if (hexTransitionEffect.IsFinished())
		{
			ChangeSceneTitleToBatterSelect();
		}
	}

	//UpdateLogoAnimation(elapsed_time);

	enableShadowTime += elapsed_time;

	if (enableShadowTime >= enableShadowDuration)
	{
		enableShadows = false;
		enableShadowTime = enableShadowDuration;
	}

	
	//devmidiUpdate();
}

//ロゴの位置を往復させる関数
void scene_title::UpdateLogoAnimation(float elapsedTime)
{

	logoAnimationTime += elapsedTime;
	float t = logoAnimationTime / logoAnimationDuration;
	
	//サイン波を使って、滑らかにロゴの位置を変化させる
	float sineValue = sinf(t * DirectX::XM_2PI - DirectX::XM_PIDIV2); // 開始位置をInitializePositionに合わせる
	

	logoPosition.y = logoInitialPosition.y + (logoTargetPosition.y - logoInitialPosition.y) * (sineValue * 0.5f + 0.5f); // 0から1の範囲に変換して位置を計算
}

void scene_title::render(float elapsed_time)
{
	if (initializationFailed) return;
	using namespace DirectX;

	ID3D11DeviceContext* dc = Graphics::Instance().GetDeviceContext();
	RenderState* renderState = Graphics::Instance().GetRenderState();
	ModelRenderer* modelRenderer = Graphics::Instance().GetModelRenderer();
	if (!dc || !renderState || !modelRenderer || !scene_render_target_view || !scene_shader_resource_view) return;

	RenderContext rc;
	rc.deviceContext = dc;
	rc.renderState = renderState;

	Camera& camera = Camera::Instance();

	shadowRenderer.SetCameraPosition(cameraPosition);

	

	// 3本の描画呼び出し（関数名だけ変わる）
	if (enableShadows)
	{
		if (shadowRenderer.use_cascade_shadow_map)
		{
			shadowRenderer.RenderCascadeShadowMap(elapsed_time);
			shadowRenderer.SetEnableGameSceneShadow(false);
		}
		else
			shadowRenderer.RenderShadowMap(elapsed_time);

		/*shadowRenderer.spot_shadow_frame_count++;
		if (shadowRenderer.spot_shadow_frame_count >= shadowRenderer.spot_shadow_update_interval)
		{
			shadowRenderer.RenderSpotShadowMap(elapsed_time);
			shadowRenderer.spot_shadow_frame_count = 0;

		}*/
	}

	//	オフスクリーンに描画する
	float clear_color[4] = { 0.2f, 0.4f, 0.6f, 1.0f };
	
	dc->ClearRenderTargetView(scene_render_target_view.Get(), clear_color);
	dc->ClearDepthStencilView(Graphics::Instance().GetDepthStencilView(), D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
	dc->OMSetRenderTargets(1, scene_render_target_view.GetAddressOf(), Graphics::Instance().GetDepthStencilView());

	D3D11_VIEWPORT viewport{};
	viewport.TopLeftX = 0;
	viewport.TopLeftY = 0;
	viewport.Width = static_cast<float>(Graphics::Instance().GetScreenWidth());
	viewport.Height = static_cast<float>(Graphics::Instance().GetScreenHeight());
	viewport.MinDepth = 0.0f;
	viewport.MaxDepth = 1.0f;
	dc->RSSetViewports(1, &viewport);

	dc->OMSetBlendState(renderState->GetBlendState(BlendState::Opaque), nullptr, 0xFFFFFFFF);
	dc->OMSetDepthStencilState(renderState->GetDepthStencilState(DepthState::TestAndWrite), 0);
	dc->RSSetState(renderState->GetRasterizerState(RasterizerState::SolidCullBack));

	//	scene_constants
	XMMATRIX V = XMLoadFloat4x4(&camera.GetView());
	XMMATRIX P = XMLoadFloat4x4(&camera.GetProjection());

	scene_constants scene{};
	scene.camera_position = { cameraPosition.x, cameraPosition.y, cameraPosition.z, 1.0f };
	XMStoreFloat4x4(&scene.view_projection, V * P);
	XMFLOAT3 right = camera.GetRight();
	XMFLOAT3 up = camera.GetUp();
	scene.camera_right = { right.x, right.y, right.z, 0.0f };
	scene.camera_up = { up.x, up.y, up.z, 0.0f };
	dc->UpdateSubresource(constant_buffer.Get(), 0, 0, &scene, 0, 0);
	dc->VSSetConstantBuffers(1, 1, constant_buffer.GetAddressOf());
	dc->PSSetConstantBuffers(1, 1, constant_buffer.GetAddressOf());

	//	light_constants（ポイント・スポットは0件のまま）
	light_constants lightConstants{};
	lightConstants.ambient_color = ambient_color;
	lightConstants.directional_light_direction = directional_light_direction;
	lightConstants.directional_light_color = directional_light_color;
	lightConstants.directional_light_intensity = directional_light_intensity;
	dc->UpdateSubresource(light_constant_buffer.Get(), 0, 0, &lightConstants, 0, 0);
	dc->VSSetConstantBuffers(3, 1, light_constant_buffer.GetAddressOf());
	dc->PSSetConstantBuffers(3, 1, light_constant_buffer.GetAddressOf());

	//	hemisphere
	hemisphere_light_constants hemi{};
	hemi.sky_color = sky_color;
	hemi.ground_color = ground_color;
	hemi.hemisphere_weight.x = hemisphere_weight;
	dc->UpdateSubresource(hemisphere_light_constant_buffer.Get(), 0, 0, &hemi, 0, 0);
	dc->VSSetConstantBuffers(4, 1, hemisphere_light_constant_buffer.GetAddressOf());
	dc->PSSetConstantBuffers(4, 1, hemisphere_light_constant_buffer.GetAddressOf());

	//	fog（遠くに設定して実質見えなくしてある）
	fog_constants fog{};
	fog.fog_color = fog_color;
	fog.fog_range = fog_range;
	dc->UpdateSubresource(fog_constant_buffer.Get(), 0, 0, &fog, 0, 0);
	dc->VSSetConstantBuffers(5, 1, fog_constant_buffer.GetAddressOf());
	dc->PSSetConstantBuffers(5, 1, fog_constant_buffer.GetAddressOf());

	//	post effect / shadow quality（どちらも無効値のまま）
	dc->UpdateSubresource(post_effect_constant_buffer.Get(), 0, 0, &post_effect_constant, 0, 0);
	dc->VSSetConstantBuffers(10, 1, post_effect_constant_buffer.GetAddressOf());
	dc->PSSetConstantBuffers(10, 1, post_effect_constant_buffer.GetAddressOf());

	dc->UpdateSubresource(shadow_quality_constant_buffer.Get(), 0, 0, &shadow_quality_constant, 0, 0);
	dc->PSSetConstantBuffers(11, 1, shadow_quality_constant_buffer.GetAddressOf());

	shadowRenderer.BindShadowResources(dc);

	//	サンプラー
	ID3D11SamplerState* sampler_states[] =
	{
		renderState->GetSamplerState(SamplerState::PointClamp),
		renderState->GetSamplerState(SamplerState::LinearClamp),
		renderState->GetSamplerState(SamplerState::AnisotropicClamp),
	};
	dc->PSSetSamplers(0, ARRAYSIZE(sampler_states), sampler_states);
	dc->VSSetSamplers(0, ARRAYSIZE(sampler_states), sampler_states);

	skyRenderer.Render(dc,
		constant_buffer.Get(),
		renderState->GetDepthStencilState(DepthState::TestOnly),
		renderState->GetRasterizerState(RasterizerState::SolidCullNone));

	// 深度・ラスタライザーを元に戻す
	dc->OMSetDepthStencilState(renderState->GetDepthStencilState(DepthState::TestAndWrite), 0);
	dc->RSSetState(renderState->GetRasterizerState(RasterizerState::SolidCullBack));

	//	ステージ描画
	stage::Instance().render(rc, modelRenderer);

	dc->OMSetDepthStencilState(renderState->GetDepthStencilState(DepthState::TestOnly), 0);
	dc->OMSetBlendState(renderState->GetBlendState(BlendState::Transparency), nullptr, 0xFFFFFFFF);

	buttonManager.Render(1.0f,ButtonManager::ButtonType::Start);
	buttonManager.Render(1.0f, ButtonManager::ButtonType::FreeBatting);
	buttonManager.Render(1.0f, ButtonManager::ButtonType::Settings);
	buttonManager.Render(1.0f, ButtonManager::ButtonType::Quit);

	dc->VSSetShader(spriteVS.Get(), nullptr, 0);
	dc->PSSetShader(spritePS.Get(), nullptr, 0);
	dc->IASetInputLayout(spriteInputLayout.Get());

	dc->OMSetDepthStencilState(
		renderState->GetDepthStencilState(DepthState::TestOnly), 0);

	
	
	ScreenScaler& scaler = Graphics::Instance().GetScreenScaler();

	// 基準座標をスケーリング
	DirectX::XMFLOAT2 scaledPos = scaler.Scale(logoPosition);
	DirectX::XMFLOAT2 scaledSize = scaler.ScaleSize(logoSize);

	if (logoSpriteData && logoSprite)
	{
		logoSprite->render(dc,
			scaledPos.x, scaledPos.y,
			scaledSize.x, scaledSize.y,
			logoColor.x, logoColor.y, logoColor.z, logoColor.w,
			logoSpriteData->rotation);
	}

	if(SettingManager::Instance().IsOpen())
	{
		SettingManager::Instance().Render();
	}

	dc->VSSetShader(nullptr, nullptr, 0);
	dc->PSSetShader(nullptr, nullptr, 0);
	dc->IASetInputLayout(nullptr);

	dc->OMSetDepthStencilState(
		renderState->GetDepthStencilState(DepthState::TestAndWrite), 0);

	// シャドウリソースのバインドを解除
	shadowRenderer.UnbindShadowResources(dc);

	// ここで高輝度抽出とぼかしを実行してパスのSRVを更新する
	bloomRenderer.Extract(dc, camera.GetView(), camera.GetProjection(), cameraPosition);

	//バックバッファに戻してコピー
	ID3D11RenderTargetView* backbufferRTV = Graphics::Instance().GetRenderTargetView();
	dc->OMSetRenderTargets(1, &backbufferRTV, nullptr);

	{
		ID3D11Resource* srcRes = nullptr;
		ID3D11Resource* dstRes = nullptr;
		scene_render_target_view->GetResource(&srcRes);
		backbufferRTV->GetResource(&dstRes);
		dc->CopyResource(dstRes, srcRes);
		srcRes->Release();
		dstRes->Release();
	}

	// ここでブルームの合成を行う
	bloomRenderer.Composite(dc);

	//FXAAの描画
	{
		dc->OMSetRenderTargets(1, &backbufferRTV, nullptr);

		// ブレンドを「なし（上書き）」に設定する
		dc->OMSetBlendState(renderState->GetBlendState(BlendState::Opaque), nullptr, 0xFFFFFFFF);
		// 深度テストもオフにする
		dc->OMSetDepthStencilState(renderState->GetDepthStencilState(DepthState::NoTestNoWrite), 0);

		//FXAA用シェーダーの切り替え
		dc->VSSetShader(spriteVS.Get(), nullptr, 0);
		ID3D11PixelShader* activePS = is_fast_approximate_anti_aliasing ?
			fast_approximate_anti_aliasing_pixel_shader.Get() : spritePS.Get();
		dc->PSSetShader(activePS, nullptr, 0);
		dc->IASetInputLayout(spriteInputLayout.Get());
		// 入力テクスチャをセット
		ID3D11ShaderResourceView* srvs[] = { scene_shader_resource_view.Get() };
		dc->PSSetShaderResources(0, 1, srvs);

		fast_approximate_anti_aliasing_sprite->render(dc, 0, 0, Graphics::Instance().GetScreenWidth(), Graphics::Instance().GetScreenHeight());
	}

	if (isChangingScene)
	{
		hexTransitionEffect.Render();
	}

	

}

void scene_title::uninitialize()
{
	stage::Instance().uninitialize();
	//devmidiTerm();

	skyRenderer.Uninitialize();
	shadowRenderer.Uninitialize();
	bloomRenderer.Uninitialize();
	hexTransitionEffect.Reset();
	hexTransitionEffect.Uninitialize();
	SettingManager::Instance().Uninitialize();

	//Physics::Instance().Finalize();

	// GPU コマンドをフラッシュしてからリソース破棄
	ID3D11DeviceContext* dc = Graphics::Instance().GetDeviceContext();
	if (dc) dc->Flush();

	constant_buffer.Reset();
	light_constant_buffer.Reset();
	hemisphere_light_constant_buffer.Reset();
	fog_constant_buffer.Reset();
	post_effect_constant_buffer.Reset();
	shadow_quality_constant_buffer.Reset();
	scene_render_target_view.Reset();
	scene_shader_resource_view.Reset();
	
	spriteVS.Reset();
	spritePS.Reset();
	spriteInputLayout.Reset();
	logoSprite.reset();
	logoSpriteData.reset();
	fast_approximate_anti_aliasing_pixel_shader.Reset();
	fast_approximate_anti_aliasing_sprite.reset();
	buttonManager.Uninitialize();
	delete titleBGM;
}

void scene_title::DrawGUI()
{

#ifdef USE_IMGUI
	if(showGUI)
	{
		Camera& camera = Camera::Instance();
		DirectX::XMFLOAT3 eye = camera.GetEye();
		DirectX::XMFLOAT3 focus = camera.GetFocus();

		ImGui::Begin("Title Debug");
		ImGui::DragFloat3("Camera Eye", &eye.x, 0.1f);
		ImGui::DragFloat3("Camera Focus", &focus.x, 0.1f);
		ImGui::ColorEdit4("Ambient", &ambient_color.x);
		ImGui::SliderFloat("Dir Intensity", &directional_light_intensity, 0.0f, 5.0f);
		ImGui::End();

		/*ImGui::Begin("MIDI Keyboard");
		drawMidiKeyboard("main_kb");
		ImGui::End();*/

		if (ImGui::CollapsingHeader("TitleButton"))
		{
			buttonManager.DrawGUI();
		}

		if (ImGui::CollapsingHeader("SettingButton"))
		{
			SettingManager::Instance().DrawGUI();
		}

		if (ImGui::CollapsingHeader("Logo Sprite"))
		{
			if (logoSpriteData)
			{
				ImGui::DragFloat2("Position", &logoPosition.x, 1.0f);
				ImGui::DragFloat2("Size", &logoSize.x, 1.0f);
				ImGui::ColorEdit4("Color", &logoColor.x);
			}
		}

		if (ImGui::CollapsingHeader("Sky & Time")) { skyRenderer.DrawGUI(); }
		if (ImGui::CollapsingHeader("Bloom"))
		{
			bloomRenderer.DrawGUI();
			bloomRenderer.DrawEnableCheckbox();
		}
		ImGui::Checkbox("Enable Shadows", &enableShadows);
		if (ImGui::CollapsingHeader("fast approximate anti aliasing"))
		{
			ImGui::Checkbox("use FXAA", &is_fast_approximate_anti_aliasing);
		}
	}

#endif

}

void scene_title::SaveSetting()
{
	json j;
	buttonManager.SaveToJson(j);
	// JSONをファイルに保存する処理を追加

	//ロゴ関連の保存
	j["logo"] = {
		{"position", {logoPosition.x, logoPosition.y}},
		{"size", {logoSize.x, logoSize.y}},
		{"color", {logoColor.x, logoColor.y, logoColor.z, logoColor.w}},
	};

	bloomRenderer.SaveToJson(j);

	SettingManager::Instance().SaveToJson(j);
	
	// ファイルに保存
	std::ofstream file("resources\\setting\\titleSettings.json");
	file << j.dump(4);
	
}

void scene_title::LoadSetting()
{
	std::ifstream file("resources\\setting\\titleSettings.json");
	

	json j;
	file >> j;
	// JSONファイルから読み込む処理を追加
	buttonManager.LoadFromJson(j);

	//ロゴ関連の読み込み
	if (j.contains("logo"))
	{
		auto& logo = j["logo"];
		if (logo.contains("position") && logo["position"].is_array() && logo["position"].size() == 2)
		{
			logoPosition.x = logo["position"][0].get<float>();
			logoPosition.y = logo["position"][1].get<float>();
		}
		if (logo.contains("size") && logo["size"].is_array() && logo["size"].size() == 2)
		{
			logoSize.x = logo["size"][0].get<float>();
			logoSize.y = logo["size"][1].get<float>();
		}
		if (logo.contains("color") && logo["color"].is_array() && logo["color"].size() == 4)
		{
			logoColor.x = logo["color"][0].get<float>();
			logoColor.y = logo["color"][1].get<float>();
			logoColor.z = logo["color"][2].get<float>();
			logoColor.w = logo["color"][3].get<float>();
		}
	}

	bloomRenderer.LoadFromJson(j);

	SettingManager::Instance().LoadFromJson(j);
}

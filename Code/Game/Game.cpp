#include "Game/Game.hpp"
#include "Game/App.hpp"
#include "Game/Player.hpp"

#include "Engine/Core/Clock.hpp"
#include "Engine/Core/StaticMesh.h"
#include "Engine/Core/DevConsole.hpp"
#include "Engine/Core/AutomatedTesting.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Math/Mat44.hpp"
#include "Engine/Math/AABB2.hpp"
#include "Engine/Math/AABB3.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Engine/Renderer/EnvironmentMap.hpp"

static constexpr float MAX_ROW_LENGTH = 16.f;
static constexpr float MODEL_GAP = 1.f;

Game::Game()
{
	m_screenCamera.SetOrthographicView(Vec2(0.f, 0.f), Vec2(1600.f, 800.f));

	m_player = new Player(this);
	m_player->m_position = Vec3(7.f, 0.f, 1.5f);
	m_player->m_orientation = EulerAngles(180.f, 0.f, 0.f);
	m_player->m_worldCamera.SetCameraMode(Camera::CameraMode::eMode_Perspective);
	m_player->m_worldCamera.SetPerspectiveView(2.f, 60.f, 0.05f, 200.f);
	Mat44 cameraToRender;
	cameraToRender.SetIJK3D(Vec3(0.f, 0.f, 1.f), Vec3(-1.f, 0.f, 0.f), Vec3(0.f, 1.f, 0.f));
	m_player->m_worldCamera.SetCameraToRenderTransform(cameraToRender);
	m_player->m_worldCamera.SetPosition(m_player->m_position);
	m_player->m_worldCamera.SetOrientation(m_player->m_orientation);

	LoadModels();
	LayOutModels();
	LoadEnvironments();

	int view = AutomatedTestingGetViewIndex();
	if (view >= 0 && view < (int)m_models.size())
	{
		ViewerModel const& model = m_models[view];
		float distance = model.m_size * 1.6f;
		m_player->m_position = model.m_position + Vec3(distance, 0.f, model.m_size * 0.6f);
		m_player->m_orientation.m_pitchDegrees = 5.f;
	}

	g_theDevConsole->AddLine(Rgba8::CYAN, "WASD/ZC move, mouse look, Shift fast");
	g_theDevConsole->AddLine(Rgba8::CYAN, "J/L sun yaw, I/K sun pitch, R toggle spin, V next environment");
}

Game::~Game()
{
	for (ViewerModel& model : m_models)
	{
		delete model.m_mesh;
	}
	g_theRenderer->SetEnvironmentMap(nullptr);
	for (EnvironmentMap* environment : m_environments)
	{
		delete environment;
	}
	delete m_player;
}

void Game::LoadEnvironments()
{
	WIN32_FIND_DATAA found;
	HANDLE search = FindFirstFileA("Data/Environments/*.hdr", &found);
	if (search != INVALID_HANDLE_VALUE)
	{
		do
		{
			std::string path = std::string("Data/Environments/") + found.cFileName;
			if (EnvironmentMap* environment = EnvironmentMap::CreateFromHDRFile(g_theRenderer, path.c_str()))
				m_environments.push_back(environment);
		} while (FindNextFileA(search, &found));
		FindClose(search);
	}

	// --env <n> picks the starting environment; n past the end means none
	int start = 0;
	char const* arg = strstr(GetCommandLineA(), "--env ");
	if (arg)
		start = atoi(arg + 6);
	SelectEnvironment(start);
}

void Game::SelectEnvironment(int index)
{
	int count = (int)m_environments.size();
	m_environmentIndex = ((index % (count + 1)) + count + 1) % (count + 1);
	g_theRenderer->SetEnvironmentMap(m_environmentIndex < count ? m_environments[m_environmentIndex] : nullptr);
}

static void FindModelXmls(std::string const& folder, std::vector<std::string>& names)
{
	WIN32_FIND_DATAA found;
	HANDLE search = FindFirstFileA((folder + "/*").c_str(), &found);
	if (search == INVALID_HANDLE_VALUE)
		return;

	std::vector<std::string> subFolders;
	do
	{
		std::string file = found.cFileName;
		if (found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
		{
			if (file != "." && file != "..")
				subFolders.push_back(folder + "/" + file);
		}
		else if (file.size() > 4 && _stricmp(file.c_str() + file.size() - 4, ".xml") == 0)
		{
			names.push_back(folder + "/" + file.substr(0, file.size() - 4));
		}
	} while (FindNextFileA(search, &found));
	FindClose(search);

	for (std::string const& sub : subFolders)
	{
		FindModelXmls(sub, names);
	}
}

void Game::LoadModels()
{
	std::vector<std::string> names;
	FindModelXmls("Data/Models", names);

	for (std::string const& name : names)
	{
		ViewerModel model;
		model.m_mesh = new StaticMesh(g_theRenderer, name);
		AABB3 bounds = model.m_mesh->GetTransformedAABB3Bounds();
		Vec3 center = (bounds.m_mins + bounds.m_maxs) * 0.5f;
		Vec3 size = bounds.m_maxs - bounds.m_mins;
		model.m_pivot = Vec3(center.x, center.y, bounds.m_mins.z);
		model.m_footprint = Vec2(size.x, size.y);
		model.m_size = MaxF(MaxF(size.x, size.y), size.z);
		m_models.push_back(model);
	}
}

// Shelf packing: rows run along -Y, each new row steps away from the camera along -X
void Game::LayOutModels()
{
	float rowStartX = 0.f;
	float cursorY = 0.f;
	float rowDepth = 0.f;
	for (ViewerModel& model : m_models)
	{
		if (cursorY > 0.f && cursorY + model.m_footprint.y > MAX_ROW_LENGTH)
		{
			rowStartX -= rowDepth + MODEL_GAP;
			cursorY = 0.f;
			rowDepth = 0.f;
		}
		model.m_position = Vec3(rowStartX - model.m_footprint.x * 0.5f, -(cursorY + model.m_footprint.y * 0.5f), 0.f);
		cursorY += model.m_footprint.y + MODEL_GAP;
		rowDepth = MaxF(rowDepth, model.m_footprint.x);
	}

	// Center the layout on Y = 0
	float minY = 0.f;
	for (ViewerModel const& model : m_models)
	{
		minY = MinF(minY, model.m_position.y - model.m_footprint.y * 0.5f);
	}
	for (ViewerModel& model : m_models)
	{
		model.m_position.y -= minY * 0.5f;
	}
	m_player->m_position = Vec3(MAX_ROW_LENGTH * 0.6f, 0.f, MAX_ROW_LENGTH * 0.3f);
	m_player->m_orientation.m_pitchDegrees = 20.f;
}

void Game::Update()
{
	if (g_theApp->WasKeyJustPressed(KEYCODE_ESC))
	{
		g_theApp->HandleQuitRequested();
	}

	float deltaSeconds = (float)m_gameClock->GetDeltaSeconds();
	if (!m_openDevConsole)
	{
		m_player->Update(deltaSeconds);
	}

	if (g_theApp->WasKeyJustPressed('R'))
	{
		m_spin = !m_spin;
	}
	if (g_theApp->WasKeyJustPressed('V'))
	{
		SelectEnvironment(m_environmentIndex + 1);
	}
	if (m_spin)
	{
		m_spinDegrees += 30.f * deltaSeconds;
	}

	float sunRate = 60.f * deltaSeconds;
	if (g_theApp->IsKeyDown('J')) m_sunYawDegrees += sunRate;
	if (g_theApp->IsKeyDown('L')) m_sunYawDegrees -= sunRate;
	if (g_theApp->IsKeyDown('I')) m_sunPitchDegrees += sunRate;
	if (g_theApp->IsKeyDown('K')) m_sunPitchDegrees -= sunRate;
	m_sunPitchDegrees = GetClamped(m_sunPitchDegrees, -89.f, 89.f);

	m_openDevConsole = g_theDevConsole->GetMode() == OPEN_FULL;
}

void Game::SetSunLight() const
{
	float cosPitch = CosDegrees(m_sunPitchDegrees);
	Vec3 towardSun(cosPitch * CosDegrees(m_sunYawDegrees), cosPitch * SinDegrees(m_sunYawDegrees), SinDegrees(m_sunPitchDegrees));
	g_theRenderer->SetGeneralLightConstants(Rgba8(255, 244, 229, 255), -towardSun, 0,
		{}, {}, {}, {}, {}, {}, {}, {});
}

void Game::RenderModels() const
{
	g_theRenderer->ResetInstanceData();
	for (ViewerModel const& model : m_models)
	{
		Mat44 world = Mat44::MakeTranslation3D(model.m_position);
		world.AppendZRotation(m_spinDegrees);
		world.AppendTranslation3D(-model.m_pivot);
		world.Append(model.m_mesh->m_transform);
		uint32_t instance = g_theRenderer->AppendInstanceData(world, Rgba8::WHITE);
		g_theRenderer->DrawPBRMeshInstanced(model.m_mesh, instance, 1);
	}
}

void Game::Render() const
{
	g_theRenderer->ClearScreen(Rgba8(48, 52, 60));
	g_theRenderer->BeginCamera(m_player->m_worldCamera);
	g_theRenderer->SetBlendMode(BlendMode::OPAQUE);
	g_theRenderer->SetDepthMode(DepthMode::READ_WRITE_LESS_EQUAL);
	g_theRenderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_BACK);
	g_theRenderer->DrawEnvironmentBackground();
	SetSunLight();
	RenderModels();
	g_theRenderer->EndCamera(m_player->m_worldCamera);

	g_theDevConsole->Render(AABB2(m_screenCamera.GetOrthographicBottomLeft(), m_screenCamera.GetOrthographicTopRight()), g_theRenderer);
}

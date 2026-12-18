#pragma once
#include "Game/Gamecommon.hpp"
#include "Engine/Renderer/Camera.hpp"
#include "Engine/Math/Vec2.hpp"
#include "Engine/Math/Vec3.hpp"

#include <string>
#include <vector>

class Clock;
class Player;
class StaticMesh;
class EnvironmentMap;

struct ViewerModel
{
	StaticMesh* m_mesh = nullptr;
	Vec3 m_position;
	Vec3 m_pivot;
	Vec2 m_footprint;
	float m_size = 1.f;
};

class Game
{
public:
	Game();
	~Game();

	void Update();
	void Render() const;

public:
	bool m_openDevConsole = false;
	Clock* m_gameClock = nullptr;
	Camera m_screenCamera;
	Player* m_player = nullptr;

private:
	void LoadModels();
	void LayOutModels();
	void LoadEnvironments();
	void SelectEnvironment(int index);
	void SetSunLight() const;
	void RenderModels() const;

private:
	std::vector<ViewerModel> m_models;
	float m_spinDegrees = 0.f;
	bool m_spin = false;
	float m_sunYawDegrees = 30.f;
	float m_sunPitchDegrees = 50.f;
	std::vector<EnvironmentMap*> m_environments;
	int m_environmentIndex = 0;  // == m_environments.size() means none
};

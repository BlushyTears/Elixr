#pragma once

#include "raylib.h"

#include "raymath.h"
#include <vector>
#include <queue>

#include <random>

float GetRandomFloatRange(float low, float high)
{
	static std::mt19937 gen(std::random_device{}());
	std::uniform_real_distribution<float> dist(low, high);
	return dist(gen);
}

struct PropertyBase;

struct BaseParticle
{
	BaseParticle(float _scale, Vector3 _pos)
	{
		this->originalScale = _scale;
		this->scale = _scale;
		this->position = _pos;
	}

	BaseParticle* clone()
	{
		return new BaseParticle(*this);
	}

	void Draw()
	{
		DrawCube(this->position, this->scale, this->scale, this->scale, this->color);
	}

	void SetLifeTime(float _lifeTime)
	{
		this->lifeTime = _lifeTime;
		this->startingLifeTime = _lifeTime;
	}

	void SetColor(Color _color)
	{
		this->color = _color;
	}

	void SetStartingForce(Vector3 _force)
	{
		this->force = _force;
	}

	void AttatchProperty(PropertyBase* pb)
	{
		properties.push_back(pb);
	}

	void DetatchProperty(PropertyBase* pb)
	{
		auto it = std::find(properties.begin(), properties.end(), pb);
		properties.erase(it);
	}

	void ResetParticle()
	{
		scale = originalScale;
	}
	
	std::vector<PropertyBase*> properties;

	Vector3 startingPos = { 0, 0, 0 };
	Vector3 position = {0, 0, 0};
	Vector3 force = {0, 0, 0};
	Vector3 acceleration = {0, 0, 0};

	float startingLifeTime = 0;
	float lifeTime = 0;
	bool shouldDie = true;
	bool activated = false;
	Color color;

	float originalScale = 2;
	float scale = 1;
	int idx = 0;
	int vertexIdx = 0;
};

// Due to circular dependencies we have to put properties header down here :(
#include "Properties.h"

struct ParticleEmitter
{
	std::vector<BaseParticle*> particles;
	Model plane;

	std::string MapModel;
	Model model;

	int ParticlesToSpawn;
	int animCount;
	int modelCount;
	float modelScale;

	void AddParticle(Vector3 _pos, bool shouldDie, Vector3 modelPos)
	{
		BaseParticle* cp = new BaseParticle(0.015f, modelPos);
		particles.push_back(cp);
		cp->idx = particles.size() - 1;
		cp->shouldDie = shouldDie;
		cp->activated = true;
		cp->startingPos = modelPos;
	}

	void RenderAllParticles()
	{
		for (auto& particle : particles)
		{
			if (particle->activated)
				particle->Draw();

			for (auto& property : particle->properties)
			{
				property->UpdateTarget(particle);
			}
		}
	}

	void SpawnParticle(bool shouldDie, Vector3 modelPos)
	{
		int x = GetRandomValue(-10, 10);
		int y = GetRandomValue(-1, 1);
		int z = GetRandomValue(-10, 10);

		AddParticle(Vector3((float)x, (float)y, (float)z), shouldDie, modelPos);
	}

	void SpawnParticles(int amount, bool shoulDie, std::vector<float> vertexPositions)
	{
		for (int i = 0; i < amount; i++)
		{
			Vector3 pos = {
				vertexPositions[i * 3],
				vertexPositions[i * 3 + 1],
				vertexPositions[i * 3 + 2]
			};
			SpawnParticle(shoulDie, pos);
			particles.back()->vertexIdx = i;
		}
	}

	void ManageParticles()
	{
		int particlesToSpawn = 0;
		std::queue<BaseParticle*> tempHolder;

		for (int i = 0; i < this->particles.size(); ++i)
		{
			this->particles[i]->idx = i;
		}

		std::erase_if(this->particles, [&particlesToSpawn, &tempHolder, this](auto particle)
		{
			if (particle->lifeTime <= 0 && !particle->activated)
				return false;

			particle->lifeTime -= GetFrameTime();

			if (particle->shouldDie)
			{
				if (particle->lifeTime <= 0 && particle->shouldDie)
				{
					++particlesToSpawn;
					tempHolder.push(particle->clone());
					delete particle;
					return true;
				}
			}

			particle->ResetParticle();

			for (auto& property : particle->properties)
			{
				property->Update(particle, GetFrameTime(), this->particles);
			}

			return false;
		});

		for (int i = 0; i < particlesToSpawn; ++i)
		{
			BaseParticle* front = tempHolder.front();
			this->SpawnParticle(front->shouldDie, front->startingPos);

			auto particle = this->particles[this->particles.size() - 1];
			particle->activated = true;

			particle->SetLifeTime(front->startingLifeTime);

			particle->vertexIdx = front->vertexIdx;

			particle->color = front->color;

			for (auto& property : front->properties)
			{
				particle->properties.push_back(property);
			}

			delete front;
			tempHolder.pop();
		}
	}
};
#ifndef ENVIRONMENT_HPP
#define ENVIRONMENT_HPP

#include "types.hpp"
#include <vector>
#include <cstdlib>

inline std::vector<Obstacle> obstaclesList;
inline std::vector<PowerUp> powerupsList;
inline std::vector<WeatherParticle> weatherParticlesList;

inline void PopulateObstacles(int levelId) {
    obstaclesList.clear();
    powerupsList.clear();

    if (levelId == 1) {
        // Simple hallway floor hazards
        obstaclesList.push_back({ OBS_SPIKES, { 420.0f, 140.0f, 24.0f, 24.0f }, RED, false, 0.0f, 0.0f, 'x', 0.0f, { 0.0f, 0.0f }, true });
        obstaclesList.push_back({ OBS_SPIKES, { 290.0f, 530.0f, 24.0f, 24.0f }, RED, false, 0.0f, 0.0f, 'x', 0.0f, { 0.0f, 0.0f }, true });
        
        powerupsList.push_back({ PW_DIAMOND, { 380, 140 }, 12.0f, 0.0f });
        powerupsList.push_back({ PW_DIAMOND, { 290, 530 }, 12.0f, 0.2f });
        powerupsList.push_back({ PW_HEALTH_PACK, { 600, 140 }, 14.0f, 0.4f });
    } else if (levelId == 2) {
        // High tension lasers
        obstaclesList.push_back({ OBS_LASER_BEAM, { 480.0f, 180.0f, 8.0f, 80.0f }, SKYBLUE, true, 80.0f, 1.8f, 'y', 0.0f, { 480.0f, 180.0f }, true });
        obstaclesList.push_back({ OBS_STEAM_PIPE, { 200.0f, 480.0f, 32.0f, 16.0f }, LIGHTGRAY, false, 0.0f, 0.0f, 'x', 0.0f, { 0.0f, 0.0f }, true });
        
        powerupsList.push_back({ PW_DIAMOND, { 800, 220 }, 12.0f, 0.0f });
        powerupsList.push_back({ PW_ENERGY_SHIELD, { 140, 480 }, 14.0f, 0.3f });
    } else if (levelId == 3) {
        // Moving beams
        obstaclesList.push_back({ OBS_LASER_BEAM, { 280.0f, 140.0f, 90.0f, 8.0f }, SKYBLUE, true, 120.0f, 2.5f, 'x', 0.0f, { 280.0f, 140.0f }, true });
        obstaclesList.push_back({ OBS_LASER_BEAM, { 600.0f, 480.0f, 8.0f, 90.0f }, SKYBLUE, true, 100.0f, 2.0f, 'y', 1.5f, { 600.0f, 480.0f }, true });
        
        powerupsList.push_back({ PW_HEALTH_PACK, { 700, 530 }, 14.0f, 0.0f });
        powerupsList.push_back({ PW_DIAMOND, { 530, 310 }, 12.0f, 0.5f });
    } else if (levelId == 4) {
        // Reactor security shield traps
        obstaclesList.push_back({ OBS_SPIKES, { 420.0f, 220.0f, 32.0f, 32.0f }, MAROON, false, 0.0f, 0.0f, 'x', 0.0f, { 0.0f, 0.0f }, true });
        obstaclesList.push_back({ OBS_SPIKES, { 928.0f, 480.0f, 24.0f, 24.0f }, RED, false, 0.0f, 0.0f, 'x', 0.0f, { 0.0f, 0.0f }, true });
        
        powerupsList.push_back({ PW_ENERGY_SHIELD, { 220, 530 }, 14.0f, 0.0f });
        powerupsList.push_back({ PW_HEALTH_PACK, { 600, 160 }, 14.0f, 0.5f });
    }
}

inline void UpdateObstacles(float renderTime) {
    for (size_t i = 0; i < obstaclesList.size(); i++) {
        Obstacle &obs = obstaclesList[i];
        if (!obs.active || !obs.isMoving) continue;
        
        float osc = sinf(renderTime * obs.moveSpeed + obs.phaseOffset) * (obs.moveRange / 2.0f);
        if (obs.moveAxis == 'x') {
            obs.rect.x = obs.origin.x + osc;
        } else {
            obs.rect.y = obs.origin.y + osc;
        }
    }
}

inline void UpdateWeather(WeatherType type, int mapW, int mapH) {
    int targetCount = 0;
    if (type == WEATHER_COSMIC_SPARKS) targetCount = 150;
    else if (type == WEATHER_SOLAR_RAIN) targetCount = 200;
    else if (type == WEATHER_NEBULA_DAMP) targetCount = 60;
    else if (type == WEATHER_VOID_SNOW) targetCount = 120;
    else targetCount = 0;

    // Spawning new particles
    while ((int)weatherParticlesList.size() < targetCount) {
        WeatherParticle part;
        part.pos.x = (float)(rand() % mapW);
        part.pos.y = (float)(rand() % mapH);
        part.maxLife = rand() % 120 + 80;
        part.life = part.maxLife;

        if (type == WEATHER_COSMIC_SPARKS) {
            part.size = (float)(rand() % 3) + 1.5f;
            part.vel = { ((float)rand() / RAND_MAX - 0.5f) * 0.8f, ((float)rand() / RAND_MAX - 0.5f) * 0.8f };
            part.color = { 147, 197, 253, 255 }; // spark light blue
        } else if (type == WEATHER_SOLAR_RAIN) {
            part.size = 1.5f;
            part.vel = { -1.5f, 4.5f }; // falling yellow drops
            part.color = { 245, 158, 11, 200 };
        } else if (type == WEATHER_NEBULA_DAMP) {
            part.size = (float)(rand() % 40) + 15.0f; // thick gas clouds
            part.vel = { 0.2f, 0.1f };
            part.color = { 139, 92, 246, 30 }; // translucent purple
        } else if (type == WEATHER_VOID_SNOW) {
            part.size = (float)(rand() % 3) + 1.0f;
            part.vel = { -0.3f, 1.2f };
            part.color = { 255, 255, 255, 180 };
        }
        weatherParticlesList.push_back(part);
    }

    // Update
    for (auto it = weatherParticlesList.begin(); it != weatherParticlesList.end();) {
        it->pos.x += it->vel.x;
        it->pos.y += it->vel.y;
        it->life--;
        it->alpha = (float)it->life / it->maxLife;

        // Reset if drifted complete out of boundaries or expired
        if (it->pos.x < 0 || it->pos.x > mapW || it->pos.y < 0 || it->pos.y > mapH || it->life <= 0) {
            it = weatherParticlesList.erase(it);
        } else {
            ++it;
        }
    }
}

#endif // ENVIRONMENT_HPP

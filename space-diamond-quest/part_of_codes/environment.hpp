#ifndef ENVIRONMENT_HPP
#define ENVIRONMENT_HPP

#include "types.hpp"
#include <vector>
#include <cmath>
#include <cstdlib>

inline void UpdateEnvironmentParticles(
    std::vector<WeatherParticle> &particles,
    WeatherType weather,
    int screenWidth,
    int screenHeight
) {
    // -------------------------------------------------------------------------
    // 1. Particle Spawning
    // -------------------------------------------------------------------------
    if (weather != WEATHER_CLEAR && particles.size() < 120) {
        if (rand() % 4 == 0) {
            WeatherParticle p;
            p.maxLife = rand() % 120 + 100;
            p.life = p.maxLife;
            p.alpha = 1.0f;

            if (weather == WEATHER_COSMIC_SPARKS) {
                p.pos = { (float)(rand() % screenWidth), (float)(rand() % screenHeight) };
                p.vel = { ((float)rand() / RAND_MAX - 0.5f) * 1.5f, -((float)rand() / RAND_MAX) * 2.0f }; // Floating up
                p.size = (float)(rand() % 4 + 2);
                p.color = { 251, 146, 60, 255 }; // Amber spark tint
            }
            else if (weather == WEATHER_SOLAR_RAIN) {
                p.pos = { (float)(rand() % screenWidth), 0.0f };
                p.vel = { -1.5f, 4.5f }; // Heavy angle rainfall
                p.size = (float)(rand() % 3 + 1);
                p.color = { 244, 63, 94, 255 }; // Crimson solar energy streams
            }
            else if (weather == WEATHER_VOID_SNOW) {
                p.pos = { (float)(rand() % screenWidth), 0.0f };
                p.vel = { ((float)rand() / RAND_MAX - 0.5f) * 0.8f, 1.2f }; // Gentle drift
                p.size = (float)(rand() % 5 + 2);
                p.color = { 224, 242, 254, 255 }; // Frozen blue light
            }
            else { // NEBULA DAMP
                p.pos = { (float)(rand() % screenWidth), (float)screenHeight };
                p.vel = { ((float)rand() / RAND_MAX - 0.5f) * 0.4f, -0.6f };
                p.size = (float)(rand() % 20 + 8); // Large foggy nebula clouds
                p.color = { 167, 139, 250, 255 }; // Amethyst purple
                p.alpha = 0.25f;
            }
            particles.push_back(p);
        }
    }

    // -------------------------------------------------------------------------
    // 2. Physics & Alpha updates
    // -------------------------------------------------------------------------
    for (int i = (int)particles.size() - 1; i >= 0; i--) {
        WeatherParticle &p = particles[i];
        p.life--;
        if (p.life <= 0) {
            particles.erase(particles.begin() + i);
            continue;
        }

        p.pos.x += p.vel.x;
        p.pos.y += p.vel.y;

        float ratio = (float)p.life / p.maxLife;
        if (weather == WEATHER_NEBULA_DAMP) {
            p.alpha = ratio * 0.15f; // Soft ambient blend
        } else {
            p.alpha = ratio;
        }

        // Clip out of screen
        if (p.pos.y > screenHeight + 50 || p.pos.x < -50 || p.pos.x > screenWidth + 50) {
            particles.erase(particles.begin() + i);
        }
    }
}

inline void UpdateVisualEffects(std::vector<VisualEffect> &vfx) {
    for (int i = (int)vfx.size() - 1; i >= 0; i--) {
        VisualEffect &v = vfx[i];
        v.life--;
        if (v.life <= 0) {
            vfx.erase(vfx.begin() + i);
            continue;
        }

        if (v.type == "explosion") {
            // Apply air damping and expand outwards
            float progress = 1.0f - ((float)v.life / v.maxLife);
            v.pos.x += cosf(progress * 6.28f) * 1.5f;
            v.pos.y += sinf(progress * 6.28f) * 1.5f;
            v.size *= 0.96f;
        } else if (v.type == "sparkle" || v.type == "damage_num" || v.type == "heal_num") {
            // float upwards
            v.pos.y -= 0.8f;
        }
    }
}

inline void UpdatePowerUps(std::vector<PowerUp> &pw, float frameCount) {
    for (size_t i = 0; i < pw.size(); i++) {
        // Floating hover bounce using slow sin loop
        pw[i].phase += 0.05f;
    }
}

#endif // ENVIRONMENT_HPP

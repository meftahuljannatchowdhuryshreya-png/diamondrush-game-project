#ifndef ENEMY_HPP
#define ENEMY_HPP

#include "types.hpp"
#include <vector>
#include <cmath>
#include <cstdlib>

inline std::vector<Enemy> enemiesList;
inline std::vector<Projectile> projectilesList;
inline bool bossAlive = true;

inline void PopulateEntities(int levelId, Difficulty diff, float hMultiplier) {
    enemiesList.clear();
    projectilesList.clear();
    bossAlive = true;

    // Harder difficulty scales health and attack frequency!
    float hpMod = (diff == DIFF_EASY) ? 0.8f : (diff == DIFF_HARD ? 1.4f : 1.0f);

    if (levelId == 1) {
        enemiesList.push_back({ "e-1", ENEMY_PATROL, { 260, 140 }, { 260, 140 }, 18, 1.5f, 30.0f * hpMod, 30.0f * hpMod, ORANGE, 160.0f, 1, 'x', 0, 0, 0.0f });
        enemiesList.push_back({ "e-2", ENEMY_PATROL, { 740, 440 }, { 740, 440 }, 18, 1.8f, 30.0f * hpMod, 30.0f * hpMod, ORANGE, 120.0f, 1, 'y', 0, 0, 0.0f });
    } else if (levelId == 2) {
        enemiesList.push_back({ "e-3", ENEMY_CHASER, { 740, 180 }, { 740, 180 }, 18, 2.1f, 40.0f * hpMod, 40.0f * hpMod, RED, 0.0f, 1, 'x', 0, 0, 0.0f });
        enemiesList.push_back({ "e-4", ENEMY_PATROL, { 220, 480 }, { 220, 480 }, 18, 2.0f, 35.0f * hpMod, 35.0f * hpMod, ORANGE, 200.0f, -1, 'x', 0, 0, 0.0f });
    } else if (levelId == 3) {
        enemiesList.push_back({ "e-5", ENEMY_SHOOTER, { 840, 140 }, { 840, 140 }, 22, 0.0f, 60.0f * hpMod, 60.0f * hpMod, PURPLE, 0.0f, 1, 'x', 0, 100, 3.14159f });
        enemiesList.push_back({ "e-6", ENEMY_CHASER, { 280, 460 }, { 280, 460 }, 18, 2.4f, 45.0f * hpMod, 45.0f * hpMod, RED, 0.0f, 1, 'x', 0, 0, 0.0f });
    } else if (levelId == 4) {
        // Boss
        enemiesList.push_back({ "e-boss", ENEMY_BOSS, { 420, 160 }, { 420, 160 }, 36, 1.5f, 280.0f * hpMod, 280.0f * hpMod, RED, 180.0f, 1, 'x', 0, 80, 0.0f });
        // Adds secondary shooter auxiliary turret
        enemiesList.push_back({ "e-7", ENEMY_SHOOTER, { 800, 160 }, { 800, 160 }, 20, 0.0f, 50.0f * hpMod, 50.0f * hpMod, PURPLE, 0.0f, 1, 'x', 0, 120, 3.14159f });
    }
}

inline void UpdateEnemies(Player &player, float dmgMult) {
    for (size_t i = 0; i < enemiesList.size(); i++) {
        Enemy &e = enemiesList[i];
        if (e.health <= 0) continue;

        // 1. Patrol movement routine
        if (e.type == ENEMY_PATROL) {
            if (e.patrolAxis == 'x') {
                e.pos.x += e.speed * e.patrolDir;
                if (fabsf(e.pos.x - e.startPos.x) >= e.patrolRange / 2.0f) {
                    e.patrolDir *= -1; // Reverse
                }
            } else {
                e.pos.y += e.speed * e.patrolDir;
                if (fabsf(e.pos.y - e.startPos.y) >= e.patrolRange / 2.0f) {
                    e.patrolDir *= -1; // Reverse
                }
            }
        }
        
        // 2. Chaser pathfinding logic
        else if (e.type == ENEMY_CHASER) {
            // Compute vector distance
            float dx = player.pos.x - e.pos.x;
            float dy = player.pos.y - e.pos.y;
            float dist = sqrtf(dx*dx + dy*dy);
            
            // Sneak tracking range
            if (dist < 400.0f) {
                // Ignore crawl sneaks if player gets overly close
                if (!player.isCrawling || dist < 120.0f) {
                    e.pos.x += (dx / dist) * e.speed;
                    e.pos.y += (dy / dist) * e.speed;
                }
            }
        }
        
        // 3. Shooter aiming cycle
        else if (e.type == ENEMY_SHOOTER) {
            float dx = player.pos.x - e.pos.x;
            float dy = player.pos.y - e.pos.y;
            e.headingAngle = atan2f(dy, dx);
            
            e.shootTick++;
            if (e.shootTick >= e.shootCooldown) {
                e.shootTick = 0;
                // Fire plasma projectile at player
                float speed = 4.5f;
                Vector2 vel = { cosf(e.headingAngle) * speed, sinf(e.headingAngle) * speed };
                projectilesList.push_back({ e.pos, vel, 6.0f, true, 15.0f * dmgMult, 200 });
            }
        }
        
        // 4. Epic Boss loop and complex patterns
        else if (e.type == ENEMY_BOSS) {
            // Horizontal sweep behavior
            e.pos.x += e.speed * e.patrolDir;
            if (fabsf(e.pos.x - e.startPos.x) >= e.patrolRange / 2.0f) {
                e.patrolDir *= -1;
            }

            e.shootTick++;
            if (e.shootTick >= e.shootCooldown) {
                e.shootTick = 0;
                
                // Select random pattern (Spiral star or aimed burst)
                int pattern = rand() % 3;
                if (pattern == 0) {
                    // Helix Radial burst (12 bullets in 360 circle template)
                    int bulletsCount = 12;
                    for (int j = 0; j < bulletsCount; j++) {
                        float angle = (j * 2.0f * 3.14159f) / bulletsCount;
                        float sp = 3.5f;
                        Vector2 vel = { cosf(angle) * sp, sinf(angle) * sp };
                        projectilesList.push_back({ e.pos, vel, 7.0f, true, 12.0f * dmgMult, 250 });
                    }
                } else {
                    // Targeted 3-Shot Fan spread
                    float dx = player.pos.x - e.pos.x;
                    float dy = player.pos.y - e.pos.y;
                    float baseAngle = atan2f(dy, dx);
                    
                    float angles[3] = { baseAngle - 0.25f, baseAngle, baseAngle + 0.25f };
                    for (int j = 0; j < 3; j++) {
                        float sp = 4.5f;
                        Vector2 vel = { cosf(angles[j]) * sp, sinf(angles[j]) * sp };
                        projectilesList.push_back({ e.pos, vel, 6.0f, true, 15.0f * dmgMult, 200 });
                    }
                }
            }
        }
    }
}

inline void UpdateProjectiles() {
    for (size_t i = 0; i < projectilesList.size(); i++) {
        Projectile &p = projectilesList[i];
        p.pos.x += p.vel.x;
        p.pos.y += p.vel.y;
        p.life--;
    }
    
    // Auto erase dead projectiles
    for (auto it = projectilesList.begin(); it != projectilesList.end();) {
        if (it->life <= 0) {
            it = projectilesList.erase(it);
        } else {
            ++it;
        }
    }
}

#endif // ENEMY_HPP

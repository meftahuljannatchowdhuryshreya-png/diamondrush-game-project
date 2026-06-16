#ifndef ENEMY_HPP
#define ENEMY_HPP

#include "types.hpp"
#include "audio.hpp"
#include <vector>
#include <cmath>

inline void SpawnExplosion(std::vector<VisualEffect> &vfx, Vector2 pos, Color c) {
    for (int i = 0; i < 24; i++) {
        VisualEffect e;
        e.pos = pos;
        e.color = c;
        e.size = (float)(rand() % 8 + 4);
        e.maxLife = rand() % 25 + 20;
        e.life = e.maxLife;
        e.type = "explosion";
        e.text = "";
        vfx.push_back(e);
    }
}

inline void UpdateEnemies(
    std::vector<Enemy> &enemies,
    Player &player,
    int grid[20][32],
    std::vector<Projectile> &projectiles,
    std::vector<VisualEffect> &vfx,
    int frameCount
) {
    for (size_t i = 0; i < enemies.size(); i++) {
        Enemy &e = enemies[i];
        if (e.health <= 0) continue;

        // -------------------------------------------------------------------------
        // 1. CHASER ROBOT AI (Hunts the player relentlessly)
        // -------------------------------------------------------------------------
        if (e.type == ENEMY_CHASER) {
            float dx = player.pos.x - e.pos.x;
            float dy = player.pos.y - e.pos.y;
            float dist = sqrtf(dx*dx + dy*dy);
            
            if (dist > 5.0f) {
                e.pos.x += (dx / dist) * e.speed;
                e.pos.y += (dy / dist) * e.speed;
            }
        }
        // -------------------------------------------------------------------------
        // 2. PATROLLING ROBOT AI (Moves back and forth along an axis)
        // -------------------------------------------------------------------------
        else if (e.type == ENEMY_PATROL) {
            if (e.patrolAxis == 'x') {
                e.pos.x += e.speed * e.patrolDir;
                float traveled = e.pos.x - e.startPos.x;
                if (fabsf(traveled) >= e.patrolRange) {
                    e.patrolDir *= -1; // Reverse direction
                }
            } else {
                e.pos.y += e.speed * e.patrolDir;
                float traveled = e.pos.y - e.startPos.y;
                if (fabsf(traveled) >= e.patrolRange) {
                    e.patrolDir *= -1; // Reverse direction
                }
            }
        }
        // -------------------------------------------------------------------------
        // 3. SNIPER/SHOOTER ROBOT AI (Stays back and fires plasma rounds at the player)
        // -------------------------------------------------------------------------
        else if (e.type == ENEMY_SHOOTER) {
            // Face the player
            float dx = player.pos.x - e.pos.x;
            float dy = player.pos.y - e.pos.y;
            e.headingAngle = atan2f(dy, dx);

            e.shootTick--;
            if (e.shootTick <= 0) {
                e.shootTick = e.shootCooldown;
                
                // Spawn target-seeking projectile
                Projectile p;
                p.pos = e.pos;
                float bulletSpeed = 5.5f;
                p.vel = { cosf(e.headingAngle) * bulletSpeed, sinf(e.headingAngle) * bulletSpeed };
                p.size = 8.0f;
                p.fromEnemy = true;
                p.damage = 1.0f;
                p.life = 180; // lasts 3 seconds
                projectiles.push_back(p);
                PlayGameSFX(sfxHit);
            }
        }
        // -------------------------------------------------------------------------
        // 4. OMEGA REACTOR MECHAI (Final Level 4 Mega Boss)
        // -------------------------------------------------------------------------
        else if (e.type == ENEMY_BOSS) {
            e.shootTick--;
            if (e.shootTick <= 0) {
                e.shootTick = e.shootCooldown;
                
                // Spiral Ring pattern emission
                int bulletCount = 8;
                float baseAngle = (float)frameCount * 0.05f;
                for (int b = 0; b < bulletCount; b++) {
                    float theta = baseAngle + ((float)b / bulletCount) * 2.0f * 3.14159f;
                    Projectile p;
                    p.pos = e.pos;
                    float bSpeed = 3.2f;
                    p.vel = { cosf(theta) * bSpeed, sinf(theta) * bSpeed };
                    p.size = 11.0f;
                    p.fromEnemy = true;
                    p.damage = 1.0f;
                    p.life = 240;
                    projectiles.push_back(p);
                }
                PlayGameSFX(sfxExplosion);
            }
        }
    }
}

#endif // ENEMY_HPP

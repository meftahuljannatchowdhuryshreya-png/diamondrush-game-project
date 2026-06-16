#ifndef PLAYER_HPP
#define PLAYER_HPP

#include "types.hpp"
#include "audio.hpp"
#include "level_data.hpp"
#include <cmath>

// Helper to determine if a given coordinate hits solid walls or high-machinery obstacles
inline bool CheckWallIntersection(Vector2 pCandidate, int grid[20][32], float size) {
    float halfS = size / 2.0f;
    Vector2 corners[4] = {
        { pCandidate.x - halfS, pCandidate.y - halfS },
        { pCandidate.x + halfS, pCandidate.y - halfS },
        { pCandidate.x - halfS, pCandidate.y + halfS },
        { pCandidate.x + halfS, pCandidate.y + halfS }
    };

    int tileW = 32;
    int tileH = 32;

    for (int i = 0; i < 4; i++) {
        int cellX = (int)(corners[i].x / tileW);
        int cellY = (int)(corners[i].y / tileH);

        // Outside boundary is solid
        if (cellX < 0 || cellX >= 32 || cellY < 0 || cellY >= 20) return true;
        // Tile types 1 (Walls) and 2 (Generators/Tables) are completely blocking
        if (grid[cellY][cellX] == 1 || grid[cellY][cellX] == 2) return true;
    }
    return false;
}

inline void UpdatePlayer(Player &p, int grid[20][32]) {
    // -------------------------------------------------------------------------
    // Speed adjustments (crawling decreases speed, jumping speeds are normal)
    // -------------------------------------------------------------------------
    float adjustedSpeed = p.speed;
    if (p.isCrawling) adjustedSpeed *= 0.50f;
    if (p.isJumping) adjustedSpeed *= 1.10f; // slightly faster mid-air drift

    Vector2 movement = { 0.0f, 0.0f };

    // Keyboard controls
    if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) {
        movement.y -= 1.0f;
        p.facing = "up";
    }
    if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) {
        movement.y += 1.0f;
        p.facing = "down";
    }
    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) {
        movement.x -= 1.0f;
        p.facing = "left";
    }
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) {
        movement.x += 1.0f;
        p.facing = "right";
    }

    // Normalize diagonal movement speed
    if (movement.x != 0.0f && movement.y != 0.0f) {
        movement.x *= 0.7071f;
        movement.y *= 0.7071f;
    }

    // Apply movement with modern sliding physics
    Vector2 nextX = { p.pos.x + movement.x * adjustedSpeed, p.pos.y };
    if (!CheckWallIntersection(nextX, grid, p.size)) {
        p.pos.x = nextX.x;
    }
    
    Vector2 nextY = { p.pos.x, p.pos.y + movement.y * adjustedSpeed };
    if (!CheckWallIntersection(nextY, grid, p.size)) {
        p.pos.y = nextY.y;
    }

    // -------------------------------------------------------------------------
    // Mechanics: Jump (Evading projectles and floor hazards)
    // -------------------------------------------------------------------------
    if ((IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_J)) && !p.isJumping && !p.isCrawling) {
        p.isJumping = true;
        p.jumpTick = 0;
        PlayGameSFX(sfxJump);
    }

    if (p.isJumping) {
        p.jumpTick += 1.0f;
        // Parabolic arc for height trajectory
        float duration = 30.0f; // ticks
        if (p.jumpTick >= duration) {
            p.isJumping = false;
            p.zHeight = 0;
        } else {
            p.zHeight = sinf((p.jumpTick / duration) * 3.14159f) * 45.0f; // Max jump height 45px
        }
    }

    // -------------------------------------------------------------------------
    // Mechanics: Crawling (Duck to sneak under pipes, lasers, and avoid shots)
    // -------------------------------------------------------------------------
    if ((IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_C)) && !p.isJumping) {
        if (!p.isCrawling) {
            p.isCrawling = true;
            PlayGameSFX(sfxCrawl);
        }
    } else {
        p.isCrawling = false;
    }

    // -------------------------------------------------------------------------
    // Mechanics: Attack Sweeping (Close-range plasma pulse to stun/damage robots)
    // -------------------------------------------------------------------------
    if (p.attackCooldown > 0) p.attackCooldown--;

    if ((IsKeyPressed(KEY_F) || IsKeyPressed(KEY_X) || IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) && p.attackCooldown <= 0) {
        p.isAttacking = true;
        p.attackTick = p.attackDuration;
        p.attackCooldown = 15; // Attack recycle delay
        PlayGameSFX(sfxAttack);
    }

    if (p.isAttacking) {
        p.attackTick--;
        if (p.attackTick <= 0) {
            p.isAttacking = false;
        }
    }

    // -------------------------------------------------------------------------
    // Invulnerability Timers
    // -------------------------------------------------------------------------
    if (p.isInvulnerable) {
        p.invulnerableTick--;
        if (p.invulnerableTick <= 0) {
            p.isInvulnerable = false;
        }
    }
}

#endif // PLAYER_HPP

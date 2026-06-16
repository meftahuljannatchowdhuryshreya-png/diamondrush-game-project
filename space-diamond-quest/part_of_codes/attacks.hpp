#ifndef ATTACKS_HPP
#define ATTACKS_HPP

#include "types.hpp"
#include "audio.hpp"

inline void HandleAttacks(Player &p) {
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

    // Invulnerability timers
    if (p.isInvulnerable) {
        p.invulnerableTick--;
        if (p.invulnerableTick <= 0) {
            p.isInvulnerable = false;
        }
    }
}

#endif // ATTACKS_HPP

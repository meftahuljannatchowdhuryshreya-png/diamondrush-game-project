#ifndef IMAGES_HPP
#define IMAGES_HPP

#include "types.hpp"
#include <cmath>

// Protype-grade drawings substituting external images with highly detailed procedural renderings

inline void DrawPlayerSprite(float x, float y, float size, std::string facing, bool isCrawling, bool isJumping, float zHeight, bool isInvulnerable, int frameCount) {
    float drawY = y - zHeight;
    Color bodyColor = { 56, 189, 248, 255 }; // Neo sky blue
    
    // Ghost flashing effect during invulnerability state
    if (isInvulnerable && (frameCount / 4) % 2 == 0) {
        bodyColor.a = 80;
    }

    // Shadow on floor
    float shadowScale = 1.0f - (zHeight / 100.0f);
    if (shadowScale < 0.2f) shadowScale = 0.2f;
    DrawEllipse((int)x, (int)y + (int)(size / 2.3f), size / 2.0f * shadowScale, size / 5.0f * shadowScale, { 0, 0, 0, 80 });

    if (isCrawling) {
        // Draw squashed slug mechanics shape
        DrawRectangleV({ x - size / 1.5f, drawY + size / 8.0f }, { size * 1.33f, size / 2.5f }, bodyColor);
        DrawCircle((int)(x + (facing == "right" ? size / 2.0f : -size / 2.0f)), (int)(drawY + size / 4.0f), size / 4.0f, { 14, 165, 233, 255 });
    } else {
        // Backpack Jetpack
        DrawRectangleV({ x - size / 1.8f, drawY - size / 3.0f }, { size / 3.0f, size / 1.4f }, { 100, 116, 139, 255 });
        if (isJumping) {
            // Jet exhaust fire spurts
            DrawTriangle({ x - size / 1.8f, drawY + size / 2.5f }, { x - size / 2.2f, drawY + size }, { x - size / 2.5f, drawY + size / 2.5f }, { 249, 115, 22, 255 });
        }

        // Main Spacesuit Hull
        DrawCircle((int)x, (int)drawY, size / 2.2f, bodyColor);
        // Feet boot elements
        float walkCycle = sinf((float)frameCount * 0.15f) * (isJumping ? 0.0f : 5.0f);
        DrawCircle((int)(x - size / 4.0f), (int)(drawY + size / 2.3f + walkCycle), size / 5.0f, { 30, 41, 59, 255 });
        DrawCircle((int)(x + size / 4.0f), (int)(drawY + size / 2.3f - walkCycle), size / 5.0f, { 30, 41, 59, 255 });

        // Visor glass (adjust orientation depending on direction p is facing)
        float visorOffsetX = 0.0f;
        float visorOffsetY = -size / 10.0f;
        if (facing == "left") visorOffsetX = -size / 5.0f;
        else if (facing == "right") visorOffsetX = size / 5.0f;
        else if (facing == "up") visorOffsetY = -size / 4.0f;
        else if (facing == "down") visorOffsetY = size / 12.0f;

        DrawRectangleRounded(
            { x - size / 4.0f + visorOffsetX, drawY - size / 6.0f + visorOffsetY, size * 0.5f, size * 0.3f },
            0.5f, 4, { 15, 23, 42, 255 }
        );
        DrawRectangleRounded(
            { x - size / 5.0f + visorOffsetX, drawY - size / 8.0f + visorOffsetY, size * 0.4f, size * 0.18f },
            0.5f, 4, { 34, 211, 238, 255 } // Cyan glow
        );
    }
}

inline void DrawHeartIcon(float x, float y, float scale) {
    // Elegant procedural red heart using lines and arcs
    DrawCircle((int)(x - 4 * scale), (int)y, 5 * scale, { 239, 68, 68, 255 });
    DrawCircle((int)(x + 4 * scale), (int)y, 5 * scale, { 239, 68, 68, 255 });
    DrawTriangle(
        { x - 9.4f * scale, y + 2.0f * scale },
        { x + 9.4f * scale, y + 2.0f * scale },
        { x, y + 11.0f * scale },
        { 239, 68, 68, 255 }
    );
}

inline void DrawShieldIcon(float x, float y, float scale) {
    DrawTriangle(
        { x, y - 6 * scale },
        { x - 7 * scale, y + 2 * scale },
        { x + 7 * scale, y + 2 * scale },
        { 59, 130, 246, 255 }
    );
    DrawRectangleRounded({ x - 7 * scale, y + 2 * scale, 14 * scale, 8 * scale }, 0.4f, 4, { 59, 130, 246, 255 });
    DrawRectangleRounded({ x - 4 * scale, y + 1 * scale, 8 * scale, 6 * scale }, 0.4f, 4, { 147, 197, 253, 255 });
}

inline void DrawGoldKeyIcon(float x, float y, float scale) {
    DrawCircleLines((int)x, (int)y, 6 * scale, { 251, 191, 36, 255 });
    DrawCircleLines((int)x, (int)y, 5 * scale, { 251, 191, 36, 255 });
    DrawRectangle((int)(x + 5 * scale), (int)(y - 2 * scale), 12 * scale, 4 * scale, { 251, 191, 36, 255 });
    DrawRectangle((int)(x + 11 * scale), (int)y, 3 * scale, 6 * scale, { 251, 191, 36, 255 });
    DrawRectangle((int)(x + 15 * scale), (int)y, 3 * scale, 6 * scale, { 251, 191, 36, 255 });
}

#endif // IMAGES_HPP

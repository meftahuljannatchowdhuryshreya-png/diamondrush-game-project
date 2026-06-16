#include "raylib.h"
#include "types.hpp"
#include "audio.hpp"
#include "level_data.hpp"
#include "player.hpp"
#include "enemy.hpp"
#include "environment.hpp"

#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <algorithm>
#include <cmath>
#include <ctime>

//----------------------------------------------------------------------------------
// Global States and Variables
//----------------------------------------------------------------------------------
GameScreen currentScreen = SCREEN_MENU;
Difficulty selectedDifficulty = DIFF_MEDIUM;
WeatherType selectedWeather = WEATHER_COSMIC_SPARKS;

float playerMaxHPPreset = 100.0f;
int playerLivesPreset = 3;
float enemyDmgMult = 1.0f;
float scoreMult = 1.5f;

Player pState;
int currentLevel = 1;

// Level 4 Special End Game Quest
bool isChestOpen = false;
bool trophySpawned = false;
bool trophyCollected = false;

// Highscore system
std::vector<LeaderBoardEntry> leaderboardList;
bool highscoreSaved = false;
char enteredName[16] = "\0";
int nameLetterCount = 0;

std::vector<VisualEffect> effectsList;

// Camera
Camera2D gameCamera = { 0 };

// Sound Toggle
bool soundEnabled = true;

// Timing helper
float totalTimeSec = 0.0f;

//----------------------------------------------------------------------------------
// Auxiliary Functions
//----------------------------------------------------------------------------------
void ApplyPresetDifficulty() {
    if (selectedDifficulty == DIFF_EASY) {
        playerMaxHPPreset = 120.0f;
        playerLivesPreset = 4;
        enemyDmgMult = 0.7f;
        scoreMult = 1.0f;
    } else if (selectedDifficulty == DIFF_MEDIUM) {
        playerMaxHPPreset = 100.0f;
        playerLivesPreset = 3;
        enemyDmgMult = 1.0f;
        scoreMult = 1.5f;
    } else if (selectedDifficulty == DIFF_HARD) {
        playerMaxHPPreset = 80.0f;
        playerLivesPreset = 2;
        enemyDmgMult = 1.4f;
        scoreMult = 2.5f;
    }
}

void StartNewGame() {
    currentLevel = 1;
    ApplyPresetDifficulty();

    pState.pos = mapsList[0].startPos;
    pState.size = 16.0f; // Sized smaller to fit hallways easily!
    pState.speed = 4.5f;
    pState.facing = "down";
    
    pState.isJumping = false;
    pState.jumpTick = 0;
    pState.zHeight = 0;
    pState.isCrawling = false;
    
    pState.isAttacking = false;
    pState.attackTick = 0;
    pState.attackCooldown = 0;
    pState.attackDuration = 8;
    pState.attackRange = 40.0f;
    
    pState.maxHealth = playerMaxHPPreset;
    pState.health = playerMaxHPPreset;
    pState.lives = playerLivesPreset;
    pState.isInvulnerable = true;
    pState.invulnerableTick = 60;
    
    pState.score = 0;
    pState.hasKey = false;

    // Reset components
    isChestOpen = false;
    trophySpawned = false;
    trophyCollected = false;
    highscoreSaved = false;
    enteredName[0] = '\0';
    nameLetterCount = 0;

    PopulateEntities(1, selectedDifficulty, enemyDmgMult);
    PopulateObstacles(1);
    effectsList.clear();
    
    currentScreen = SCREEN_GAME;
}

// Loads leaderboards list from a secure file txt
void LoadLeaderboards() {
    leaderboardList.clear();
    std::ifstream file("leaderboards.txt");
    if (!file.is_open()) return;

    std::string line;
    while (std::getline(file, line)) {
        std::stringstream ss(line);
        std::string name, maxLvl, diff, date, scoreStr;
        
        std::getline(ss, name, ',');
        std::getline(ss, scoreStr, ',');
        std::getline(ss, maxLvl, ',');
        std::getline(ss, diff, ',');
        std::getline(ss, date, ',');

        if (!name.empty() && !scoreStr.empty()) {
            LeaderBoardEntry entry;
            entry.name = name;
            entry.score = std::stoi(scoreStr);
            entry.maxLevel = std::stoi(maxLvl);
            entry.difficulty = diff;
            entry.date = date;
            leaderboardList.push_back(entry);
        }
    }
    file.close();

    // Sort leaderboard in descending order of score
    std::sort(leaderboardList.begin(), leaderboardList.end(), [](const LeaderBoardEntry &a, const LeaderBoardEntry &b) {
        return a.score > b.score;
    });
}

void SaveScore() {
    if (highscoreSaved) return;

    LeaderBoardEntry entry;
    entry.name = (nameLetterCount > 0) ? enteredName : "PILOT";
    entry.score = pState.score;
    entry.maxLevel = currentLevel;
    entry.difficulty = (selectedDifficulty == DIFF_EASY) ? "EASY" : (selectedDifficulty == DIFF_HARD ? "HARD" : "NORMAL");
    
    // Get current Date
    time_t t = time(0);
    struct tm *now = localtime(&t);
    char buf[12];
    strftime(buf, sizeof(buf), "%Y-%m-%d", now);
    entry.date = buf;

    leaderboardList.push_back(entry);

    // Save
    std::ofstream file("leaderboards.txt", std::ios::app);
    if (file.is_open()) {
        file << entry.name << "," << entry.score << "," << entry.maxLevel << "," << entry.difficulty << "," << entry.date << "\n";
        file.close();
    }

    highscoreSaved = true;
    LoadLeaderboards();
}

//----------------------------------------------------------------------------------
// Collision Resolvers 
//----------------------------------------------------------------------------------
void ResolveGameCollisions() {
    LevelData &lvl = mapsList[currentLevel - 1];

    // Player Sweep Attacks vs Vulnerable Robotic enemies
    if (pState.isAttacking) {
        for (size_t i = 0; i < enemiesList.size(); i++) {
            Enemy &e = enemiesList[i];
            if (e.health <= 0) continue;

            float dist = Vector2Distance(pState.pos, e.pos);
            if (dist < pState.attackRange + e.size) {
                // Apply attack damage
                e.health -= 15.0f;
                PlayGameSFX(sfxHit);

                // Add flying damage effect line
                effectsList.push_back({ e.pos, RED, 18, 0, 45, "damage_num", "-15 HP" });

                if (e.health <= 0) {
                    pState.score += (int)(200 * scoreMult);
                    PlayGameSFX(sfxExplosion);
                    effectsList.push_back({ e.pos, ORANGE, 30, 0, 50, "explosion", "DESTROYED" });

                    // Boss killed drops access key immediately 
                    if (e.type == ENEMY_BOSS) {
                        lvl.keyPos = e.pos; 
                        bossAlive = false;
                        effectsList.push_back({ e.pos, SKYBLUE, 25, 0, 75, "damage_num", "DECRYPTED ACCESS KEY DROPPED!" });
                    }
                }
            }
        }
    }

    // Enemy Collisions & Contact Hazards
    for (size_t i = 0; i < enemiesList.size(); i++) {
        Enemy &e = enemiesList[i];
        if (e.health <= 0) continue;

        float dist = Vector2Distance(pState.pos, e.pos);
        // Player escapes robot touch damage completely during execution jumps
        if (dist < (pState.size/2.0f + e.size) && !pState.isInvulnerable && !pState.isJumping) {
            float baseDamage = (e.type == ENEMY_BOSS) ? 40.0f : 20.0f;
            pState.health -= baseDamage * enemyDmgMult;
            pState.isInvulnerable = true;
            pState.invulnerableTick = 60;
            PlayGameSFX(sfxHit);
            effectsList.push_back({ pState.pos, RED, 20, 0, 50, "damage_num", "-" + std::to_string((int)(baseDamage * enemyDmgMult)) });

            if (pState.health <= 0) {
                pState.lives--;
                if (pState.lives <= 0) {
                    currentScreen = SCREEN_GAMEOVER;
                    PlayGameSFX(sfxDefeat);
                } else {
                    pState.health = pState.maxHealth;
                    pState.pos = lvl.startPos;
                }
            }
        }
    }

    // Hazard Obstacles (Spikes, Laser, Vent Gas)
    for (size_t i = 0; i < obstaclesList.size(); i++) {
        Obstacle &obs = obstaclesList[i];
        if (!obs.active) continue;

        Rectangle pRect = { pState.pos.x - pState.size/2.02f, pState.pos.y - pState.size/2.02f, pState.size, pState.size };
        if (CheckCollisionRecs(pRect, obs.rect)) {
            // Player bypasses spikes during active jumps
            if (obs.type == OBS_SPIKES && pState.isJumping) continue;
            // Player crawls neatly below thermal steam pipes and raised laser beams!
            if ((obs.type == OBS_STEAM_PIPE || obs.type == OBS_LASER_BEAM) && pState.isCrawling) continue;

            if (!pState.isInvulnerable) {
                float damage = 25.0f;
                pState.health -= damage * enemyDmgMult;
                pState.isInvulnerable = true;
                pState.invulnerableTick = 45;
                PlayGameSFX(sfxHit);
                effectsList.push_back({ pState.pos, RED, 20, 0, 50, "damage_num", "-" + std::to_string((int)(damage * enemyDmgMult)) });

                if (pState.health <= 0) {
                    pState.lives--;
                    if (pState.lives <= 0) {
                        currentScreen = SCREEN_GAMEOVER;
                        PlayGameSFX(sfxDefeat);
                    } else {
                        pState.health = pState.maxHealth;
                        pState.pos = lvl.startPos;
                    }
                }
            }
        }
    }

    // Sentry Projectiles colliding on players
    for (size_t i = 0; i < projectilesList.size(); i++) {
        Projectile &proj = projectilesList[i];
        if (proj.fromEnemy) {
            float dist = Vector2Distance(pState.pos, proj.pos);
            // Player avoids flying drone sparks during high jumps or duck crawls
            if (dist < (proj.size + pState.size/2.0f) && !pState.isInvulnerable) {
                if (!pState.isJumping && !pState.isCrawling) {
                    pState.health -= proj.damage;
                    pState.isInvulnerable = true;
                    pState.invulnerableTick = 45;
                    PlayGameSFX(sfxHit);
                    effectsList.push_back({ pState.pos, RED, 20, 0, 50, "damage_num", "-" + std::to_string((int)proj.damage) });
                    proj.life = 0; // Destroy projectile

                    if (pState.health <= 0) {
                        pState.lives--;
                        if (pState.lives <= 0) {
                            currentScreen = SCREEN_GAMEOVER;
                            PlayGameSFX(sfxDefeat);
                        } else {
                            pState.health = pState.maxHealth;
                            pState.pos = lvl.startPos;
                        }
                    }
                }
            }
        }
    }

    // Picking up cargo power-ups (Health cores, Shield charges, Score crystals)
    for (auto it = powerupsList.begin(); it != powerupsList.end();) {
        float dist = Vector2Distance(pState.pos, it->pos);
        if (dist < (it->size + pState.size/2.0f)) {
            PlayGameSFX(sfxPowerup);

            if (it->type == PW_HEALTH_PACK) {
                pState.health = fminf(pState.health + 40.0f, pState.maxHealth);
                effectsList.push_back({ it->pos, GREEN, 20, 0, 50, "heal_num", "+40 HEALTH RESTORED" });
            } else if (it->type == PW_DIAMOND) {
                pState.score += (int)(350 * scoreMult);
                effectsList.push_back({ it->pos, GOLD, 20, 0, 50, "damage_num", "+350 SCORE" });
            } else if (it->type == PW_ENERGY_SHIELD) {
                pState.isInvulnerable = true;
                pState.invulnerableTick = 180; // Extended shield
                effectsList.push_back({ it->pos, BLUE, 22, 0, 60, "heal_num", "PLASMA REINFORCEMENTS LAYERED!" });
            }
            it = powerupsList.erase(it);
        } else {
            ++it;
        }
    }

    // Pick key card and transition gates
    float keyDist = Vector2Distance(pState.pos, lvl.keyPos);
    if (keyDist < pState.size + 16.0f && !pState.hasKey && (!bossAlive || currentLevel != 4)) {
        pState.hasKey = true;
        PlayGameSFX(sfxPowerup);
        effectsList.push_back({ lvl.keyPos, GOLD, 25, 0, 70, "heal_num", "CORRIDOR CLEARANCE DECRYPTED!" });
    }

    float doorDist = Vector2Distance(pState.pos, lvl.doorPos);
    if (pState.hasKey) {
        if (currentLevel == 4) {
            // Level 4 Final Quest: Approaching the secure exit unlocks the vault chest!
            if (doorDist < pState.size + 42.0f) {
                if (!isChestOpen) {
                    isChestOpen = true;
                    trophySpawned = true;
                    PlayGameSFX(sfxPowerup);
                    
                    effectsList.push_back({ lvl.doorPos, BLUE, 20, 0, 60, "heal_num", "GATE SYSTEM ALIGNED!" });
                    effectsList.push_back({ lvl.chestPos, SKYBLUE, 25, 0, 80, "heal_num", "TROPHY RELEASED AT VAULT!" });
                }
            }

            // Collecting the sparkling Blue Trophy completes the quest and triggers victory!
            if (trophySpawned && !trophyCollected) {
                float chestDist = Vector2Distance(pState.pos, lvl.chestPos);
                if (chestDist < pState.size + 30.0f) {
                    trophyCollected = true;
                    PlayGameSFX(sfxPowerup);
                    pState.score += (int)(5000 * scoreMult);
                    effectsList.push_back({ pState.pos, SKYBLUE, 30, 0, 60, "heal_num", "+5000 STAR TROPHY CLAIMED!" });
                    
                    // Direct level transition to victory scene
                    currentScreen = SCREEN_VICTORY;
                }
            }
        } 
        
        // Level 1-3 progress checks
        else {
            if (doorDist < pState.size + 24.0f) {
                currentLevel++;
                PlayGameSFX(sfxPowerup);
                pState.hasKey = false;
                pState.pos = mapsList[currentLevel - 1].startPos;
                pState.isJumping = false;
                pState.isCrawling = false;
                pState.zHeight = 0;
                pState.isInvulnerable = true;
                pState.invulnerableTick = 60;
                PopulateEntities(currentLevel, selectedDifficulty, enemyDmgMult);
                PopulateObstacles(currentLevel);
            }
        }
    }
}

//----------------------------------------------------------------------------------
// Main Entry Loader 
//----------------------------------------------------------------------------------
int main() {
    InitWindow(1024, 640, "Starship Decryptor: Custom Modular Edition");
    SetTargetFPS(60);
    
    PopulateLevelConfigs();
    InitChiptunes();
    LoadLeaderboards();

    // Spawn initial stars backgrounds
    std::vector<Vector2> stars;
    for (int i = 0; i < 80; i++) {
        stars.push_back({ (float)(rand() % 1024), (float)(rand() % 640) });
    }

    while (!WindowShouldClose()) {
        totalTimeSec += GetFrameTime();
        
        // -------------------------------------------------------------------------
        // Core Updates
        // -------------------------------------------------------------------------
        if (currentScreen == SCREEN_GAME) {
            UpdatePlayer(pState, mapsList[currentLevel - 1].grid);
            UpdateEnemies(pState, enemyDmgMult);
            UpdateProjectiles();
            UpdateObstacles(totalTimeSec);
            UpdateWeather(selectedWeather, mapsList[currentLevel - 1].width, mapsList[currentLevel - 1].height);
            ResolveGameCollisions();

            // Update Effects and flyout logs
            for (auto it = effectsList.begin(); it != effectsList.end();) {
                it->life++;
                if (it->life >= it->maxLife) {
                    it = effectsList.erase(it);
                } else {
                    ++it;
                }
            }

            // Adjust Game camera smooth interpolation
            gameCamera.target = pState.pos;
            gameCamera.offset = { 512.0f, 320.0f }; // middle screen focus
            gameCamera.rotation = 0.0f;
            gameCamera.zoom = 1.0f;

            // Clamp Camera targets inside maps boundaries
            float limitW = mapsList[currentLevel - 1].width;
            float limitH = mapsList[currentLevel - 1].height;
            if (gameCamera.target.x < 512.0f) gameCamera.target.x = 512.0f;
            if (gameCamera.target.y < 320.0f) gameCamera.target.y = 320.0f;
            if (gameCamera.target.x > limitW - 512.0f) gameCamera.target.x = limitW - 512.0f;
            if (gameCamera.target.y > limitH - 320.0f) gameCamera.target.y = limitH - 320.0f;

            if (IsKeyPressed(KEY_P) || IsKeyPressed(KEY_ESCAPE)) {
                currentScreen = SCREEN_PAUSED;
                PlayGameSFX(sfxSelect);
            }
        }

        // -------------------------------------------------------------------------
        // Drafting & Rendering Pipelines
        // -------------------------------------------------------------------------
        BeginDrawing();
        ClearBackground({ 10, 15, 26, 255 }); // Dark Deep space canvas

        // -------------------------------------------------------------------------
        // SCREEN: MENU RENDERING
        // -------------------------------------------------------------------------
        if (currentScreen == SCREEN_MENU) {
            // Floating background starfields
            for (size_t i = 0; i < stars.size(); i++) {
                DrawCircle(stars[i].x, stars[i].y, 1.2f, { 147, 197, 253, 150 });
            }

            // Retro title display
            DrawText("STARSHIP DECRYPTOR", 512 - MeasureText("STARSHIP DECRYPTOR", 36)/2, 80, 36, VIOLET);
            DrawText("EPIC MODULAR C++ EDITION", 512 - MeasureText("EPIC MODULAR C++ EDITION", 14)/2, 125, 14, SKYBLUE);

            // Menu Options Buttons
            Rectangle rStart = { 362, 220, 300, 48 };
            bool hStart = CheckCollisionPointRec(GetMousePosition(), rStart);
            DrawRectangleRec(rStart, hStart ? PURPLE : VIOLET);
            DrawRectangleLinesEx(rStart, 2.0f, WHITE);
            DrawText("DEPLOY TO MISSION", 400, 234, 16, WHITE);
            if (hStart && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) { PlayGameSFX(sfxSelect); StartNewGame(); }

            Rectangle rLdr = { 362, 290, 300, 48 };
            bool hLdr = CheckCollisionPointRec(GetMousePosition(), rLdr);
            DrawRectangleRec(rLdr, hLdr ? PURPLE : VIOLET);
            DrawRectangleLinesEx(rLdr, 2.0f, WHITE);
            DrawText("HIGH SCORES ARCHIVE", 390, 304, 16, WHITE);
            if (hLdr && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) { PlayGameSFX(sfxSelect); currentScreen = SCREEN_LEADERBOARD; }

            Rectangle rMan = { 362, 360, 300, 48 };
            bool hMan = CheckCollisionPointRec(GetMousePosition(), rMan);
            DrawRectangleRec(rMan, hMan ? PURPLE : VIOLET);
            DrawRectangleLinesEx(rMan, 2.0f, WHITE);
            DrawText("PILOT FLIGHT MANUAL", 395, 374, 16, WHITE);
            if (hMan && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) { PlayGameSFX(sfxSelect); currentScreen = SCREEN_MANUAL; }

            Rectangle rSet = { 362, 430, 300, 48 };
            bool hSet = CheckCollisionPointRec(GetMousePosition(), rSet);
            DrawRectangleRec(rSet, hSet ? PURPLE : VIOLET);
            DrawRectangleLinesEx(rSet, 2.0f, WHITE);
            DrawText("SHIP CALIBRATIONS", 410, 444, 16, WHITE);
            if (hSet && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) { PlayGameSFX(sfxSelect); currentScreen = SCREEN_SETTINGS; }

            DrawText("Controls: WASD=Move | SPACE=Jump | LSHIFT=Crawl | LCLICK or F=Swipe attack", 512 - MeasureText("Controls: WASD=Move | SPACE=Jump | LSHIFT=Crawl | LCLICK or F=Swipe attack", 12)/2, 530, 12, GRAY);
        }

        // -------------------------------------------------------------------------
        // SCREEN: GAME WORLD RENDERING
        // -------------------------------------------------------------------------
        else if (currentScreen == SCREEN_GAME) {
            LevelData &lvl = mapsList[currentLevel - 1];

            BeginMode2D(gameCamera);

            // Draw Rooms Backplates and boundaries
            for (size_t i = 0; i < lvl.rooms.size(); i++) {
                Room &rm = lvl.rooms[i];
                DrawRectangle(rm.x * 32, rm.y * 32, rm.w * 32, rm.h * 32, rm.color);
                DrawRectangleLines(rm.x * 32, rm.y * 32, rm.w * 32, rm.h * 32, { 148, 163, 184, 50 });
                DrawText(rm.name.c_str(), rm.x * 32 + 10, rm.y * 32 + 10, 11, {255,255,255,100});
            }

            // Draw level Grid blocks
            for (int r = 0; r < 20; r++) {
                for (int c = 0; c < 32; c++) {
                    if (lvl.grid[r][c] == 1) { // Solid Steel wall blocks
                        DrawRectangle(c * 32, r * 32, 32, 32, { 43, 58, 82, 255 });
                        DrawRectangleLines(c * 32, r * 32, 32, 32, { 71, 85, 105, 255 });
                    } else if (lvl.grid[r][c] == 2) { // Server towers and decors
                        DrawRectangle(c * 32, r * 32, 32, 32, { 30, 41, 59, 255 });
                        DrawRectangleLines(c * 32, r * 32, 32, 32, { 239, 68, 68, 80 });
                    }
                }
            }

            // Draw Key Card clearance
            if (!pState.hasKey && (!bossAlive || currentLevel != 4)) {
                float keyOsc = sinf(totalTimeSec * 5.0f) * 4.0f;
                DrawRectangle(lvl.keyPos.x - 10, lvl.keyPos.y - 6 + keyOsc, 20, 12, GOLD);
                DrawRectangleLinesEx({ lvl.keyPos.x - 10, lvl.keyPos.y - 6 + keyOsc, 20, 12 }, 1.5f, YELLOW);
                DrawText("ACCESS", lvl.keyPos.x - 14, lvl.keyPos.y + 10 + keyOsc, 7, GOLD);
            }

            // Draw Exit transition hatch door
            DrawRectangle(lvl.doorPos.x - 16, lvl.doorPos.y - 24, 32, 48, pState.hasKey ? DARKGREEN : MAROON);
            DrawRectangleLinesEx({ lvl.doorPos.x - 16, lvl.doorPos.y - 24, 32, 48 }, 2.0f, WHITE);
            DrawText(pState.hasKey ? "OPEN" : "LOCK", lvl.doorPos.x - MeasureText(pState.hasKey ? "OPEN" : "LOCK", 8)/2, lvl.doorPos.y + 28, 8, WHITE);

            // Draw Level 4 Chest opening blueprints & Sparkling blue trophy
            if (currentLevel == 4) {
                if (isChestOpen) {
                    // Open bottom base
                    DrawRectangle(lvl.chestPos.x - 16, lvl.chestPos.y, 32, 12, GOLD);
                    DrawRectangleLinesEx({ lvl.chestPos.x - 16, lvl.chestPos.y, 32, 12 }, 1.5f, ORANGE);

                    // Core blue particle generator space
                    DrawRectangle(lvl.chestPos.x - 12, lvl.chestPos.y - 4, 24, 6, BLUE);

                    // Tipped lid back and open
                    DrawRectangle(lvl.chestPos.x - 16, lvl.chestPos.y - 12, 32, 8, ORANGE);
                    DrawRectangleLinesEx({ lvl.chestPos.x - 16, lvl.chestPos.y - 12, 32, 8 }, 1.5f, GOLD);
                } else {
                    // Closed chest
                    DrawRectangle(lvl.chestPos.x - 16, lvl.chestPos.y - 12, 32, 24, GOLD);
                    DrawRectangleLinesEx({ lvl.chestPos.x - 16, lvl.chestPos.y - 12, 32, 24 }, 1.5f, ORANGE);
                    DrawRectangle(lvl.chestPos.x - 4, lvl.chestPos.y, 8, 8, RED); // latch
                }

                // Render beautiful blue trophy cup floating above chest!
                if (trophySpawned && !trophyCollected) {
                    float tBounce = sinf(totalTimeSec * 4.0f) * 6.0f;
                    float ty = lvl.chestPos.y - 18 + tBounce;

                    // Bowl top shape
                    DrawRectangleRec({ lvl.chestPos.x - 10, ty - 12, 20, 10 }, SKYBLUE);
                    DrawRectangleLinesEx({ lvl.chestPos.x - 10, ty - 12, 20, 10 }, 1.0f, BLUE);

                    // Stem
                    DrawRectangle(lvl.chestPos.x - 2, ty - 2, 4, 8, BLUE);

                    // Base
                    DrawRectangle(lvl.chestPos.x - 8, ty + 6, 16, 4, SKYBLUE);
                    DrawRectangleLinesEx({ lvl.chestPos.x - 8, ty + 6, 16, 4 }, 1.0f, BLUE);

                    // Little side rings handles
                    DrawCircleLines(lvl.chestPos.x - 10, ty - 7, 3, SKYBLUE);
                    DrawCircleLines(lvl.chestPos.x + 10, ty - 7, 3, SKYBLUE);
                }
            }

            // Draw Obstacles (Spikes, Moving Lasers)
            for (size_t i = 0; i < obstaclesList.size(); i++) {
                Obstacle &obs = obstaclesList[i];
                if (!obs.active) continue;

                if (obs.type == OBS_SPIKES) {
                    DrawRectangleRec(obs.rect, RED);
                    DrawRectangleLinesEx(obs.rect, 1.5f, MAROON);
                    // spike texture
                    DrawTriangle({ obs.rect.x, obs.rect.y + obs.rect.height }, { obs.rect.x + obs.rect.width/2.0f, obs.rect.y }, { obs.rect.x + obs.rect.width, obs.rect.y + obs.rect.height }, WHITE);
                } else if (obs.type == OBS_LASER_BEAM) {
                    DrawRectangleRec(obs.rect, SKYBLUE);
                    DrawRectangleLinesEx(obs.rect, 2.0f, BLUE);
                } else if (obs.type == OBS_STEAM_PIPE) {
                    DrawRectangleRec(obs.rect, GRAY);
                    DrawRectangleLinesEx(obs.rect, 1.5f, BLACK);
                    // visual steam leak
                    if (rand() % 10 > 7) {
                        DrawCircle(obs.rect.x + obs.rect.width/2.0f, obs.rect.y - 10, 6, { 255, 255, 255, 100 });
                    }
                }
            }

            // Draw Powerups
            for (size_t i = 0; i < powerupsList.size(); i++) {
                PowerUp &pw = powerupsList[i];
                float osc = sinf(totalTimeSec * 4.0f + pw.phase) * 3.0f;
                if (pw.type == PW_HEALTH_PACK) {
                    DrawRectangle(pw.pos.x - 8, pw.pos.y - 8 + osc, 16, 16, GREEN);
                    // red cross sign
                    DrawRectangle(pw.pos.x - 2, pw.pos.y - 5 + osc, 4, 10, WHITE);
                    DrawRectangle(pw.pos.x - 5, pw.pos.y - 2 + osc, 10, 4, WHITE);
                } else if (pw.type == PW_DIAMOND) {
                    DrawPoly({ pw.pos.x, pw.pos.y + osc }, 4, pw.size, 0.0f, GOLD);
                    DrawPolyLines({ pw.pos.x, pw.pos.y + osc }, 4, pw.size + 1.0f, 0.0f, WHITE);
                } else if (pw.type == PW_ENERGY_SHIELD) {
                    DrawCircle(pw.pos.x, pw.pos.y + osc, pw.size, { 59, 130, 246, 150 });
                    DrawCircleLines(pw.pos.x, pw.pos.y + osc, pw.size + 2.0f, SKYBLUE);
                }
            }

            // Draw Projectiles
            for (size_t i = 0; i < projectilesList.size(); i++) {
                Projectile &proj = projectilesList[i];
                DrawCircle(proj.pos.x, proj.pos.y, proj.size, proj.fromEnemy ? VIOLET : YELLOW);
                DrawCircleLines(proj.pos.x, proj.pos.y, proj.size + 1.5f, WHITE);
            }

            // Draw robotic enemies
            for (size_t i = 0; i < enemiesList.size(); i++) {
                Enemy &e = enemiesList[i];
                if (e.health <= 0) continue;

                // Render robot circular body and scanning lines
                DrawCircle(e.pos.x, e.pos.y, e.size, e.color);
                DrawCircleLines(e.pos.x, e.pos.y, e.size + 2.0f, WHITE);
                // scanner eye light
                DrawCircle(e.pos.x + cosf(e.headingAngle) * (e.size - 4.0f), e.pos.y + sinf(e.headingAngle) * (e.size - 4.0f), 4.0f, RED);

                // Draw secondary reactor shield bubble for Sector Boss
                if (e.type == ENEMY_BOSS) {
                    float pulse = sinf(totalTimeSec * 6.0f) * 4.0f;
                    DrawCircleLines(e.pos.x, e.pos.y, e.size + 12.0f + pulse, { 220, 38, 38, 120 });
                    // Draw HP bar
                    DrawRectangle(e.pos.x - 30, e.pos.y - e.size - 14, 60, 5, BLACK);
                    DrawRectangle(e.pos.x - 30, e.pos.y - e.size - 14, (int)(60 * (e.health / e.maxHealth)), 5, RED);
                }
            }

            // Draw Player character with space pilot helmet!
            float shadowScale = 1.0f - pState.zHeight / 60.0f;
            DrawEllipse(pState.pos.x, pState.pos.y + pState.size/2.0f + 2.0f, 8.0f * shadowScale, 3.0f * shadowScale, { 0, 0, 0, 100 });

            float drawH = pState.isCrawling ? pState.size * 0.50f : pState.size;
            float drawW = pState.isCrawling ? pState.size * 1.35f : pState.size;

            // Translucent blink during damage invulnerability
            if (!pState.isInvulnerable || (pState.invulnerableTick % 8 > 4)) {
                // Main chassis suit
                DrawRectangle(pState.pos.x - drawW/2.0f, pState.pos.y - drawH/2.0f - pState.zHeight, drawW, drawH, SKYBLUE);
                DrawRectangleLinesEx({ pState.pos.x - drawW/2.0f, pState.pos.y - drawH/2.0f - pState.zHeight, drawW, drawH }, 1.5f, BLUE);
                
                // Helmet visor circle
                DrawCircle(pState.pos.x, pState.pos.y - drawH/4.0f - pState.zHeight, 5, { 30, 41, 59, 255 });
                DrawCircleLines(pState.pos.x, pState.pos.y - drawH/4.0f - pState.zHeight, 5.5f, WHITE);
            }

            // Draw weapon swing arcs
            if (pState.isAttacking) {
                float range = pState.attackRange;
                DrawCircleSectorLines(pState.pos, range, 0.0f, 360.0f, 20, { 59, 130, 246, 180 });
                DrawCircleLines(pState.pos.x, pState.pos.y, range, { 147, 197, 253, 100 });
            }

            // Draw climate weather particles
            for (size_t i = 0; i < weatherParticlesList.size(); i++) {
                WeatherParticle &wp = weatherParticlesList[i];
                DrawCircle(wp.pos.x, wp.pos.y, wp.size, { wp.color.r, wp.color.g, wp.color.b, (unsigned char)(wp.alpha * 255) });
            }

            // Flying floating texts
            for (size_t i = 0; i < effectsList.size(); i++) {
                VisualEffect &ef = effectsList[i];
                DrawText(ef.text.c_str(), ef.pos.x - MeasureText(ef.text.c_str(), ef.size)/2, ef.pos.y - ef.life - 10, ef.size, ef.color);
            }

            EndMode2D();

            // Draw HUD Interface overlays (fixed screen space)
            DrawRectangle(0, 0, 1024, 52, { 15, 23, 42, 230 });
            DrawRectangleLinesEx({ 0, 0, 1024, 52 }, 1.5f, VIOLET);

            DrawText(FormatText("SECTOR %d: %s", currentLevel, lvl.name.c_str()), 20, 18, 16, WHITE);

            // Health core meter
            char hpText[32];
            sprintf(hpText, "HEALTH: %d/%d", (int)pState.health, (int)pState.maxHealth);
            DrawText(hpText, 350, 18, 14, GREEN);
            DrawRectangle(475, 18, 100, 14, BLACK);
            DrawRectangle(475, 18, (int)(100 * (pState.health / pState.maxHealth)), 14, GREEN);

            // Access Clearance status indicator
            DrawText("CLEARANCE KEY:", 620, 18, 14, GOLD);
            DrawRectangle(735, 18, 30, 14, pState.hasKey ? GREEN : RED);
            DrawText(pState.hasKey ? "YES" : "NO", 740, 21, 10, WHITE);

            // Dynamic Score metrics
            DrawText(FormatText("SCORE: %05d", pState.score), 790, 18, 14, YELLOW);
            DrawText(FormatText("LIVES: %d", pState.lives), 930, 18, 14, SKYBLUE);
        }

        // -------------------------------------------------------------------------
        // SCREEN: SETTINGS RENDERING
        // -------------------------------------------------------------------------
        else if (currentScreen == SCREEN_SETTINGS) {
            DrawText("SHIP SYSTEM CALIBRATIONS", 512 - MeasureText("SHIP SYSTEM CALIBRATIONS", 24)/2, 100, 24, VIOLET);

            // Difficulty preset sliders
            DrawText("CHALLENGE COEFFICIENT:", 180, 200, 16, SKYBLUE);
            
            Rectangle rEasy = { 460, 190, 100, 36 };
            Rectangle rMed = { 575, 190, 100, 36 };
            Rectangle rHard = { 690, 190, 100, 36 };

            DrawRectangleRec(rEasy, selectedDifficulty == DIFF_EASY ? GREEN : GRAY);
            DrawText("EASY", 493, 201, 14, WHITE);
            if (CheckCollisionPointRec(GetMousePosition(), rEasy) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                PlayGameSFX(sfxSelect); selectedDifficulty = DIFF_EASY; ApplyPresetDifficulty();
            }

            DrawRectangleRec(rMed, selectedDifficulty == DIFF_MEDIUM ? SKYBLUE : GRAY);
            DrawText("NORMAL", 601, 201, 14, WHITE);
            if (CheckCollisionPointRec(GetMousePosition(), rMed) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                PlayGameSFX(sfxSelect); selectedDifficulty = DIFF_MEDIUM; ApplyPresetDifficulty();
            }

            DrawRectangleRec(rHard, selectedDifficulty == DIFF_HARD ? RED : GRAY);
            DrawText("HARD", 723, 201, 14, WHITE);
            if (CheckCollisionPointRec(GetMousePosition(), rHard) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                PlayGameSFX(sfxSelect); selectedDifficulty = DIFF_HARD; ApplyPresetDifficulty();
            }

            // Weather presetter
            DrawText("ATMOSPHERIC WEATHER:", 180, 280, 16, SKYBLUE);
            const char* weatherNames[5] = { "CLEAR", "COSMIC SPARKS", "SOLAR RAIN", "NEBULA MIST", "VOID SNOW" };
            for (int i = 0; i < 5; i++) {
                Rectangle rW = { 460 + (float)(i % 3 * 165), 270 + (float)(i / 3 * 50), 150, 36 };
                bool hW = CheckCollisionPointRec(GetMousePosition(), rW);
                DrawRectangleRec(rW, selectedWeather == i ? PURPLE : (hW ? DARKGRAY : GRAY));
                DrawText(weatherNames[i], rW.x + 10, rW.y + 11, 11, WHITE);
                if (hW && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                    PlayGameSFX(sfxSelect);
                    selectedWeather = (WeatherType)i;
                    weatherParticlesList.clear();
                }
            }

            // Return to master module menu
            Rectangle rBack = { 362, 450, 300, 48 };
            bool hBack = CheckCollisionPointRec(GetMousePosition(), rBack);
            DrawRectangleRec(rBack, hBack ? PURPLE : VIOLET);
            DrawText("RETURN TO MAIN CONTROL", 398, 464, 16, WHITE);
            if (hBack && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) { PlayGameSFX(sfxSelect); currentScreen = SCREEN_MENU; }
        }

        // -------------------------------------------------------------------------
        // SCREEN: MANUAL RENDERING
        // -------------------------------------------------------------------------
        else if (currentScreen == SCREEN_MANUAL) {
            DrawText("PILOT FLIGHT MANUAL", 512 - MeasureText("PILOT FLIGHT MANUAL", 24)/2, 60, 24, VIOLET);

            int yOff = 130;
            DrawText("KEY SYMBOLS & BEHAVIORS", 120, yOff, 15, SKYBLUE);
            DrawText("- WASD or ARROW KEYS: Move pilot around ship deck.", 120, yOff + 35, 13, WHITE);
            DrawText("- SPACEBAR or J: Jump into air to leap high-altitude projectiles and floor spike block traps.", 120, yOff + 65, 13, WHITE);
            DrawText("- LEFT SHIFT or C: Hold down to crouch/crawl under moving lasers and steaming hazard vents.", 120, yOff + 95, 13, WHITE);
            DrawText("- LEFT CLICK or F: Swipe with light pulses to clear hostile robot forces and damage Sector Boss.", 120, yOff + 125, 13, WHITE);
            DrawText("- THE MISSION: Find encryption key inside cargo sectors, decrypt security vault and seek transition port.", 120, yOff + 155, 13, WHITE);
            DrawText("- LEVEL 4 VAULT: Align security gate at the extreme right vault, open chest & claim BLUE STAR TROPHY!", 120, yOff + 185, 13, GOLD);

            // Back button
            Rectangle rBack = { 362, 480, 300, 48 };
            bool hBack = CheckCollisionPointRec(GetMousePosition(), rBack);
            DrawRectangleRec(rBack, hBack ? PURPLE : VIOLET);
            DrawText("RETURN TO MAIN CONTROL", 398, 494, 16, WHITE);
            if (hBack && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) { PlayGameSFX(sfxSelect); currentScreen = SCREEN_MENU; }
        }

        // -------------------------------------------------------------------------
        // SCREEN: LEADERBOARD RENDERING
        // -------------------------------------------------------------------------
        else if (currentScreen == SCREEN_LEADERBOARD) {
            DrawText("PILOTS ACCOMPLISHMENTS LEAGUE", 512 - MeasureText("PILOTS ACCOMPLISHMENTS LEAGUE", 24)/2, 80, 24, VIOLET);

            DrawText("NAME", 220, 160, 14, SKYBLUE);
            DrawText("SCORE", 420, 160, 14, SKYBLUE);
            DrawText("MAX SECTOR", 580, 160, 14, SKYBLUE);
            DrawText("DIFFICULTY", 740, 160, 14, SKYBLUE);

            int displayCount = std::min((int)leaderboardList.size(), 8);
            for (int i = 0; i < displayCount; i++) {
                LeaderBoardEntry &ent = leaderboardList[i];
                DrawText(ent.name.c_str(), 220, 200 + i * 28, 13, WHITE);
                DrawText(FormatText("%05d", ent.score), 420, 200 + i * 28, 13, YELLOW);
                DrawText(FormatText("SECTOR %d", ent.maxLevel), 580, 200 + i * 28, 13, WHITE);
                DrawText(ent.difficulty.c_str(), 740, 200 + i * 28, 13, PURPLE);
            }

            if (displayCount == 0) {
                DrawText("No flight accomplishments logged yet.", 512 - MeasureText("No flight accomplishments logged yet.", 14)/2, 280, 14, GRAY);
            }

            Rectangle rBack = { 362, 480, 300, 48 };
            bool hBack = CheckCollisionPointRec(GetMousePosition(), rBack);
            DrawRectangleRec(rBack, hBack ? PURPLE : VIOLET);
            DrawText("RETURN TO MAIN CONTROL", 398, 494, 16, WHITE);
            if (hBack && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) { PlayGameSFX(sfxSelect); currentScreen = SCREEN_MENU; }
        }

        // -------------------------------------------------------------------------
        // SCREEN: GAMEOVER RENDERING
        // -------------------------------------------------------------------------
        else if (currentScreen == SCREEN_GAMEOVER) {
            DrawText("TRANSMISSION TERMINATED", 512 - MeasureText("TRANSMISSION TERMINATED", 32)/2, 120, 32, RED);
            DrawText("Your pilot life modules suffered complete core failure.", 512 - MeasureText("Your pilot life modules suffered complete core failure.", 14)/2, 180, 14, SKYBLUE);

            DrawText(FormatText("ACQUIRED SCORE: %d", pState.score), 512 - MeasureText(FormatText("ACQUIRED SCORE: %d", pState.score), 18)/2, 240, 18, YELLOW);

            // Log highscores name input fields
            if (!highscoreSaved) {
                DrawText("INPUT PILOT TAG FOR RECORD SYSTEM:", 512 - MeasureText("INPUT PILOT TAG FOR RECORD SYSTEM:", 14)/2, 300, 14, GRAY);
                
                // Read keys pressed
                int key = GetCharPressed();
                while (key > 0) {
                    if ((key >= 32) && (key <= 125) && (nameLetterCount < 15)) {
                        enteredName[nameLetterCount] = (char)key;
                        enteredName[nameLetterCount+1] = '\0';
                        nameLetterCount++;
                    }
                    key = GetCharPressed();
                }

                if (IsKeyPressed(KEY_BACKSPACE)) {
                    nameLetterCount--;
                    if (nameLetterCount < 0) nameLetterCount = 0;
                    enteredName[nameLetterCount] = '\0';
                }

                DrawRectangle(362, 330, 300, 36, {20,30,50,255});
                DrawRectangleLinesEx({362,330,300,36}, 1.5f, GOLD);
                DrawText(enteredName, 380, 341, 16, WHITE);

                Rectangle rSave = { 412, 385, 200, 36 };
                bool hSave = CheckCollisionPointRec(GetMousePosition(), rSave);
                DrawRectangleRec(rSave, hSave ? PURPLE : VIOLET);
                DrawText("LOG PILOT TAG", 460, 396, 14, WHITE);
                if ((hSave && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) || IsKeyPressed(KEY_ENTER)) {
                    PlayGameSFX(sfxSelect);
                    SaveScore();
                }
            } else {
                DrawText("TAG LOGGED IN DATABASE!", 512 - MeasureText("TAG LOGGED IN DATABASE!", 14)/2, 340, 14, GREEN);
            }

            Rectangle rMenu = { 362, 470, 300, 48 };
            bool hMenu = CheckCollisionPointRec(GetMousePosition(), rMenu);
            DrawRectangleRec(rMenu, hMenu ? PURPLE : VIOLET);
            DrawText("RETURN TO SHIP CONTROL", 398, 484, 16, WHITE);
            if (hMenu && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) { PlayGameSFX(sfxSelect); currentScreen = SCREEN_MENU; }
        }

        // -------------------------------------------------------------------------
        // SCREEN: VICTORY CELEBRATION RENDERING
        // -------------------------------------------------------------------------
        else if (currentScreen == SCREEN_VICTORY) {
            DrawText("STARSHIP DECRYPTED SUCCESSFULLY!", 512 - MeasureText("STARSHIP DECRYPTED SUCCESSFULLY!", 28)/2, 100, 28, GOLD);
            DrawText("The legendary blue star trophy has been retrieved!", 512 - MeasureText("The legendary blue star trophy has been retrieved!", 14)/2, 150, 14, SKYBLUE);

            // Floating trophy celebration render!
            float bAngle = sinf(totalTimeSec * 5.0f) * 15.0f;
            float bY = 240 + sinf(totalTimeSec * 3.0f) * 8.0f;
            
            // Draw floating trophy cup
            DrawRectangleRec({ 512 - 20, bY - 20, 40, 20 }, SKYBLUE);
            DrawRectangleLinesEx({ 512 - 20, bY - 20, 40, 20 }, 1.5f, BLUE);
            DrawRectangle(512 - 4, bY, 8, 16, BLUE);
            DrawRectangle(512 - 16, bY + 16, 32, 6, SKYBLUE);
            DrawCircleLines(512 - 20, bY - 10, 6, SKYBLUE);
            DrawCircleLines(512 + 20, bY - 10, 6, SKYBLUE);

            DrawText(FormatText("FINAL COMBAT SCORE: %d", pState.score), 512 - MeasureText(FormatText("FINAL COMBAT SCORE: %d", pState.score), 18)/2, 310, 18, YELLOW);

            if (!highscoreSaved) {
                DrawText("INPUT CELEBRITY TAG:", 512 - MeasureText("INPUT CELEBRITY TAG:", 14)/2, 360, 14, GRAY);
                
                int key = GetCharPressed();
                while (key > 0) {
                    if ((key >= 32) && (key <= 125) && (nameLetterCount < 15)) {
                        enteredName[nameLetterCount] = (char)key;
                        enteredName[nameLetterCount+1] = '\0';
                        nameLetterCount++;
                    }
                    key = GetCharPressed();
                }

                if (IsKeyPressed(KEY_BACKSPACE)) {
                    nameLetterCount--;
                    if (nameLetterCount < 0) nameLetterCount = 0;
                    enteredName[nameLetterCount] = '\0';
                }

                DrawRectangle(362, 390, 300, 36, {20,30,50,255});
                DrawRectangleLinesEx({362,390,300,36}, 1.5f, GOLD);
                DrawText(enteredName, 380, 401, 16, WHITE);

                Rectangle rSave = { 412, 440, 200, 34 };
                bool hSave = CheckCollisionPointRec(GetMousePosition(), rSave);
                DrawRectangleRec(rSave, hSave ? PURPLE : VIOLET);
                DrawText("LOG PILOT TAG", 460, 450, 14, WHITE);
                if ((hSave && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) || IsKeyPressed(KEY_ENTER)) {
                    PlayGameSFX(sfxSelect);
                    SaveScore();
                }
            } else {
                DrawText("TAG LOGGED IN DATABASE!", 512 - MeasureText("TAG LOGGED IN DATABASE!", 14)/2, 380, 14, GREEN);
            }

            Rectangle rMenu = { 362, 510, 300, 48 };
            bool hMenu = CheckCollisionPointRec(GetMousePosition(), rMenu);
            DrawRectangleRec(rMenu, hMenu ? PURPLE : VIOLET);
            DrawText("RETURN TO CONTROL SYSTEM", 385, 524, 16, WHITE);
            if (hMenu && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) { PlayGameSFX(sfxSelect); currentScreen = SCREEN_MENU; }
        }

        // -------------------------------------------------------------------------
        // SCREEN: PAUSE OVERLAYS RENDERING
        // -------------------------------------------------------------------------
        else if (currentScreen == SCREEN_PAUSED) {
            DrawRectangle(0, 0, 1024, 640, { 10, 10, 10, 150 });
            DrawText("DECRYPTION SUSPENDED", 512 - MeasureText("DECRYPTION SUSPENDED", 30)/2, 200, 30, SKYBLUE);
            DrawText("Press P or ESC to Resume", 512 - MeasureText("Press P or ESC to Resume", 14)/2, 250, 14, WHITE);

            Rectangle rAb = { 362, 320, 300, 48 };
            bool hAb = CheckCollisionPointRec(GetMousePosition(), rAb);
            DrawRectangleRec(rAb, hAb ? PURPLE : VIOLET);
            DrawText("ABORT MISSION & QUIT", 412, 334, 16, WHITE);

            if (hAb && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                PlayGameSFX(sfxSelect);
                currentScreen = SCREEN_MENU;
            }

            if (IsKeyPressed(KEY_P) || IsKeyPressed(KEY_ESCAPE)) {
                currentScreen = SCREEN_GAME;
                PlayGameSFX(sfxSelect);
            }
        }

        EndDrawing();
    }

    CloseChiptunes();
    CloseWindow();
    return 0;
}

/**
 * @file main.cpp
 * @brief Space Diamond Quest: Raylib C++ Edition
 * 
 * An action-adventure Diamond Quest game styled with among-us like spaceship corridors.
 * Features:
 * - 4 procedurally packed levels with increasing difficulty.
 * - Dynamic interactive elements: Jumping (J key), Crawling (C key), and Slashing (Space).
 * - Multi-tiered robot AI including patrolling guardians, active chasers, and stationary turrets.
 * - Massive lvl 4 final boss displaying spiral bullet patterns and key drop.
 * - Interactive chiptune synthesizer using procedural wave rendering.
 * - Active dynamic weather effects (Solar rain, cosmic sparks, nebula fog, void snow).
 * - In-game custom HUD, Lives, Score, Difficulty selectors, Settings, Manual, and Saveable Leaderboard.
 * 
 * To Compile locally:
 *   g++ main.cpp -lraylib -lopengl32 -lgdi32 -lwinmm -o space_diamond_quest     (Windows)
 *   g++ main.cpp -lraylib -framework OpenGL -framework Cocoa -framework IOKit -o space_diamond_quest (macOS)
 *   g++ main.cpp -lraylib -lGL -lm -lpthread -ldl -lrt -lX11 -o space_diamond_quest (Linux)
 */

#include "raylib.h"
#include "raymath.h"
#include <vector>

#ifndef CYAN
#define CYAN CLITERAL(Color){ 0, 255, 255, 255 }
#endif
#ifndef INDIGO
#define INDIGO CLITERAL(Color){ 63, 81, 181, 255 }
#endif
#include <string>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <algorithm>
#include <fstream>
#include <sstream>

#ifndef PI
#define PI 3.14159265358979323846f
#endif

//----------------------------------------------------------------------------------
// Enums & Structs Declarations
//----------------------------------------------------------------------------------
enum GameScreen {
    SCREEN_MENU,
    SCREEN_GAME,
    SCREEN_SETTINGS,
    SCREEN_MANUAL,
    SCREEN_LEADERBOARD,
    SCREEN_PAUSED,
    SCREEN_GAMEOVER,
    SCREEN_VICTORY
};

enum Difficulty {
    DIFF_EASY,
    DIFF_MEDIUM,
    DIFF_HARD
};

enum WeatherType {
    WEATHER_CLEAR,
    WEATHER_COSMIC_SPARKS,
    WEATHER_SOLAR_RAIN,
    WEATHER_NEBULA_DAMP,
    WEATHER_VOID_SNOW
};

enum ObstacleType {
    OBS_SPIKES,
    OBS_LASER_BEAM,
    OBS_HANGING_WIRES,
    OBS_STEAM_PIPE
};

enum EnemyType {
    ENEMY_PATROL,
    ENEMY_CHASER,
    ENEMY_SHOOTER,
    ENEMY_BOSS
};

enum PowerUpType {
    PW_HEALTH_PACK,
    PW_DIAMOND,
    PW_ENERGY_SHIELD
};

struct Room {
    std::string name;
    int x; // grid coordinates
    int y;
    int w;
    int h;
    Color color;
};

struct LevelData {
    int id;
    std::string name;
    int width;
    int height;
    int grid[20][32]; // grid system (0=floor, 1=wall, 2=machine)
    std::vector<Room> rooms;
    Vector2 startPos;
    Vector2 keyPos;
    Vector2 doorPos;
    Vector2 chestPos; // Only for level 4
};

struct Player {
    Vector2 pos;
    float size;
    float speed;
    std::string facing; // "up", "down", "left", "right"
    
    // Jump
    bool isJumping;
    float jumpTick;
    float zHeight;
    
    // Crawl
    bool isCrawling;
    
    // Combat
    bool isAttacking;
    int attackTick;
    int attackDuration;
    float attackRange;
    int attackCooldown;
    
    float health;
    float maxHealth;
    int lives;
    bool isInvulnerable;
    int invulnerableTick;
    
    int score;
    bool hasKey;
};

struct Enemy {
    std::string id;
    EnemyType type;
    Vector2 pos;
    Vector2 startPos;
    float size;
    float speed;
    float health;
    float maxHealth;
    Color color;
    float patrolRange;
    int patrolDir; // 1 or -1
    char patrolAxis; // 'x' or 'y'
    int shootTick;
    int shootCooldown;
    float headingAngle;
};

struct Obstacle {
    ObstacleType type;
    Rectangle rect;
    Color color;
    bool isMoving;
    float moveRange;
    float moveSpeed;
    char moveAxis; // 'x' or 'y'
    float phaseOffset;
    Vector2 origin;
    bool active;
};

struct PowerUp {
    PowerUpType type;
    Vector2 pos;
    float size;
    float phase;
};

struct Projectile {
    Vector2 pos;
    Vector2 vel;
    float size;
    bool fromEnemy;
    float damage;
    int life;
};

struct WeatherParticle {
    Vector2 pos;
    float size;
    Vector2 vel;
    Color color;
    float alpha;
    int life;
    int maxLife;
};

struct VisualEffect {
    Vector2 pos;
    Color color;
    float size;
    int life;
    int maxLife;
    std::string type; // "explosion", "sparkle", "damage_num", "heal_num"
    std::string text;
};

struct LeaderBoardEntry {
    std::string name;
    int score;
    int maxLevel;
    std::string difficulty;
    std::string date;
};

//----------------------------------------------------------------------------------
// Global Settings States
//----------------------------------------------------------------------------------
float musicVolume = 0.35f;
float sfxVolume = 0.45f;
bool soundEnabled = true;
bool screenShake = true;
Difficulty selectedDifficulty = DIFF_MEDIUM;

float playerMaxHPPreset = 100.0f;
int playerLivesPreset = 3;
float enemyDmgMult = 1.0f;
float scoreMult = 1.5f;

// Sound effects procedural handles
Sound sfxJump;
Sound sfxCrawl;
Sound sfxAttack;
Sound sfxHit;
Sound sfxKey;
Sound sfxPowerup;
Sound sfxEnemyDie;

// Map arrays
std::vector<LevelData> mapsList;

//----------------------------------------------------------------------------------
// Procedural Wave Generation (No external audio asset files needed!)
//----------------------------------------------------------------------------------
Sound GenerateProceduralSound(float startFreq, float endFreq, float duration, char type) {
    int sampleRate = 44100;
    int sampleCount = (int)(sampleRate * duration);
    short *samples = (short *)malloc(sampleCount * sizeof(short));
    
    for (int i = 0; i < sampleCount; i++) {
        float t = (float)i / sampleRate;
        float progress = t / duration;
        float freq = startFreq + (endFreq - startFreq) * progress;
        
        float angle = 2.0f * PI * freq * t;
        float sampleVal = 0.0f;
        
        if (type == 's') { // sine
            sampleVal = sinf(angle);
        } else if (type == 't') { // triangle
            sampleVal = (fabsf(fmodf(angle, 2.0f * PI) - PI) / PI) * 2.0f - 1.0f;
        } else if (type == 'q') { // square
            sampleVal = (sinf(angle) >= 0.0f) ? 0.3f : -0.3f;
        } else { // sawtooth
            sampleVal = (fmodf(angle, 2.0f * PI) / PI) - 1.0f;
        }
        
        // Apply envelope (fade out)
        sampleVal *= (1.0f - progress);
        samples[i] = (short)(32767.0f * sampleVal * 0.40f);
    }
    
    Wave wave = { 0 };
    wave.frameCount = sampleCount;
    wave.sampleRate = sampleRate;
    wave.sampleSize = 16;
    wave.channels = 1;
    wave.data = samples;
    
    Sound sound = LoadSoundFromWave(wave);
    UnloadWave(wave);
    return sound;
}

void InitChiptunes() {
    InitAudioDevice();
    sfxJump = GenerateProceduralSound(160.0f, 650.0f, 0.16f, 't');
    sfxCrawl = GenerateProceduralSound(380.0f, 90.0f, 0.22f, 's');
    sfxAttack = GenerateProceduralSound(580.0f, 120.0f, 0.12f, 'q');
    sfxHit = GenerateProceduralSound(110.0f, 40.0f, 0.18f, 'w');
    sfxKey = GenerateProceduralSound(523.0f, 783.0f, 0.26f, 'q');
    sfxPowerup = GenerateProceduralSound(220.0f, 880.0f, 0.35f, 't');
    sfxEnemyDie = GenerateProceduralSound(240.0f, 60.0f, 0.25f, 'q');
}

void CloseChiptunes() {
    UnloadSound(sfxJump);
    UnloadSound(sfxCrawl);
    UnloadSound(sfxAttack);
    UnloadSound(sfxHit);
    UnloadSound(sfxKey);
    UnloadSound(sfxPowerup);
    UnloadSound(sfxEnemyDie);
    CloseAudioDevice();
}

void PlayGameSFX(Sound sfx) {
    if (soundEnabled) {
        SetSoundVolume(sfx, sfxVolume);
        PlaySound(sfx);
    }
}

//----------------------------------------------------------------------------------
// Level Database Load
//----------------------------------------------------------------------------------
void PopulateLevelConfigs() {
    // LEVEL 1: CAFETERIA & DECKS
    LevelData lvl1;
    lvl1.id = 1;
    lvl1.name = "Sector Alpha: Cafeteria & Paths";
    lvl1.width = 1024;
    lvl1.height = 640;
    
    int tempG1[20][32] = {
        {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
        {1,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,1},
        {1,0,2,2,0,0,0,2,2,0,1,1,1,1,1,1,1,1,1,1,0,2,2,0,0,0,0,2,2,2,0,1},
        {1,0,2,2,0,0,0,2,2,0,1,1,1,1,1,1,1,1,1,1,0,2,2,0,0,0,0,2,2,2,0,1},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
        {1,0,2,2,0,0,0,2,2,0,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,1},
        {1,0,2,2,0,0,0,2,2,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
        {1,1,1,1,1,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
        {1,1,1,1,1,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
        {1,1,1,1,1,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,1,1,1},
        {1,1,1,1,1,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,1,1,1},
        {1,1,1,1,1,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,2,2,0,0,2,2,1,1,1},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,0,2,2,0,0,2,2,1,1,1},
        {1,0,2,0,0,0,0,0,2,0,0,0,0,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,1,1,1},
        {1,0,2,0,0,2,0,0,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1},
        {1,0,0,0,0,2,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
        {1,0,0,0,0,2,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
        {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
        {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
    };
    for(int r=0;r<20;r++) for(int c=0;c<32;c++) lvl1.grid[r][c] = tempG1[r][c];
    lvl1.rooms = {
        {"Cafeteria", 2, 2, 9, 6, Fade(SKYBLUE, 0.12f)},
        {"MedBay", 20, 2, 10, 6, Fade(GREEN, 0.10f)},
        {"Security Room", 2, 13, 12, 5, Fade(RED, 0.08f)},
        {"Storage Room", 17, 11, 13, 7, Fade(ORANGE, 0.10f)}
    };
    lvl1.startPos = { 120, 140 };
    lvl1.keyPos = { 864, 415 };
    lvl1.doorPos = { 928, 130 };
    mapsList.push_back(lvl1);

    // LEVEL 2: ENGINE CORRIDOR
    LevelData lvl2;
    lvl2.id = 2;
    lvl2.name = "Sector Beta: Engine Labs";
    lvl2.width = 1024;
    lvl2.height = 640;
    
    int tempG2[20][32] = {
        {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
        {1,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,1},
        {1,0,2,2,0,0,0,0,2,2,0,0,1,1,1,1,1,1,1,1,0,2,0,0,0,2,2,0,0,0,0,1},
        {1,0,2,2,0,0,0,0,2,2,0,0,1,1,1,1,1,1,1,1,0,2,2,0,0,2,2,0,0,0,0,1},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2,2,0,0,2,2,0,0,0,1},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
        {1,0,2,2,0,0,0,0,2,2,0,0,1,1,1,1,1,1,1,1,0,0,0,2,2,0,0,0,0,0,0,1},
        {1,0,2,2,0,0,0,0,2,2,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
        {1,1,1,1,1,1,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1},
        {1,0,2,2,0,0,0,0,0,2,2,0,0,0,0,0,2,2,0,0,0,0,0,0,0,2,2,0,0,1,1,1},
        {1,0,2,2,0,0,0,0,0,2,2,0,0,0,0,0,2,2,0,0,0,0,0,0,0,2,2,0,0,1,1,1},
        {1,1,1,1,1,1,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,1,1,1,1,1,1},
        {1,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,1},
        {1,0,2,2,0,0,0,2,2,0,1,1,1,1,1,1,1,1,1,1,0,2,2,0,0,0,0,2,2,2,0,1},
        {1,0,2,2,0,0,0,2,2,0,1,1,1,1,1,1,1,1,1,1,0,2,2,0,0,0,0,2,2,2,0,1},
        {1,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,1},
        {1,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,1},
        {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
        {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
    };
    for(int r=0;r<20;r++) for(int c=0;c<32;c++) lvl2.grid[r][c] = tempG2[r][c];
    lvl2.rooms = {
        {"Upper Core", 2, 2, 10, 7, Fade(SKYBLUE, 0.12f)},
        {"Shield Emitters", 20, 2, 10, 7, Fade(BLUE, 0.10f)},
        {"Aux Chamber", 2, 12, 10, 6, Fade(VIOLET, 0.08f)}
    };
    lvl2.startPos = { 120, 140 };
    lvl2.keyPos = { 864, 180 };
    lvl2.doorPos = { 450, 330 };
    mapsList.push_back(lvl2);

    // LEVEL 3: POWER REACTOR SECRETS
    LevelData lvl3;
    lvl3.id = 3;
    lvl3.name = "Sector Gamma: Electrical Grid";
    lvl3.width = 1024;
    lvl3.height = 640;
    
    int tempG3[20][32] = {
        {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,1},
        {1,0,2,2,0,0,0,2,2,0,0,2,2,0,1,1,1,1,1,1,0,2,2,0,0,0,0,2,2,2,0,1},
        {1,0,2,2,0,0,0,2,2,0,0,2,2,0,1,1,1,1,1,1,0,2,2,0,0,0,0,2,2,2,0,1},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
        {1,0,2,2,0,0,0,2,2,0,0,2,2,0,1,1,1,1,1,1,0,2,2,0,0,0,0,2,2,2,0,1},
        {1,1,1,1,1,1,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,1,1,1,1,1,1},
        {1,1,1,1,1,1,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,1,1,1,1,1,1},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
        {1,0,2,2,0,0,0,2,2,0,0,2,2,0,0,0,0,2,2,0,0,2,2,0,0,0,0,2,2,2,0,1},
        {1,0,2,2,0,0,0,2,2,0,0,2,2,0,0,0,0,2,2,0,0,2,2,0,0,0,0,2,2,2,0,1},
        {1,1,1,1,1,1,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,1,1,1,1,1,1},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,1},
        {1,0,2,2,0,0,0,2,2,0,2,2,0,1,1,1,1,1,1,1,0,2,2,0,0,0,0,2,2,2,0,1},
        {1,0,2,2,0,0,0,2,2,0,2,2,0,1,1,1,1,1,1,1,0,2,2,0,0,0,0,2,2,2,0,1},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,1},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,1},
        {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
        {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
    };
    for(int r=0;r<20;r++) for(int c=0;c<32;c++) lvl3.grid[r][c] = tempG3[r][c];
    lvl3.rooms = {
        {"Electrical Hub", 2, 2, 12, 7, Fade(YELLOW, 0.12f)},
        {"O2 Injector", 20, 2, 10, 7, Fade(GREEN, 0.10f)},
        {"Aux Dynamic", 18, 12, 12, 6, Fade(VIOLET, 0.08f)}
    };
    lvl3.startPos = { 120, 140 };
    lvl3.keyPos = { 864, 530 };
    lvl3.doorPos = { 430, 530 };
    mapsList.push_back(lvl3);

    // LEVEL 4: FINAL BOSS REACTOR ARENA
    LevelData lvl4;
    lvl4.id = 4;
    lvl4.name = "Sector Omega: Boss Chamber & Cargo";
    lvl4.width = 1024;
    lvl4.height = 640;
    
    int tempG4[20][32] = {
        {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1},
        {1,0,2,2,0,0,0,0,0,2,2,0,0,0,0,2,2,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1},
        {1,0,2,2,0,0,0,0,0,2,2,0,0,0,0,2,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2,2,0,0,0,2,2,0,0,1},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2,2,0,0,0,2,2,0,0,1},
        {1,0,2,2,0,0,0,0,0,2,2,0,0,0,0,2,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
        {1,0,2,2,0,0,0,0,0,2,2,0,0,0,0,2,2,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1},
        {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,1,1,1,1,1,1,1,1,1,1,1,1},
        {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,1,1,1,1,1,1,1,1,1,1,1,1},
        {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,1,1,1,1,1,1,1,1,1,1,1,1},
        {1,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
        {1,0,2,2,2,2,2,2,0,0,1,1,1,1,1,1,0,2,2,2,2,2,2,2,2,2,2,2,2,0,0,1},
        {1,0,2,2,2,0,0,0,0,0,1,1,1,1,1,1,0,2,2,2,2,2,2,2,2,2,2,2,2,0,0,1},
        {1,0,2,2,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2,2,0,0,0,0,0,0,1},
        {1,0,0,0,0,0,2,2,0,0,1,1,1,1,1,1,0,2,2,2,0,0,0,2,2,0,0,2,2,0,0,1},
        {1,0,0,0,0,0,2,2,0,0,1,1,1,1,1,1,0,2,2,2,0,0,0,2,2,0,0,2,2,0,0,1},
        {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
        {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
    };
    for(int r=0;r<20;r++) for(int c=0;c<32;c++) lvl4.grid[r][c] = tempG4[r][c];
    lvl4.rooms = {
        {"BOSS REACTOR ARENA", 2, 2, 18, 10, Fade(RED, 0.15f)},
        {"ESCAPE CAPSULE BAY", 16, 12, 14, 6, Fade(GOLD, 0.12f)}
    };
    lvl4.startPos = { 120, 530 };
    lvl4.keyPos = { 320, 200 }; // Dropped on BOSS death!
    lvl4.doorPos = { 928, 530 };
    lvl4.chestPos = { 864, 530 };
    mapsList.push_back(lvl4);
}

//----------------------------------------------------------------------------------
// Highscores Save/Load Systems
//----------------------------------------------------------------------------------
std::vector<LeaderBoardEntry> leaderboardList;

void LoadLeaderboard() {
    leaderboardList.clear();
    std::ifstream file("highscores.txt");
    if (file.is_open()) {
        std::string line;
        while (std::getline(file, line)) {
            std::stringstream ss(line);
            std::string name, difficulty, date, temp;
            int score, level;
            
            std::getline(ss, name, ',');
            ss >> score; ss.ignore();
            ss >> level; ss.ignore();
            std::getline(ss, difficulty, ',');
            std::getline(ss, date, ',');
            
            if (!name.empty()) {
                leaderboardList.push_back({name, score, level, difficulty, date});
            }
        }
        file.close();
    } else {
        // Bootstrap defaults
        leaderboardList = {
            {"Cyan_Sus", 12500, 4, "HARD", "2026-06-12"},
            {"RedImpostor", 9100, 4, "MEDIUM", "2026-06-14"},
            {"OrangeCrew", 6400, 3, "HARD", "2026-06-15"},
            {"GreenGardener", 4100, 2, "EASY", "2026-06-11"},
            {"CaptainSpace", 2500, 1, "EASY", "2026-06-15"}
        };
    }
    
    // Sort high to low
    std::sort(leaderboardList.begin(), leaderboardList.end(), [](const LeaderBoardEntry &a, const LeaderBoardEntry &b) {
        return a.score > b.score;
    });
}

void SaveLeaderboard() {
    std::ofstream file("highscores.txt");
    if (file.is_open()) {
        for (const auto &item : leaderboardList) {
            file << item.name << "," << item.score << "," << item.maxLevel << "," << item.difficulty << "," << item.date << "\n";
        }
        file.close();
    }
}

//----------------------------------------------------------------------------------
// Gameplay Logic & Physics Engine
//----------------------------------------------------------------------------------
Player playerState;
std::vector<Enemy> enemiesList;
std::vector<Obstacle> obstaclesList;
std::vector<PowerUp> powerupList;
std::vector<Projectile> projectilesList;
std::vector<WeatherParticle> weatherParticlesList;
std::vector<VisualEffect> effectsList;

int currentLevel = 1;
WeatherType currentLevelWeather = WEATHER_COSMIC_SPARKS;
float shakeIntensity = 0.0f;
Vector2 cameraOffset = { 0 };
char inputtedName[16] = "\0";
int inputtedNameCount = 0;
bool highscoreSaved = false;

// Level 4 Special End Game Quest
bool isChestOpen = false;
bool trophySpawned = false;
bool trophyCollected = false;

void ApplyPresetDifficulty() {
    if (selectedDifficulty == DIFF_EASY) {
        playerMaxHPPreset = 120.0f;
        playerLivesPreset = 4;
        enemyDmgMult = 0.70f;
        scoreMult = 1.0f;
    } else if (selectedDifficulty == DIFF_MEDIUM) {
        playerMaxHPPreset = 100.0f;
        playerLivesPreset = 3;
        enemyDmgMult = 1.00f;
        scoreMult = 1.5f;
    } else {
        playerMaxHPPreset = 80.0f;
        playerLivesPreset = 2;
        enemyDmgMult = 1.40f;
        scoreMult = 2.5f;
    }
}

void PopulateEntities(int levelId) {
    enemiesList.clear();
    obstaclesList.clear();
    powerupList.clear();
    projectilesList.clear();
    effectsList.clear();
    
    // Reset Level 4 chests and trophies
    isChestOpen = false;
    trophySpawned = false;
    trophyCollected = false;
    
    // Grid sizes mapping
    int tileW = 32;
    int tileH = 32;
    
    if (levelId == 1) {
        currentLevelWeather = WEATHER_COSMIC_SPARKS;
        
        // Spawn spikes
        obstaclesList.push_back({OBS_SPIKES, {280.0f, 140.0f, 32.0f, 32.0f}, RED, false, 0.0f, 0.0f, 'x', 0.0f, {280.0f, 140.0f}, true});
        obstaclesList.push_back({OBS_SPIKES, {440.0f, 140.0f, 32.0f, 32.0f}, RED, false, 0.0f, 0.0f, 'x', PI, {440.0f, 140.0f}, true});
        obstaclesList.push_back({OBS_SPIKES, {480.0f, 480.0f, 32.0f, 32.0f}, RED, false, 0.0f, 0.0f, 'x', 0.5f, {480.0f, 480.0f}, true});
        
        // Patrol Enms
        enemiesList.push_back({"e-1", ENEMY_PATROL, {260, 140}, {200, 140}, 18.0f, 1.5f, 30.0f, 30.0f, GOLD, 160.0f, 1, 'x', 0, 0, 0});
        enemiesList.push_back({"e-2", ENEMY_PATROL, {740, 440}, {740, 380}, 18.0f, 1.8f, 30.0f, 30.0f, GOLD, 120.0f, 1, 'y', 0, 0, 0});
        
        // Collectibles
        powerupList.push_back({PW_DIAMOND, {380, 140}, 12.0f, 0.0f});
        powerupList.push_back({PW_DIAMOND, {290, 530}, 12.0f, 0.5f});
        powerupList.push_back({PW_DIAMOND, {800, 150}, 12.0f, 0.2f});
        powerupList.push_back({PW_HEALTH_PACK, {600, 140}, 14.0f, 0.1f});
    }
    else if (levelId == 2) {
        currentLevelWeather = WEATHER_SOLAR_RAIN;
        
        // Laser barrier and steam pipes
        obstaclesList.push_back({OBS_LASER_BEAM, {300.0f, 120.0f, 32.0f, 96.0f}, PINK, false, 0.0f, 0.0f, 'x', 0.0f, {300.0f, 120.0f}, true});
        obstaclesList.push_back({OBS_STEAM_PIPE, {480.0f, 320.0f, 120.0f, 32.0f}, CYAN, false, 0.0f, 0.0f, 'x', 1.0f, {480.0f, 320.0f}, true});
        obstaclesList.push_back({OBS_HANGING_WIRES, {700.0f, 150.0f, 32.0f, 60.0f}, YELLOW, false, 0.0f, 0.0f, 'x', 0.2f, {700.0f, 150.0f}, true});
        
        // Active robotic Chaser
        enemiesList.push_back({"e-3", ENEMY_CHASER, {740, 180}, {740, 180}, 18.0f, 2.2f, 40.0f, 40.0f, MAROON, 0, 1, 'x', 0, 0, 0});
        enemiesList.push_back({"e-4", ENEMY_PATROL, {220, 480}, {200, 480}, 18.0f, 2.0f, 35.0f, 35.0f, GOLD, 200.0f, -1, 'x', 0, 0, 0});
        
        powerupList.push_back({PW_DIAMOND, {800, 220}, 12.0f, 0.0f});
        powerupList.push_back({PW_DIAMOND, {260, 140}, 12.0f, 0.4f});
        powerupList.push_back({PW_ENERGY_SHIELD, {140, 480}, 14.0f, 0.2f});
    }
    else if (levelId == 3) {
        currentLevelWeather = WEATHER_NEBULA_DAMP;
        
        // Moving lasers and Spikes
        obstaclesList.push_back({OBS_LASER_BEAM, {250.0f, 100.0f, 96.0f, 32.0f}, PINK, true, 160.0f, 2.5f, 'y', 0.0f, {250.0f, 100.0f}, true});
        obstaclesList.push_back({OBS_SPIKES, {500.0f, 310.0f, 32.0f, 32.0f}, RED, false, 0.0f, 0.0f, 'x', 0.0f, {500.0f, 310.0f}, true});
        obstaclesList.push_back({OBS_HANGING_WIRES, {620.0f, 300.0f, 48.0f, 50.0f}, YELLOW, false, 0.0f, 0.0f, 'x', 0.0f, {620.0f, 300.0f}, true});
        
        // Stationary shooter sentry
        enemiesList.push_back({"e-5", ENEMY_SHOOTER, {840, 140}, {840, 140}, 22.0f, 0, 60.0f, 60.0f, PURPLE, 0, 1, 'x', 0, 100, PI});
        enemiesList.push_back({"e-6", ENEMY_CHASER, {280, 460}, {280, 460}, 18.0f, 2.5f, 45.0f, 45.0f, MAROON, 0, 1, 'x', 0, 0, 0});
        
        powerupList.push_back({PW_HEALTH_PACK, {700, 530}, 14.0f, 0.0f});
        powerupList.push_back({PW_DIAMOND, {530, 310}, 12.0f, 0.1f});
    }
    else if (levelId == 4) {
        currentLevelWeather = WEATHER_VOID_SNOW;
        
        obstaclesList.push_back({OBS_LASER_BEAM, {220.0f, 280.0f, 32.0f, 160.0f}, PINK, false, 0.0f, 0.0f, 'x', 0.0f, {220.0f, 280.0f}, true});
        obstaclesList.push_back({OBS_SPIKES, {500.0f, 512.0f, 64.0f, 32.0f}, RED, false, 0.0f, 0.0f, 'x', 0.8f, {500.0f, 512.0f}, true});
        
        // Final giant Boss Mech Reactor Core
        enemiesList.push_back({"e-boss", ENEMY_BOSS, {420, 160}, {420, 160}, 36.0f, 2.8f, 280.0f, 280.0f, ORANGE, 180.0f, 1, 'x', 0, 80, 0});
        // Mini assistant Shooter
        enemiesList.push_back({"e-7", ENEMY_SHOOTER, {800, 160}, {800, 160}, 20.0f, 0, 50.0f, 50.0f, PURPLE, 0, 1, 'x', 0, 120, PI});
        
        powerupList.push_back({PW_ENERGY_SHIELD, {220, 530}, 14.0f, 0.0f});
        powerupList.push_back({PW_HEALTH_PACK, {600, 160}, 14.0f, 0.3f});
    }
}

void StartGameSession() {
    ApplyPresetDifficulty();
    currentLevel = 1;
    playerState.maxHealth = playerMaxHPPreset;
    playerState.health = playerMaxHPPreset;
    playerState.lives = playerLivesPreset;
    playerState.score = 0;
    playerState.hasKey = false;
    playerState.isJumping = false;
    playerState.isCrawling = false;
    playerState.zHeight = 0;
    playerState.facing = "down";
    playerState.isInvulnerable = true;
    playerState.invulnerableTick = 60;
    playerState.size = 16;
    playerState.speed = 4.5f;
    
    LevelData &levelData = mapsList[0];
    playerState.pos = levelData.startPos;
    
    highscoreSaved = false;
    inputtedName[0] = '\0';
    inputtedNameCount = 0;
    
    PopulateEntities(1);
}

void ResetPlayerOnDeath() {
    playerState.lives--;
    if (playerState.lives <= 0) {
        return; // game loop handles conversion to GAMEOVER
    }
    
    playerState.health = playerState.maxHealth;
    LevelData &levelData = mapsList[currentLevel - 1];
    playerState.pos = levelData.startPos;
    playerState.isJumping = false;
    playerState.isCrawling = false;
    playerState.zHeight = 0;
    playerState.isInvulnerable = true;
    playerState.invulnerableTick = 90;
    
    effectsList.push_back({playerState.pos, GREEN, 35, 0, 45, "sparkle", "RESPAWN!"});
}

// Check Wall Block intersections against player bounding
bool CheckWallIntersection(Vector2 pCandidate, int grid[20][32], float size) {
    float halfS = size / 2.0f;
    int tileW = 32;
    int tileH = 32;
    
    int corners[4][2] = {
        {(int)((pCandidate.x - halfS) / tileW), (int)((pCandidate.y - halfS) / tileH)},
        {(int)((pCandidate.x + halfS) / tileW), (int)((pCandidate.y - halfS) / tileH)},
        {(int)((pCandidate.x - halfS) / tileW), (int)((pCandidate.y + halfS) / tileH)},
        {(int)((pCandidate.x + halfS) / tileW), (int)((pCandidate.y + halfS) / tileH)}
    };
    
    for (int i = 0; i < 4; i++) {
        int col = corners[i][0];
        int row = corners[i][1];
        
        if (col < 0 || col >= 32 || row < 0 || row >= 20) return true;
        if (grid[row][col] != 0) return true;
    }
    return false;
}

// Dynamic Update Code
void UpdateGameFrame(GameScreen &screen) {
    LevelData &levelData = mapsList[currentLevel - 1];
    Player &p = playerState;
    
    // --- Vector calculations for movement ---
    float dx = 0;
    float dy = 0;
    
    if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) { dy = -1; p.facing = "up"; }
    if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) { dy = 1; p.facing = "down"; }
    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) { dx = -1; p.facing = "left"; }
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) { dx = 1; p.facing = "right"; }
    
    // Action Modifiers jump/crawl
    if (IsKeyPressed(KEY_J) || IsKeyPressed(KEY_K)) {
        if (!p.isJumping && !p.isCrawling) {
            p.isJumping = true;
            p.jumpTick = 0;
            p.zHeight = 0;
            PlayGameSFX(sfxJump);
        }
    }
    
    if (IsKeyDown(KEY_C) || IsKeyDown(KEY_L) || IsKeyDown(KEY_LEFT_SHIFT)) {
        if (!p.isJumping && !p.isCrawling) {
            p.isCrawling = true;
            PlayGameSFX(sfxCrawl);
        }
    } else {
        p.isCrawling = false;
    }
    
    // Attack Action with Energy Saber
    if (IsKeyPressed(KEY_SPACE)) {
        if (p.attackCooldown <= 0) {
            p.isAttacking = true;
            p.attackTick = 0;
            p.attackCooldown = 28;
            PlayGameSFX(sfxAttack);
            
            // Trigger visual sword sweep sparkles
            Vector2 sweepPos = p.pos;
            if (p.facing == "left") sweepPos.x -= p.attackRange / 2.0f;
            else if (p.facing == "right") sweepPos.x += p.attackRange / 2.0f;
            else if (p.facing == "up") sweepPos.y -= p.attackRange / 2.0f;
            else if (p.facing == "down") sweepPos.y += p.attackRange / 2.0f;
            
            effectsList.push_back({sweepPos, PURPLE, 32, 0, 10, "sparkle", ""});
            
            // Check attacks hit directly on robot enemies
            for (auto &enemy : enemiesList) {
                if (enemy.health <= 0) continue;
                
                float dist = Vector2Distance(sweepPos, enemy.pos);
                float reach = p.isCrawling ? p.attackRange * 0.75f : p.attackRange;
                
                if (dist < enemy.size + reach) {
                    float damage = 20.0f;
                    enemy.health -= damage;
                    PlayGameSFX(sfxHit);
                    shakeIntensity = 6.0f;
                    
                    effectsList.push_back({enemy.pos, RED, 14, 0, 30, "damage_num", "-20"});
                    
                    // Knockback push direction
                    float angle = atan2f(enemy.pos.y - p.pos.y, enemy.pos.x - p.pos.x);
                    enemy.pos.x += cosf(angle) * 20.0f;
                    enemy.pos.y += sinf(angle) * 20.0f;
                }
            }
        }
    }
    
    // Speed multipliers per Sector Difficulty
    float activeSpeed = p.isCrawling ? p.speed * 0.55f : p.speed;
    float levelMult = 1.0f + (currentLevel - 1) * 0.12f;
    activeSpeed *= levelMult;
    
    if (dx != 0 && dy != 0) {
        float length = sqrtf(dx*dx + dy*dy);
        dx /= length;
        dy /= length;
    }
    
    // Slideway wall bounding collisions calculations
    Vector2 nextX = { p.pos.x + dx * activeSpeed, p.pos.y };
    Vector2 nextY = { p.pos.x, p.pos.y + dy * activeSpeed };
    
    if (!CheckWallIntersection(nextX, levelData.grid, p.size)) {
        p.pos.x = nextX.x;
    }
    if (!CheckWallIntersection(nextY, levelData.grid, p.size)) {
        p.pos.y = nextY.y;
    }
    
    // Jumping physics parabola simulation
    if (p.isJumping) {
        p.jumpTick += 1.35f;
        float duration = 24.0f;
        float t = p.jumpTick / duration;
        if (t >= 1.0f) {
            p.isJumping = false;
            p.zHeight = 0;
        } else {
            p.zHeight = sinf(t * PI) * 28.0f;
        }
    }
    
    // Combat Cooldown trackers
    if (p.attackCooldown > 0) p.attackCooldown--;
    if (p.isAttacking) {
        p.attackTick++;
        if (p.attackTick >= p.attackDuration) {
            p.isAttacking = false;
        }
    }
    if (p.isInvulnerable) {
        p.invulnerableTick--;
        if (p.invulnerableTick <= 0) p.isInvulnerable = false;
    }
    
    // Obstacles Collision and Jumps validation
    for (auto &obs : obstaclesList) {
        if (obs.type == OBS_LASER_BEAM) {
            float cycle = fmodf((float)GetTime() * 1000.0f + obs.phaseOffset * 220.0f, 2500.0f);
            obs.active = (cycle < 1300.0f);
        }
        if (obs.type == OBS_SPIKES) {
            float cycle = fmodf((float)GetTime() * 1000.0f + obs.phaseOffset * 300.0f, 2000.0f);
            obs.active = (cycle < 1200.0f);
        }
        
        if (!obs.active) continue;
        
        // Handle moving obstacle mechanics
        if (obs.isMoving) {
            obs.phaseOffset += 0.03f * obs.moveSpeed;
            float pulseOffset = sinf(obs.phaseOffset) * obs.moveRange;
            if (obs.moveAxis == 'x') {
                obs.rect.x = obs.origin.x + pulseOffset;
            } else {
                obs.rect.y = obs.origin.y + pulseOffset;
            }
        }
        
        // Simple bounding box intercept check
        Rectangle pRect = { p.pos.x - p.size/2.0f, p.pos.y - p.size/2.0f, p.size, p.size };
        if (CheckCollisionRecs(pRect, obs.rect) && !p.isInvulnerable) {
            bool crash = false;
            if (obs.type == OBS_SPIKES || obs.type == OBS_LASER_BEAM) {
                if (p.zHeight <= 8.0f) crash = true;
            }
            else if (obs.type == OBS_HANGING_WIRES || obs.type == OBS_STEAM_PIPE) {
                if (!p.isCrawling || p.zHeight > 0) crash = true;
            }
            
            if (crash) {
                p.health = 0;
                shakeIntensity = 15.0f;
                PlayGameSFX(sfxHit);
                ResetPlayerOnDeath();
                if (p.lives <= 0) {
                    screen = SCREEN_GAMEOVER;
                }
                return;
            }
        }
    }
    
    // Robotic Entities Tick AI
    for (size_t i = 0; i < enemiesList.size(); i++) {
        Enemy &enemy = enemiesList[i];
        if (enemy.health <= 0) continue;
        
        if (enemy.type == ENEMY_PATROL) {
            if (enemy.patrolAxis == 'x') {
                enemy.pos.x += enemy.speed * enemy.patrolDir;
                if (fabsf(enemy.pos.x - enemy.startPos.x) >= enemy.patrolRange) {
                    enemy.patrolDir *= -1;
                }
            } else {
                enemy.pos.y += enemy.speed * enemy.patrolDir;
                if (fabsf(enemy.pos.y - enemy.startPos.y) >= enemy.patrolRange) {
                    enemy.patrolDir *= -1;
                }
            }
        }
        else if (enemy.type == ENEMY_CHASER) {
            float dist = Vector2Distance(p.pos, enemy.pos);
            if (dist < 220.0f) {
                float angle = atan2f(p.pos.y - enemy.pos.y, p.pos.x - enemy.pos.x);
                enemy.pos.x += cosf(angle) * enemy.speed;
                enemy.pos.y += sinf(angle) * enemy.speed;
                enemy.headingAngle = angle;
            }
        }
        else if (enemy.type == ENEMY_SHOOTER) {
            enemy.shootTick++;
            float dist = Vector2Distance(p.pos, enemy.pos);
            if (dist < 260.0f) {
                enemy.headingAngle = atan2f(p.pos.y - enemy.pos.y, p.pos.x - enemy.pos.x);
                if (enemy.shootTick >= enemy.shootCooldown) {
                    enemy.shootTick = 0;
                    // Shoot projectile
                    projectilesList.push_back({
                        enemy.pos,
                        { cosf(enemy.headingAngle) * 4.5f, sinf(enemy.headingAngle) * 4.5f },
                        5.0f, true, 15.0f, 110
                    });
                }
            }
        }
        else if (enemy.type == ENEMY_BOSS) {
            enemy.shootTick++;
            // Random floating arena pathing
            float driftTime = (float)GetTime() / 1.50f;
            enemy.pos.x = enemy.startPos.x + sinf(driftTime) * 120.0f;
            enemy.pos.y = enemy.startPos.y + cosf(driftTime * 0.5f) * 40.0f;
            
            if (enemy.shootTick >= enemy.shootCooldown) {
                enemy.shootTick = 0;
                float baseAngle = atan2f(p.pos.y - enemy.pos.y, p.pos.x - enemy.pos.x);
                
                // Spiral fan out 3 bullets
                for (int d = -1; d <= 1; d++) {
                    float shootAngle = baseAngle + (d * 0.22f);
                    projectilesList.push_back({
                        enemy.pos,
                        { cosf(shootAngle) * 4.2f, sinf(shootAngle) * 4.2f },
                        7.0f, true, 22.0f, 140
                    });
                }
            }
        }
        
        // Touch damage impact directly
        float pDist = Vector2Distance(enemy.pos, p.pos);
        if (pDist < enemy.size + p.size/2.0f && !p.isInvulnerable) {
            float baseDmg = (enemy.type == ENEMY_BOSS) ? 25.0f : 15.0f;
            int actualDmg = (int)(baseDmg * enemyDmgMult);
            
            p.health = std::max(0.0f, p.health - actualDmg);
            p.isInvulnerable = true;
            p.invulnerableTick = 40;
            shakeIntensity = 10.0f;
            PlayGameSFX(sfxHit);
            
            effectsList.push_back({p.pos, RED, 14, 0, 30, "damage_num", "-" + std::to_string(actualDmg)});
            
            if (p.health <= 0) {
                ResetPlayerOnDeath();
                if (p.lives <= 0) {
                    screen = SCREEN_GAMEOVER;
                }
                return;
            }
        }
    }
    
    // Retain living enemies, award score on death
    std::vector<Enemy> livingEnemies;
    for (auto &enemy : enemiesList) {
        if (enemy.health <= 0) {
            int bonus = (enemy.type == ENEMY_BOSS) ? 2500 : 300;
            p.score += (int)(bonus * scoreMult);
            PlayGameSFX(sfxEnemyDie);
            
            if (enemy.type == ENEMY_BOSS) {
                // Drop the main hidden big key where boss dies
                levelData.keyPos = enemy.pos;
                effectsList.push_back({enemy.pos, GOLD, 45, 0, 60, "explosion", "KEY DROPPED!"});
            } else {
                effectsList.push_back({enemy.pos, ORANGE, 24, 0, 20, "explosion", ""});
            }
        } else {
            livingEnemies.push_back(enemy);
        }
    }
    enemiesList = livingEnemies;
    
    // Projectiles system ticks
    std::vector<Projectile> activeProjectiles;
    for (auto &proj : projectilesList) {
        proj.pos.x += proj.vel.x;
        proj.pos.y += proj.vel.y;
        proj.life--;
        
        bool hitPlayer = false;
        if (proj.fromEnemy && !p.isInvulnerable) {
            float pDist = Vector2Distance(proj.pos, p.pos);
            if (pDist < proj.size + p.size/2.0f) {
                hitPlayer = true;
                int actualDmg = (int)(proj.damage * enemyDmgMult);
                p.health = std::max(0.0f, p.health - actualDmg);
                p.isInvulnerable = true;
                p.invulnerableTick = 30;
                shakeIntensity = 8.0f;
                PlayGameSFX(sfxHit);
                
                effectsList.push_back({p.pos, RED, 13, 0, 25, "damage_num", "-" + std::to_string(actualDmg)});
                
                if (p.health <= 0) {
                    ResetPlayerOnDeath();
                    if (p.lives <= 0) {
                        screen = SCREEN_GAMEOVER;
                        return;
                    }
                }
            }
        }
        
        if (proj.life > 0 && !hitPlayer) {
            activeProjectiles.push_back(proj);
        }
    }
    projectilesList = activeProjectiles;
    
    // Collectibles collection
    std::vector<PowerUp> activePowerups;
    for (auto &pw : powerupList) {
        float pDist = Vector2Distance(pw.pos, p.pos);
        if (pDist < pw.size + p.size/2.0f) {
            if (pw.type == PW_HEALTH_PACK) {
                float healAmount = p.maxHealth * 0.40f;
                p.health = std::min(p.maxHealth, p.health + healAmount);
                PlayGameSFX(sfxPowerup);
                effectsList.push_back({pw.pos, GREEN, 14, 0, 30, "heal_num", "+" + std::to_string((int)healAmount) + " HP"});
            }
            else if (pw.type == PW_DIAMOND) {
                int pts = (int)(500 * scoreMult);
                p.score += pts;
                PlayGameSFX(sfxKey);
                effectsList.push_back({pw.pos, YELLOW, 20, 0, 20, "sparkle", "+500"});
            }
            else if (pw.type == PW_ENERGY_SHIELD) {
                p.isInvulnerable = true;
                p.invulnerableTick = 120; // 2 seconds
                p.score += (int)(200 * scoreMult);
                PlayGameSFX(sfxPowerup);
                effectsList.push_back({pw.pos, SKYBLUE, 13, 0, 30, "heal_num", "SHIELD ENERGIZE"});
            }
        } else {
            activePowerups.push_back(pw);
        }
    }
    powerupList = activePowerups;
    
    // Key pickup checking
    bool bossAlive = false;
    for (const auto &enemy : enemiesList) {
        if (enemy.type == ENEMY_BOSS) bossAlive = true;
    }
    
    float keyDist = Vector2Distance(p.pos, levelData.keyPos);
    if (keyDist < p.size + 16.0f && !p.hasKey && (!bossAlive || currentLevel != 4)) {
        p.hasKey = true;
        PlayGameSFX(sfxKey);
        effectsList.push_back({levelData.keyPos, GOLD, 35, 0, 40, "sparkle", "ACCESS DECRYPTED!"});
        p.score += (int)(1000 * scoreMult);
    }
    
    // Door/bulkway exit checks
    float doorDist = Vector2Distance(p.pos, levelData.doorPos);
    if (p.hasKey) {
        if (currentLevel == 4) {
            // If they approach the door with the final key: open the chest/cargo box!
            if (doorDist < p.size + 42.0f) {
                if (!isChestOpen) {
                    isChestOpen = true;
                    trophySpawned = true;
                    PlayGameSFX(sfxPowerup);

                    // Add visual cues
                    effectsList.push_back({levelData.doorPos, BLUE, 20, 0, 60, "heal_num", "GATE SYSTEM ALIGNED!"});
                    effectsList.push_back({levelData.chestPos, SKYBLUE, 25, 0, 80, "heal_num", "TROPHY RELEASED AT VAULT!"});
                }
            }

            // Check if player goes to chest to claim the trophy
            if (trophySpawned && !trophyCollected) {
                float chestDist = Vector2Distance(p.pos, levelData.chestPos);
                if (chestDist < p.size + 30.0f) {
                    trophyCollected = true;
                    PlayGameSFX(sfxPowerup);

                    // Award high bonus score
                    p.score += (int)(5000 * scoreMult);

                    effectsList.push_back({p.pos, SKYBLUE, 30, 0, 60, "heal_num", "+5000 STAR TROPHY CLAIMED!"});

                    // Trigger Victory SCREEN
                    screen = SCREEN_VICTORY;
                }
            }
        } else {
            if (doorDist < p.size + 24.0f) {
                currentLevel++;
                PlayGameSFX(sfxPowerup);
                p.hasKey = false;
                p.pos = mapsList[currentLevel - 1].startPos;
                p.isJumping = false;
                p.isCrawling = false;
                p.zHeight = 0;
                p.isInvulnerable = true;
                p.invulnerableTick = 60;
                PopulateEntities(currentLevel);
            }
        }
    }
    
    // Particle ticks
    for (auto &part : weatherParticlesList) {
        part.pos.x += part.vel.x;
        part.pos.y += part.vel.y;
        part.life++;
        if (part.pos.y > levelData.height) {
            part.pos.y = -10;
            part.pos.x = (float)(rand() % levelData.width);
        }
    }
    
    // Visual Effects updates & rise
    std::vector<VisualEffect> activeEffects;
    for (auto &eff : effectsList) {
        eff.life++;
        if (eff.type == "damage_num" || eff.type == "heal_num") {
            eff.pos.y -= 0.6f;
        }
        if (eff.life < eff.maxLife) {
            activeEffects.push_back(eff);
        }
    }
    effectsList = activeEffects;
    
    // Camera shake decay
    if (shakeIntensity > 0.0f) {
        shakeIntensity *= 0.88f;
        if (shakeIntensity < 0.2f) shakeIntensity = 0.0f;
    }
    
    // Set smooth camera coordinates
    float targetCamX = p.pos.x - 1024 / 2.0f;
    float targetCamY = p.pos.y - 680 / 2.0f;
    
    cameraOffset.x += (targetCamX - cameraOffset.x) * 0.10f;
    cameraOffset.y += (targetCamY - cameraOffset.y) * 0.10f;
    
    // Clamp inside boundaries
    cameraOffset.x = std::max(0.0f, std::min((float)levelData.width - 1024, cameraOffset.x));
    cameraOffset.y = std::max(0.0f, std::min((float)levelData.height - 680, cameraOffset.y));
}

//----------------------------------------------------------------------------------
// Weather & Particle Spawn Mechanics
//----------------------------------------------------------------------------------
void SpawnWeatherParticles(int mapWidth) {
    if (currentLevelWeather == WEATHER_CLEAR) {
        weatherParticlesList.clear();
        return;
    }
    
    int targetCount = 50;
    if ((int)weatherParticlesList.size() < targetCount) {
        WeatherParticle part;
        part.pos = { (float)(rand() % mapWidth), (float)(-10 - (rand() % 40)) };
        part.life = 0;
        part.maxLife = 200;
        part.alpha = 1.0f;
        
        if (currentLevelWeather == WEATHER_COSMIC_SPARKS) {
            part.vel = { ((rand() % 100) / 100.0f - 0.3f) * 2.0f, ((rand() % 100) / 100.0f - 0.5f) * 1.2f };
            part.color = ORANGE;
            part.size = (float)(rand() % 3) + 1.5f;
        }
        else if (currentLevelWeather == WEATHER_SOLAR_RAIN) {
            part.vel = { -1.5f, 6.5f };
            part.color = GREEN;
            part.size = 1.5f;
        }
        else if (currentLevelWeather == WEATHER_NEBULA_DAMP) {
            part.vel = { -0.5f, ((rand() % 100) / 100.0f - 0.5f) * 0.4f };
            part.color = Fade(PINK, 0.15f);
            part.size = (float)(rand() % 40) + 15.0f; // thick clouds
        }
        else if (currentLevelWeather == WEATHER_VOID_SNOW) {
            part.vel = { -0.8f, 1.8f };
            part.color = LIGHTGRAY;
            part.size = (float)(rand() % 3) + 1.0f;
        }
        
        weatherParticlesList.push_back(part);
    }
}

//----------------------------------------------------------------------------------
// Main Entry Point
//----------------------------------------------------------------------------------
int main() {
    // Enable multi-sampling anti-aliasing (MSAA)
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(1024, 680, "Space Diamond Quest: Raylib C++ Edition");
    SetTargetFPS(60);
    
    InitChiptunes();
    PopulateLevelConfigs();
    LoadLeaderboard();
    
    GameScreen currentScreen = SCREEN_MENU;
    
    // Menu background elements
    std::vector<Vector2> backgroundStars;
    for (int i = 0; i < 80; i++) {
        backgroundStars.push_back({ (float)(rand() % 1024), (float)(rand() % 680) });
    }
    
    // Main frame loop
    while (!WindowShouldClose()) {
        
        // --- Game Input & Updates router ---
        switch (currentScreen) {
            case SCREEN_MENU: {
                if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_P)) {
                    StartGameSession();
                    currentScreen = SCREEN_GAME;
                }
                break;
            }
            case SCREEN_GAME: {
                // Pause checking
                if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_P)) {
                    currentScreen = SCREEN_PAUSED;
                    PlayGameSFX(sfxCrawl);
                } else {
                    UpdateGameFrame(currentScreen);
                    SpawnWeatherParticles(mapsList[currentLevel - 1].width);
                }
                break;
            }
            case SCREEN_PAUSED: {
                if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_P) || IsKeyPressed(KEY_ENTER)) {
                    currentScreen = SCREEN_GAME;
                    PlayGameSFX(sfxJump);
                }
                break;
            }
            case SCREEN_GAMEOVER:
            case SCREEN_VICTORY: {
                // Read typing entries for leaderboard records
                if (!highscoreSaved) {
                    int charCode = GetCharPressed();
                    while (charCode > 0) {
                        if ((charCode >= 32) && (charCode <= 125) && (inputtedNameCount < 14)) {
                            inputtedName[inputtedNameCount] = (char)charCode;
                            inputtedName[inputtedNameCount+1] = '\0';
                            inputtedNameCount++;
                        }
                        charCode = GetCharPressed();
                    }
                    
                    if (IsKeyPressed(KEY_BACKSPACE)) {
                        inputtedNameCount--;
                        if (inputtedNameCount < 0) inputtedNameCount = 0;
                        inputtedName[inputtedNameCount] = '\0';
                    }
                    
                    if (IsKeyPressed(KEY_ENTER) && inputtedNameCount > 0) {
                        std::string dStr = "MEDIUM";
                        if (selectedDifficulty == DIFF_EASY) dStr = "EASY";
                        else if (selectedDifficulty == DIFF_HARD) dStr = "HARD";
                        
                        leaderboardList.push_back({
                            std::string(inputtedName),
                            playerState.score,
                            currentLevel,
                            dStr,
                            "2026-06-15"
                        });
                        
                        std::sort(leaderboardList.begin(), leaderboardList.end(), [](const LeaderBoardEntry &a, const LeaderBoardEntry &b) {
                            return a.score > b.score;
                        });
                        
                        if (leaderboardList.size() > 20) {
                            leaderboardList.resize(20);
                        }
                        
                        SaveLeaderboard();
                        highscoreSaved = true;
                        PlayGameSFX(sfxKey);
                    }
                }
                
                if (IsKeyPressed(KEY_R)) {
                    StartGameSession();
                    currentScreen = SCREEN_GAME;
                }
                break;
            }
            default:
                break;
        }
        
        // --- Graphics Drawing System ---
        BeginDrawing();
        ClearBackground({ 11, 19, 41, 255 }); // deep cosmic backdrop
        
        // Render Floating Menu Starfield
        if (currentScreen != SCREEN_GAME && currentScreen != SCREEN_PAUSED) {
            for (size_t i = 0; i < backgroundStars.size(); i++) {
                DrawCircleV(backgroundStars[i], i % 2 == 0 ? 1.5f : 1.0f, Fade(WHITE, 0.40f));
            }
        }
        
        // Screen Layout routers
        switch (currentScreen) {
            case SCREEN_MENU: {
                // UI Logo Header Text
                DrawText("SPACE DIAMOND", 1024/2 - MeasureText("SPACE DIAMOND", 40)/2, 110, 40, YELLOW);
                DrawText("QUEST CORRIDORS", 1024/2 - MeasureText("QUEST CORRIDORS", 18)/2, 160, 18, CYAN);
                
                // Draw Interactive Option Buttons
                int btnX = 1024/2 - 150;
                
                // Button 1: Play
                Rectangle rPlay = { (float)btnX, 230, 300, 50 };
                bool hPlay = CheckCollisionPointRec(GetMousePosition(), rPlay);
                DrawRectangleRec(rPlay, hPlay ? PURPLE : VIOLET);
                DrawRectangleLinesEx(rPlay, 1.5f, WHITE);
                DrawText("DEPLOY TO STARSHIP", btnX + 150 - MeasureText("DEPLOY TO STARSHIP", 16)/2, 245, 16, WHITE);
                if (hPlay && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                    StartGameSession();
                    currentScreen = SCREEN_GAME;
                    PlayGameSFX(sfxPowerup);
                }
                
                // Button 2: Settings
                Rectangle rSet = { (float)btnX, 300, 300, 46 };
                bool hSet = CheckCollisionPointRec(GetMousePosition(), rSet);
                DrawRectangleRec(rSet, hSet ? GRAY : DARKGRAY);
                DrawText("SETTINGS PANEL", btnX + 150 - MeasureText("SETTINGS PANEL", 14)/2, 315, 14, WHITE);
                if (hSet && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                    currentScreen = SCREEN_SETTINGS;
                    PlayGameSFX(sfxKey);
                }
                
                // Button 3: Manual Handbook
                Rectangle rMan = { (float)btnX, 365, 300, 46 };
                bool hMan = CheckCollisionPointRec(GetMousePosition(), rMan);
                DrawRectangleRec(rMan, hMan ? GRAY : DARKGRAY);
                DrawText("EXPEDITION MANUAL", btnX + 150 - MeasureText("EXPEDITION MANUAL", 14)/2, 380, 14, WHITE);
                if (hMan && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                    currentScreen = SCREEN_MANUAL;
                    PlayGameSFX(sfxKey);
                }
                
                // Button 4: Highscores Leaderboard
                Rectangle rLdb = { (float)btnX, 430, 300, 46 };
                bool hLdb = CheckCollisionPointRec(GetMousePosition(), rLdb);
                DrawRectangleRec(rLdb, hLdb ? GRAY : DARKGRAY);
                DrawText("HIGH SCORE WALL", btnX + 150 - MeasureText("HIGH SCORE WALL", 14)/2, 445, 14, GOLD);
                if (hLdb && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                    LoadLeaderboard();
                    currentScreen = SCREEN_LEADERBOARD;
                    PlayGameSFX(sfxKey);
                }
                
                // Button 5: Exit system
                Rectangle rExit = { (float)btnX, 495, 300, 46 };
                bool hExit = CheckCollisionPointRec(GetMousePosition(), rExit);
                DrawRectangleRec(rExit, hExit ? RED : MAROON);
                DrawText("TURN OFF SYSTEM", btnX + 150 - MeasureText("TURN OFF SYSTEM", 14)/2, 510, 14, WHITE);
                if (hExit && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                    CloseChiptunes();
                    CloseWindow();
                    return 0;
                }
                
                DrawText("use W, A, S, D to walk once deployed, J to leap ground hazard corridors", 1024/2 - MeasureText("use W, A, S, D to walk once deployed, J to leap ground hazard corridors", 12)/2, 580, 12, GRAY);
                break;
            }
            
            case SCREEN_SETTINGS: {
                DrawText("SETTINGS panel", 100, 80, 24, YELLOW);
                
                // Sound Toggle checkbox
                DrawText("SOUND EFFECTS: ", 100, 150, 16, WHITE);
                Rectangle rSoundBox = { 300, 146, 26, 26 };
                DrawRectangleLinesEx(rSoundBox, 2, WHITE);
                if (soundEnabled) {
                    DrawRectangle(304, 150, 18, 18, GREEN);
                }
                if (CheckCollisionPointRec(GetMousePosition(), rSoundBox) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                    soundEnabled = !soundEnabled;
                    PlayGameSFX(sfxJump);
                }
                
                // Screen shake toggle
                DrawText("SCREEN SHAKE: ", 100, 210, 16, WHITE);
                Rectangle rShakeBox = { 300, 206, 26, 26 };
                DrawRectangleLinesEx(rShakeBox, 2, WHITE);
                if (screenShake) {
                    DrawRectangle(304, 210, 18, 18, GREEN);
                }
                if (CheckCollisionPointRec(GetMousePosition(), rShakeBox) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                    screenShake = !screenShake;
                    PlayGameSFX(sfxJump);
                }
                
                // Volume Adjust sliders
                DrawText("MUSIC VOLUME: ", 100, 270, 16, WHITE);
                DrawRectangle(300, 276, 200, 6, GRAY);
                DrawCircle(300 + (int)(musicVolume * 200), 279, 10, VIOLET);
                if (IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
                    Vector2 m = GetMousePosition();
                    if (m.x >= 300 && m.x <= 500 && m.y >= 265 && m.y <= 293) {
                        musicVolume = (m.x - 300) / 200.0f;
                    }
                }
                
                DrawText("SFX VOLUME: ", 100, 330, 16, WHITE);
                DrawRectangle(300, 336, 200, 6, GRAY);
                DrawCircle(300 + (int)(sfxVolume * 200), 339, 10, SKYBLUE);
                if (IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
                    Vector2 m = GetMousePosition();
                    if (m.x >= 300 && m.x <= 500 && m.y >= 325 && m.y <= 350) {
                        sfxVolume = (m.x - 300) / 200.0f;
                    }
                }
                
                // Difficulty Selector buttons
                DrawText("DIFFICULTY PRESET:", 100, 410, 16, WHITE);
                
                std::string choices[3] = { "EASY", "MEDIUM", "HARD" };
                for (int i = 0; i < 3; i++) {
                    Rectangle rPreset = { (float)(300 + i * 110), 402, 100, 36 };
                    bool isSel = (int)selectedDifficulty == i;
                    DrawRectangleRec(rPreset, isSel ? ORANGE : DARKGRAY);
                    DrawRectangleLinesEx(rPreset, 1, WHITE);
                    DrawText(choices[i].c_str(), (int)rPreset.x + 50 - MeasureText(choices[i].c_str(), 12)/2, 414, 12, isSel ? BLACK : WHITE);
                    
                    if (CheckCollisionPointRec(GetMousePosition(), rPreset) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                        selectedDifficulty = (Difficulty)i;
                        PlayGameSFX(sfxKey);
                    }
                }
                
                // Back button
                Rectangle rBack = { 100, 520, 160, 44 };
                bool hBack = CheckCollisionPointRec(GetMousePosition(), rBack);
                DrawRectangleRec(rBack, hBack ? DARKGRAY : GRAY);
                DrawText("SAVE & EXIT", 125, 532, 14, WHITE);
                if (hBack && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                    ApplyPresetDifficulty();
                    currentScreen = SCREEN_MENU;
                    PlayGameSFX(sfxKey);
                }
                
                break;
            }
            
            case SCREEN_MANUAL: {
                DrawText("EXPLORER'S HANDBOOK", 60, 60, 26, YELLOW);
                
                // Handbook instructions list text
                DrawText("1. NAVIGATIONAL MISSION", 60, 110, 15, CYAN);
                DrawText("Recover hidden Bulkway Access Keys across 4 infected spaceship corridors.", 60, 134, 13, LIGHTGRAY);
                DrawText("Bypass defensive security robots and open the final level 4 secure cargo safe box to escape!", 60, 156, 13, LIGHTGRAY);
                
                DrawText("2. JUMPING/CRAWLING MECHANICS (Rigged Trails!)", 60, 200, 15, CYAN);
                DrawText("- Ground Spikes & Pink Laser beams: Avoid directly or JUMP (J key) over.", 60, 224, 13, RED);
                DrawText("- Overhanging Steam pipes & Hanging wires: Safe only while CRAWLING (C key) under.", 60, 246, 13, ORANGE);
                
                DrawText("3. DEFENSIVE SYSTEMS & SABER CLASH", 60, 290, 15, CYAN);
                DrawText("Equipped with a thermal space sabre. Click SPACE BAR to sweep and damage nearby hostiles.", 60, 314, 13, LIGHTGRAY);
                DrawText("Slay the giant Sector 4 Reactor Overlord Boss to obtain the master key!", 60, 336, 13, LIGHTGRAY);
                
                DrawText("4. RECOVERY POWER-UPS", 60, 380, 15, CYAN);
                DrawText("- Health Pack (Green Cross): Replenishes 40% total life points when collected.", 60, 404, 13, GREEN);
                DrawText("- Star Diamond (Gold Gem): Increases high scores in leaderboards.", 60, 426, 13, GOLD);
                DrawText("- Protective Shield: Provides standard safe invulnerable status buffers.", 60, 448, 13, SKYBLUE);
                
                Rectangle rBack = { 60, 500, 160, 44 };
                bool hBack = CheckCollisionPointRec(GetMousePosition(), rBack);
                DrawRectangleRec(rBack, hBack ? DARKGRAY : GRAY);
                DrawText("BACK TO MENU", 85, 513, 14, WHITE);
                if (hBack && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                    currentScreen = SCREEN_MENU;
                    PlayGameSFX(sfxKey);
                }
                break;
            }
            
            case SCREEN_LEADERBOARD: {
                DrawText("HIGH SCORE WALL", 100, 60, 26, YELLOW);
                
                // Lists leading record logs
                DrawText("Rank", 100, 120, 13, CYAN);
                DrawText("Astronaut Designation", 180, 120, 13, CYAN);
                DrawText("Sector Max", 430, 120, 13, CYAN);
                DrawText("Difficulty Preset", 580, 120, 13, CYAN);
                DrawText("Final Score", 760, 120, 13, CYAN);
                
                DrawLine(100, 140, 920, 140, GRAY);
                
                int displayLimit = std::min((int)leaderboardList.size(), 8);
                for (int i = 0; i < displayLimit; i++) {
                    const auto &item = leaderboardList[i];
                    int drawY = 160 + i * 35;
                    
                    std::string rankStr = "#" + std::to_string(i + 1);
                    Color rankCol = (i == 0) ? YELLOW : (i == 1 ? LIGHTGRAY : (i == 2 ? ORANGE : WHITE));
                    
                    DrawText(rankStr.c_str(), 100, drawY, 13, rankCol);
                    DrawText(item.name.c_str(), 180, drawY, 13, WHITE);
                    
                    std::string lvlStr = "Sector " + std::to_string(item.maxLevel);
                    DrawText(lvlStr.c_str(), 430, drawY, 13, LIGHTGRAY);
                    DrawText(item.difficulty.c_str(), 580, drawY, 13, PURPLE);
                    
                    std::string scoreStr = std::to_string(item.score);
                    DrawText(scoreStr.c_str(), 760, drawY, 13, YELLOW);
                }
                
                Rectangle rBack = { 100, 520, 160, 44 };
                bool hBack = CheckCollisionPointRec(GetMousePosition(), rBack);
                DrawRectangleRec(rBack, hBack ? DARKGRAY : GRAY);
                DrawText("BACK TO TABLE", 125, 532, 14, WHITE);
                if (hBack && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                    currentScreen = SCREEN_MENU;
                    PlayGameSFX(sfxKey);
                }
                
                break;
            }
            
            case SCREEN_GAME: {
                LevelData &currentLvlData = mapsList[currentLevel - 1];
                int tileW = 32;
                int tileH = 32;
                
                // Apply Shake effect matrices
                float rShakeX = 0;
                float rShakeY = 0;
                if (screenShake && shakeIntensity > 0) {
                    rShakeX = ((rand() % 100) / 100.0f - 0.5f) * shakeIntensity;
                    rShakeY = ((rand() % 100) / 100.0f - 0.5f) * shakeIntensity;
                }
                
                // Viewport Camera projection start
                // Draw Level Map Blocks
                int startCol = std::max(0, (int)(cameraOffset.x / tileW));
                int endCol = std::min(32, (int)((cameraOffset.x + 1024) / tileW) + 1);
                int startRow = std::max(0, (int)(cameraOffset.y / tileH));
                int endRow = std::min(20, (int)((cameraOffset.y + 680) / tileH) + 1);
                
                for (int r = startRow; r < endRow; r++) {
                    for (int c = startCol; c < endCol; c++) {
                        int v = currentLvlData.grid[r][c];
                        float tx = c * tileW - cameraOffset.x + rShakeX;
                        float ty = r * tileH - cameraOffset.y + rShakeY;
                        
                        if (v == 0) {
                            // Floor plating
                            DrawRectangle(tx, ty, tileW, tileH, { 30, 41, 59, 255 });
                            DrawRectangleLines(tx, ty, tileW, tileH, { 17, 24, 39, 255 });
                        } 
                        else if (v == 1) {
                            // Metal Outer Wall block
                            DrawRectangle(tx, ty, tileW, tileH, { 59, 79, 110, 255 });
                            DrawRectangle(tx, ty, tileW, 3, { 74, 98, 136, 255 });
                            DrawRectangle(tx, ty + tileH - 3, tileW, 3, { 34, 49, 71, 255 });
                        }
                        else if (v == 2) {
                            // Server machine grid
                            DrawRectangle(tx, ty, tileW, tileH, { 17, 24, 39, 255 });
                            DrawRectangleLines(tx + 2, ty + 2, tileW - 4, tileH - 4, GRAY);
                            bool blink = fmodf((float)GetTime() * 1000.0f + (r * 150) + (c * 200), 800.0f) > 400.0f;
                            DrawCircle(tx + 10, ty + 10, 2, blink ? RED : GREEN);
                        }
                    }
                }
                
                // Room headers label text overlays
                for (const auto &rm : currentLvlData.rooms) {
                    float rx = (rm.x + rm.w / 2.0f) * tileW - cameraOffset.x + rShakeX;
                    float ry = (rm.y + rm.h / 2.0f) * tileH - cameraOffset.y + rShakeY;
                    DrawRectangle(rx - 60, ry - 10, 120, 20, Fade(BLACK, 0.45f));
                    DrawText(rm.name.c_str(), rx - MeasureText(rm.name.c_str(), 9)/2, ry - 4, 9, GRAY);
                }
                
                // Draw level Bulkway Door
                float drX = currentLvlData.doorPos.x - cameraOffset.x + rShakeX;
                float drY = currentLvlData.doorPos.y - cameraOffset.y + rShakeY;
                DrawRectangle(drX - 16, drY - 24, 32, 48, playerState.hasKey ? DARKGREEN : MAROON);
                DrawRectangleLinesEx({drX - 16, drY - 24, 32, 48}, 2, WHITE);
                DrawText(playerState.hasKey ? "OPEN" : "LOCK", drX - MeasureText(playerState.hasKey ? "OPEN" : "LOCK", 8)/2, drY + 28, 8, WHITE);
                
                // Escape Capsule Box
                if (currentLevel == 4) {
                    float chX = currentLvlData.chestPos.x - cameraOffset.x + rShakeX;
                    float chY = currentLvlData.chestPos.y - cameraOffset.y + rShakeY;
                    
                    if (isChestOpen) {
                        // Draw bottom box part of open chest
                        DrawRectangle(chX - 16, chY, 32, 12, GOLD);
                        DrawRectangleLinesEx({chX - 16, chY, 32, 12}, 1.5f, ORANGE);
                        
                        // Internal blue glowing core
                        DrawRectangle(chX - 12, chY - 4, 24, 6, BLUE);
                        
                        // Lid open/tipped back
                        DrawRectangle(chX - 16, chY - 12, 32, 8, ORANGE);
                        DrawRectangleLinesEx({chX - 16, chY - 12, 32, 8}, 1.5f, GOLD);
                    } else {
                        // Closed chest (original layout)
                        DrawRectangle(chX - 16, chY - 12, 32, 24, GOLD);
                        DrawRectangleLinesEx({chX - 16, chY - 12, 32, 24}, 1.5f, ORANGE);
                        DrawRectangle(chX - 4, chY, 8, 8, RED);
                    }

                    // Render beautiful blue trophy cup floating above chest!
                    if (trophySpawned && !trophyCollected) {
                        float tBounce = sinf((float)GetTime() * 4.0f) * 6.0f;
                        float ty = chY - 18 + tBounce;
                        
                        // Bowl top shape
                        DrawRectangleRec({chX - 10, ty - 12, 20, 10}, SKYBLUE);
                        DrawRectangleLinesEx({chX - 10, ty - 12, 20, 10}, 1.0f, BLUE);
                        
                        // Stem
                        DrawRectangle(chX - 2, ty - 2, 4, 8, BLUE);
                        
                        // Base
                        DrawRectangle(chX - 8, ty + 6, 16, 4, SKYBLUE);
                        DrawRectangleLinesEx({chX - 8, ty + 6, 16, 4}, 1.0f, BLUE);
                    }
                }
                
                // Draw access Key
                bool bAlive = false;
                for (const auto &enemy : enemiesList) {
                    if (enemy.type == ENEMY_BOSS) bAlive = true;
                }
                if (!playerState.hasKey && (!bAlive || currentLevel != 4)) {
                    float kX = currentLvlData.keyPos.x - cameraOffset.x + rShakeX;
                    float kY = currentLvlData.keyPos.y - cameraOffset.y + rShakeY + sinf((float)GetTime() * 4.0f) * 3.0f;
                    DrawCircle(kX, kY - 4, 6, GOLD);
                    DrawCircle(kX, kY - 4, 3, {11, 19, 41, 255});
                    DrawRectangle(kX - 2, kY, 4, 10, GOLD);
                    DrawRectangle(kX + 2, kY + 3, 3, 2, GOLD);
                }
                
                // Draw Active Level Traps & Obstacles
                for (const auto &obs : obstaclesList) {
                    float ox = obs.rect.x - cameraOffset.x + rShakeX;
                    float oy = obs.rect.y - cameraOffset.y + rShakeY;
                    
                    if (obs.type == OBS_SPIKES) {
                        if (obs.active) {
                            DrawTriangle({ox, oy + obs.rect.height}, {ox + obs.rect.width/2.0f, oy}, {ox + obs.rect.width, oy + obs.rect.height}, obs.color);
                            DrawTriangleLines({ox, oy + obs.rect.height}, {ox + obs.rect.width/2.0f, oy}, {ox + obs.rect.width, oy + obs.rect.height}, WHITE);
                        } else {
                            DrawRectangle(ox, oy + obs.rect.height - 4, obs.rect.width, 4, LIGHTGRAY);
                        }
                    }
                    else if (obs.type == OBS_LASER_BEAM) {
                        if (obs.active) {
                            DrawRectangle(ox + obs.rect.width/2.0f - 3, oy, 6, obs.rect.height, RED);
                            DrawRectangleLines(ox + obs.rect.width/2.0f - 4, oy, 8, obs.rect.height, WHITE);
                        }
                        DrawRectangle(ox, oy, obs.rect.width, 6, DARKGRAY);
                        DrawRectangle(ox, oy + obs.rect.height - 6, obs.rect.width, 6, DARKGRAY);
                    }
                    else if (obs.type == OBS_STEAM_PIPE) {
                        DrawRectangle(ox, oy, obs.rect.width, 10, DARKGRAY);
                        bool spray = fmodf((float)GetTime() * 1000.0f + obs.phaseOffset * 500.0f, 1500.0f) > 800.0f;
                        if (spray) {
                            DrawRectangleGradientV(ox, oy + 10, obs.rect.width, obs.rect.height - 10, Fade(CYAN, 0.40f), Fade(CYAN, 0.0f));
                        }
                    }
                    else if (obs.type == OBS_HANGING_WIRES) {
                        DrawLineEx({ox + obs.rect.width/2.0f, oy}, {ox + obs.rect.width/2.0f, oy + obs.rect.height}, 2.5f, ORANGE);
                        bool sparks = (rand() % 100) > 92;
                        if (sparks) {
                            DrawCircle(ox + obs.rect.width/2.0f, oy + obs.rect.height, 4, YELLOW);
                        }
                    }
                }
                
                // Draw Dynamic power-ups
                for (const auto &pw : powerupList) {
                    float px = pw.pos.x - cameraOffset.x + rShakeX;
                    float py = pw.pos.y - cameraOffset.y + rShakeY + sinf((float)GetTime() * 5.0f + pw.phase) * 3.0f;
                    
                    if (pw.type == PW_HEALTH_PACK) {
                        DrawRectangle(px - 6, py - 6, 12, 12, DARKGRAY);
                        DrawRectangle(px - 5, py - 2, 10, 4, RED);
                        DrawRectangle(px - 2, py - 5, 4, 10, RED);
                    }
                    else if (pw.type == PW_DIAMOND) {
                        Vector2 pT = {px, py - 8};
                        Vector2 pL = {px - 6, py};
                        Vector2 pR = {px + 6, py};
                        Vector2 pB = {px, py + 8};
                        DrawTriangle(pL, pR, pT, GOLD);
                        DrawTriangle(pR, pL, pB, GOLD);
                        DrawCircle(px, py, 1.5f, WHITE);
                    }
                    else if (pw.type == PW_ENERGY_SHIELD) {
                        DrawCircle(px, py, 8, SKYBLUE);
                        DrawCircle(px, py, 5, Fade(BLUE, 0.6f));
                    }
                }
                
                // Draw Active Projectiles
                for (const auto &proj : projectilesList) {
                    float jx = proj.pos.x - cameraOffset.x + rShakeX;
                    float jy = proj.pos.y - cameraOffset.y + rShakeY;
                    DrawCircle(jx, jy, proj.size, proj.fromEnemy ? VIOLET : YELLOW);
                    DrawCircleLines(jx, jy, proj.size + 1.5f, WHITE);
                }
                
                // Draw Active robot enemies list
                for (const auto &enemy : enemiesList) {
                    if (enemy.health <= 0) continue;
                    
                    float ex = enemy.pos.x - cameraOffset.x + rShakeX;
                    float ey = enemy.pos.y - cameraOffset.y + rShakeY;
                    
                    if (enemy.type == ENEMY_PATROL) {
                        DrawCircle(ex, ey, enemy.size, enemy.color);
                        DrawCircle(ex + (enemy.patrolDir * 5), ey - 4, 3, WHITE); // eyes
                        DrawRectangle(ex - 8, ey, 16, 4, DARKGRAY); // belt
                    }
                    else if (enemy.type == ENEMY_CHASER) {
                        // Drawing crawling spider legs
                        DrawLine(ex, ey, ex - 12, ey + 10, ORANGE);
                        DrawLine(ex, ey, ex + 12, ey + 10, ORANGE);
                        DrawLine(ex, ey, ex - 12, ey - 10, ORANGE);
                        DrawLine(ex, ey, ex + 12, ey - 10, ORANGE);
                        DrawCircle(ex, ey, enemy.size, RED);
                        DrawCircle(ex + cosf(enemy.headingAngle)*4.0f, ey + sinf(enemy.headingAngle)*4.0f, 3, WHITE);
                    }
                    else if (enemy.type == ENEMY_SHOOTER) {
                        DrawRectangle(ex - 12, ey - 4, 24, 18, DARKGRAY);
                        DrawCircle(ex, ey - 6, 8, PURPLE);
                        DrawLineEx({ex, ey - 6}, {ex + cosf(enemy.headingAngle)*16.0f, ey - 6 + sinf(enemy.headingAngle)*16.0f}, 4, BLACK);
                    }
                    else if (enemy.type == ENEMY_BOSS) {
                        // Boss reactor giant draw
                        DrawCircle(ex, ey, enemy.size, ORANGE);
                        DrawCircleLines(ex, ey, enemy.size + 4.0f, RED);
                        DrawRectangle(ex - 24, ey - 30, 48, 8, MAROON);
                        
                        // Draw health bar for boss directly
                        float pct = enemy.health / enemy.maxHealth;
                        DrawRectangle(ex - 30, ey - 45, 60, 5, BLACK);
                        DrawRectangle(ex - 30, ey - 45, (int)(60 * pct), 5, RED);
                    }
                    
                    // Simple small red dot indicator if damaged
                    if (enemy.health < enemy.maxHealth) {
                        DrawCircle(ex - 8, ey - 15, 2, RED);
                    }
                }
                
                // Draw Active Weather Particles
                for (const auto &part : weatherParticlesList) {
                    float wx = part.pos.x - cameraOffset.x + rShakeX;
                    float wy = part.pos.y - cameraOffset.y + rShakeY;
                    
                    if (currentLevelWeather == WEATHER_NEBULA_DAMP) {
                        DrawCircle(wx, wy, part.size, part.color);
                    } else {
                        DrawCircle(wx, wy, part.size, part.color);
                        DrawCircleLines(wx, wy, part.size + 0.5f, part.color);
                    }
                }
                
                // Draw Main Player character (With jumps and crawl height buffers)
                float px = playerState.pos.x - cameraOffset.x + rShakeX;
                // Subtract visual height buffer when jumping/crouching
                float py = playerState.pos.y - cameraOffset.y + rShakeY - playerState.zHeight;
                
                // Crawling squashes the player capsule
                float drawH = playerState.isCrawling ? playerState.size * 0.50f : playerState.size;
                float drawW = playerState.isCrawling ? playerState.size * 1.35f : playerState.size;
                
                // Invulnerable flicker flashing
                bool drawPl = true;
                if (playerState.isInvulnerable) {
                    drawPl = (playerState.invulnerableTick % 8 > 4);
                }
                
                if (drawPl) {
                    // Among us Astronaut look!
                    Color astronCol = INDIGO;
                    DrawRectangle(px - drawW/2.0f, py - drawH/2.0f, drawW, drawH, astronCol);
                    DrawRectangleLinesEx({px - drawW/2.0f, py - drawH/2.0f, drawW, drawH}, 1.5f, GOLD);
                    
                    // Oxygen pack
                    DrawRectangle(px - drawW/2.0f - 4, py - drawH/4.0f, 4, drawH/2.0f, DARKBLUE);
                    
                    // Visor glass shield
                    float visorX = px + (playerState.facing == "right" ? 2 : (playerState.facing == "left" ? -8 : -3));
                    DrawRectangle(visorX, py - drawH/3.0f, 6, drawH/3.0f, CYAN);
                    
                    // Saber flash effect when attacking
                    if (playerState.isAttacking) {
                        Vector2 arcCenter = playerState.pos;
                        if (playerState.facing == "right") DrawLineEx({px, py}, {px + 28, py}, 3, WHITE);
                        else if (playerState.facing == "left") DrawLineEx({px, py}, {px - 28, py}, 3, WHITE);
                        else if (playerState.facing == "up") DrawLineEx({px, py}, {px, py - 28}, 3, WHITE);
                        else if (playerState.facing == "down") DrawLineEx({px, py}, {px, py + 28}, 3, WHITE);
                    }
                    
                    // Shadow overlay beneath feet when jumping
                    if (playerState.isJumping) {
                        DrawEllipse(px, playerState.pos.y - cameraOffset.y + rShakeY + playerState.size/2.0f, 8, 3, Fade(BLACK, 0.40f));
                    }
                }
                
                // Draw Active Visual Floating Text labels
                for (const auto &eff : effectsList) {
                    float fx = eff.pos.x - cameraOffset.x + rShakeX;
                    float fy = eff.pos.y - cameraOffset.y + rShakeY;
                    
                    if (eff.type == "damage_num" || eff.type == "heal_num") {
                        DrawText(eff.text.c_str(), fx - MeasureText(eff.text.c_str(), 10)/2, fy, 10, eff.color);
                    } else if (eff.type == "explosion") {
                        DrawCircleLines(fx, fy, (eff.life * 1.5f) + 5, eff.color);
                    } else if (eff.type == "sparkle") {
                        float rot = eff.life * 1.5f;
                        DrawRectanglePro({fx, fy, 6, 6}, {3, 3}, rot, eff.color);
                    }
                }
                
                // Viewport matrix end
                
                // --- DRAW CORE SCREEN HUD OVERLAY SYSTEMS ---
                
                // Top header stats banner
                DrawRectangle(0, 0, 1024, 52, Fade(BLACK, 0.65f));
                
                // Stats Label 1: Sector Level
                DrawText(currentLvlData.name.c_str(), 20, 18, 16, YELLOW);
                
                // Stats Label 2: Score tracking
                std::string scStr = "SCORE: " + std::to_string(playerState.score);
                DrawText(scStr.c_str(), 1024 - 150, 18, 15, WHITE);
                
                // Stats Label 3: Key Decrypted status
                if (playerState.hasKey) {
                    DrawCircle(1024 - 190, 26, 9, GOLD);
                    DrawCircleLines(1024 - 190, 26, 11, WHITE);
                } else {
                    DrawCircle(1024 - 190, 26, 9, GRAY);
                }
                DrawText("CARD", 1024 - 235, 20, 11, LIGHTGRAY);
                
                // Bottom HUD indicators
                DrawRectangle(0, 680 - 45, 1024, 45, Fade(BLACK, 0.65f));
                
                // Health Bar (Left bottom margin)
                DrawText("LIFE FORCE:", 20, 680 - 32, 12, LIGHTGRAY);
                float hbPct = (playerState.health / playerState.maxHealth);
                DrawRectangle(120, 680 - 34, 180, 16, BLACK);
                DrawRectangle(122, 680 - 32, (int)(176 * hbPct), 12, playerState.health < 40 ? RED : GREEN);
                
                // Exact numeric string
                std::string hNum = std::to_string((int)playerState.health) + "/" + std::to_string((int)playerState.maxHealth);
                DrawText(hNum.c_str(), 210 - MeasureText(hNum.c_str(), 10)/2, 680 - 31, 10, WHITE);
                
                // Exploration Lives remaining
                DrawText("ASTRONAUT LIVES: ", 340, 680 - 32, 12, LIGHTGRAY);
                for (int l = 0; l < playerState.lives; l++) {
                    DrawCircle(470 + l * 20, 680 - 24, 6, RED);
                    DrawCircleLines(470 + l * 20, 680 - 24, 8, WHITE);
                }
                
                std::string weatherNames[5] = { "Clear Corridor", "Orange Cosmic Sparks", "Toxic Solar Rain", "Thick Pink Nebula Cloud", "Cold Void Dust Snow" };
                DrawText("Weather:", 1024 - 240, 680 - 32, 11, GRAY);
                DrawText(weatherNames[(int)currentLevelWeather].c_str(), 1024 - 180, 680 - 32, 11, CYAN);
                
                break;
            }
            
            case SCREEN_PAUSED: {
                // Dim screen backdrop
                DrawRectangle(0, 0, 1024, 680, Fade(BLACK, 0.70f));
                DrawText("MISSION SUSPENDED", 1024/2 - MeasureText("MISSION SUSPENDED", 28)/2, 220, 28, YELLOW);
                DrawText("Press P or ENTER to resume space exploration", 1024/2 - MeasureText("Press P or ENTER to resume space exploration", 15)/2, 280, 15, WHITE);
                
                Rectangle rExit = { 1024/2 - 100, 350, 200, 44 };
                bool hExit = CheckCollisionPointRec(GetMousePosition(), rExit);
                DrawRectangleRec(rExit, hExit ? DARKGRAY : GRAY);
                DrawText("ABANDONS MISSION", 1024/2 - MeasureText("ABANDONS MISSION", 12)/2, 365, 12, WHITE);
                if (hExit && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                    currentScreen = SCREEN_MENU;
                    PlayGameSFX(sfxHit);
                }
                break;
            }
            
            case SCREEN_GAMEOVER: {
                DrawRectangle(0, 0, 1024, 680, Fade(BLACK, 0.85f));
                DrawText("ASTRONAUT INTEGRITY PURGED", 1024/2 - MeasureText("ASTRONAUT INTEGRITY PURGED", 24)/2, 150, 24, RED);
                DrawText("Your cruiser systems collapsed inside corridors.", 1024/2 - MeasureText("Your cruiser systems collapsed inside corridors.", 14)/2, 195, 14, LIGHTGRAY);
                
                std::string scLabel = "Final Score Value: " + std::to_string(playerState.score) + " pts";
                DrawText(scLabel.c_str(), 1024/2 - MeasureText(scLabel.c_str(), 16)/2, 245, 16, YELLOW);
                
                // Draw Username entry box for Leaderboard
                if (!highscoreSaved) {
                    DrawText("ENTER DESIGNATION LOGS: ", 1024/2 - MeasureText("ENTER DESIGNATION LOGS: ", 12)/2, 310, 12, CYAN);
                    Rectangle rBox = { 1024/2 - 150, 340, 300, 40 };
                    DrawRectangleRec(rBox, { 20, 30, 50, 255 });
                    DrawRectangleLinesEx(rBox, 1.5f, WHITE);
                    
                    if (inputtedNameCount > 0) {
                        DrawText(inputtedName, 1024/2 - MeasureText(inputtedName, 16)/2, 352, 16, WHITE);
                    } else {
                        DrawText("[TYPE NAME & INTRO]", 1024/2 - MeasureText("[TYPE NAME & INTRO]", 13)/2, 354, 13, GRAY);
                    }
                } else {
                    DrawText("HIGH SCORE SAVED SUCCESSFULLY!", 1024/2 - MeasureText("HIGH SCORE SAVED SUCCESSFULLY!", 14)/2, 350, 14, GREEN);
                }
                
                DrawText("Press [R] to deploy new clone runner immediately", 1024/2 - MeasureText("Press [R] to deploy new clone runner immediately", 12)/2, 440, 12, GRAY);
                
                Rectangle rBack = { 1024/2 - 100, 500, 200, 44 };
                bool hBack = CheckCollisionPointRec(GetMousePosition(), rBack);
                DrawRectangleRec(rBack, hBack ? DARKGRAY : GRAY);
                DrawText("EXIT TO SHIPYARD", 1024/2 - MeasureText("EXIT TO SHIPYARD", 12)/2, 516, 12, WHITE);
                if (hBack && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                    currentScreen = SCREEN_MENU;
                    PlayGameSFX(sfxKey);
                }
                break;
            }
            
            case SCREEN_VICTORY: {
                DrawRectangle(0, 0, 1024, 680, Fade(BLACK, 0.85f));
                DrawText("MISSION COMPLETED SUCCESSFULLY!", 1024/2 - MeasureText("MISSION COMPLETED SUCCESSFULLY!", 26)/2, 140, 26, GREEN);
                DrawText("Capsule escape cargo decrypted, clear skies astronaut!", 1024/2 - MeasureText("Capsule escape cargo decrypted, clear skies astronaut!", 14)/2, 185, 14, LIGHTGRAY);
                
                std::string scLabel = "Final Gold Score value: " + std::to_string(playerState.score) + " pts";
                DrawText(scLabel.c_str(), 1024/2 - MeasureText(scLabel.c_str(), 20)/2, 235, 20, GOLD);
                
                if (!highscoreSaved) {
                    DrawText("ENTER DESIGNATION LOGS: ", 1024/2 - MeasureText("ENTER DESIGNATION LOGS: ", 12)/2, 300, 12, CYAN);
                    Rectangle rBox = { 1024/2 - 150, 330, 300, 40 };
                    DrawRectangleRec(rBox, { 20, 30, 50, 255 });
                    DrawRectangleLinesEx(rBox, 1.5f, WHITE);
                    if (inputtedNameCount > 0) {
                        DrawText(inputtedName, 1024/2 - MeasureText(inputtedName, 16)/2, 342, 16, WHITE);
                    } else {
                        DrawText("[TYPE NAME & INTRO]", 1024/2 - MeasureText("[TYPE NAME & INTRO]", 13)/2, 344, 13, GRAY);
                    }
                } else {
                    DrawText("LOG RECORD SECURED GREEN!", 1024/2 - MeasureText("LOG RECORD SECURED GREEN!", 14)/2, 340, 14, YELLOW);
                }
                
                DrawText("Press [R] to command next expedition deployment flight", 1024/2 - MeasureText("Press [R] to command next expedition deployment flight", 12)/2, 430, 12, GRAY);
                
                Rectangle rBack = { 1024/2 - 100, 490, 200, 44 };
                bool hBack = CheckCollisionPointRec(GetMousePosition(), rBack);
                DrawRectangleRec(rBack, hBack ? DARKGRAY : GRAY);
                DrawText("RETURN TO MAIN MENU", 1024/2 - MeasureText("RETURN TO MAIN MENU", 12)/2, 506, 12, WHITE);
                if (hBack && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                    currentScreen = SCREEN_MENU;
                    PlayGameSFX(sfxKey);
                }
                break;
            }
            
            default:
                break;
        }
        
        EndDrawing();
    }
    
    CloseChiptunes();
    CloseWindow();
    return 0;
}

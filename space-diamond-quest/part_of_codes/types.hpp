#ifndef TYPES_HPP
#define TYPES_HPP

#include "raylib.h"
#include "raymath.h"
#include <string>
#include <vector>

#ifndef CYAN
#define CYAN CLITERAL(Color){ 0, 255, 255, 255 }
#endif
#ifndef INDIGO
#define INDIGO CLITERAL(Color){ 63, 81, 181, 255 }
#endif

//----------------------------------------------------------------------------------
// Enums Definitions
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

//----------------------------------------------------------------------------------
// Structs Declarations
//----------------------------------------------------------------------------------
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
    float startX; // explicit start bounds
    float startY;
    int grid[20][32]; // grid system (0=floor, 1=wall, 2=machine, etc.)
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
    
    // Jump physics state
    bool isJumping;
    float jumpTick;
    float zHeight;
    
    // Crawling layout state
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

#endif // TYPES_HPP

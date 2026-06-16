/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 */

export enum Difficulty {
  EASY = "EASY",
  MEDIUM = "MEDIUM",
  HARD = "HARD",
}

export enum WeatherType {
  NEBULA_DAMP = "NEBULA_DAMP",
  SOLAR_RAIN = "SOLAR_RAIN",
  COSMIC_SPARKS = "COSMIC_SPARKS",
  VOID_SNOW = "VOID_SNOW",
  CLEAR = "CLEAR",
}

export enum GameScreen {
  MENU = "MENU",
  GAME = "GAME",
  SETTINGS = "SETTINGS",
  MANUAL = "MANUAL",
  LEADERBOARD = "LEADERBOARD",
}

export enum ObstacleType {
  SPIKES = "SPIKES",         // Jump over
  LASER_BEAM = "LASER_BEAM", // Jump over
  HANGING_WIRES = "HANGING_WIRES", // Crawl under
  STEAM_PIPE = "STEAM_PIPE",       // Crawl under
}

export enum EnemyType {
  PATROL = "PATROL",     // Walks left-right or up-down
  CHASER = "CHASER",     // Targets the player when within a range
  SHOOTER = "SHOOTER",   // Shoots projectiles at the player
  BOSS = "BOSS",         // Level 4 Final Boss
}

export enum PowerUpType {
  HEALTH_PACK = "HEALTH_PACK", // Restores health
  DIAMOND = "DIAMOND",         // High score gem
  ENERGY_SHIELD = "ENERGY_SHIELD", // Speed boost + Shield points
}

export interface Position {
  x: number;
  y: number;
}

export interface PlayerState {
  x: number;
  y: number;
  size: number;
  speed: number;
  dirX: number;
  dirY: number;
  facing: "up" | "down" | "left" | "right";
  
  // Jump Mechanics
  isJumping: boolean;
  jumpTick: number;
  zHeight: number;
  
  // Crawl Mechanics
  isCrawling: boolean;
  
  // Combat mechanics
  isAttacking: boolean;
  attackTick: number;
  attackDuration: number;
  attackRange: number;
  attackCooldown: number;
  
  // Health and Lives
  health: number;
  maxHealth: number;
  lives: number;
  isInvulnerable: boolean;
  invulnerableTick: number;
  
  score: number;
  hasKey: boolean;
}

export interface Projectile {
  id: string;
  x: number;
  y: number;
  vx: number;
  vy: number;
  size: number;
  fromEnemy: boolean;
  damage: number;
  life: number;
}

export interface Enemy {
  id: string;
  type: EnemyType;
  x: number;
  y: number;
  startX: number;
  startY: number;
  size: number;
  speed: number;
  maxHealth: number;
  health: number;
  color: string;
  patrolRange: number;
  patrolDir: number; // -1 or 1
  patrolAxis: "x" | "y";
  shootTick: number;
  shootCooldown: number;
  headingAngle: number;
  invulnerableTick: number;
}

export interface Obstacle {
  id: string;
  type: ObstacleType;
  x: number;
  y: number;
  width: number;
  height: number;
  color: string;
  isMoving: boolean;
  moveRange: number;
  moveSpeed: number;
  moveAxis: "x" | "y";
  moveDir: number;
  originX: number;
  originY: number;
  phaseOffset: number; // For pulsing lasers/spikes
  active: boolean; // Lasers pulse on/off
}

export interface PowerUp {
  id: string;
  type: PowerUpType;
  x: number;
  y: number;
  size: number;
  pulseSpeed: number;
  pulseVal: number;
}

export interface WeatherParticle {
  x: number;
  y: number;
  size: number;
  vx: number;
  vy: number;
  color: string;
  alpha: number;
  life: number;
  maxLife: number;
}

export interface VisualEffect {
  x: number;
  y: number;
  color: string;
  size: number;
  life: number;
  maxLife: number;
  type: "explosion" | "sparkle" | "damage_num" | "heal_num";
  text?: string;
}

export interface Room {
  name: string;
  x: number; // Grid bounds
  y: number;
  w: number;
  h: number;
  color: string;
}

export interface LevelData {
  id: number;
  name: string;
  width: number; // pixel width
  height: number; // pixel height
  grid: number[][]; // 0 = empty walk path, 1 = wall, 2 = special wall
  rooms: Room[];
  startX: number;
  startY: number;
  keyX: number;
  keyY: number;
  doorX: number;
  doorY: number;
  chestX?: number; // Only level 4
  chestY?: number; // Only level 4
}

export interface LeaderboardEntry {
  id: string;
  name: string;
  score: number;
  level: number;
  difficulty: Difficulty;
  date: string;
}

export interface GameSettingsState {
  musicVolume: number; // 0 to 1
  sfxVolume: number;   // 0 to 1
  soundEnabled: boolean;
  screenShake: boolean;
  difficulty: Difficulty;
}

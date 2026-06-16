/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 */

import React, { useEffect, useRef, useState } from "react";
import { 
  Heart, 
  Key, 
  RotateCcw, 
  Volume2, 
  VolumeX, 
  Play, 
  Pause, 
  Award, 
  TrendingUp, 
  CloudRain, 
  LifeBuoy,
  X,
  Compass,
  Zap,
  Sword
} from "lucide-react";
import { MAPS, DIFFICULTY_PRESETS, DifficultyPreset } from "../data/presets";
import { 
  Difficulty, 
  GameScreen, 
  PlayerState, 
  Enemy, 
  EnemyType, 
  Obstacle, 
  ObstacleType, 
  PowerUp, 
  PowerUpType, 
  WeatherParticle, 
  WeatherType, 
  Projectile, 
  VisualEffect,
  LevelData,
  GameSettingsState
} from "../types";
import { soundManager } from "../utils/audio";

interface GameCanvasProps {
  settings: GameSettingsState;
  onBackToMenu: () => void;
  onUpdateSettings: (settings: GameSettingsState) => void;
}

export const GameCanvas: React.FC<GameCanvasProps> = ({
  settings,
  onBackToMenu,
  onUpdateSettings
}) => {
  const canvasRef = useRef<HTMLCanvasElement | null>(null);
  const containerRef = useRef<HTMLDivElement | null>(null);

  // Difficulty & Presets Shortcuts
  const difficulty = settings.difficulty;
  const targetPreset: DifficultyPreset = DIFFICULTY_PRESETS[difficulty];

  // Game Engine Level Progression State
  const [level, setLevel] = useState<number>(1);
  const [score, setScore] = useState<number>(0);
  const [lives, setLives] = useState<number>(targetPreset.playerLives);
  const [playerHP, setPlayerHP] = useState<number>(targetPreset.playerMaxHealth);
  const [hasKey, setHasKey] = useState<boolean>(false);
  const [gameState, setGameState] = useState<"PLAYING" | "PAUSED" | "GAMEOVER" | "VICTORY">("PLAYING");
  const [weatherType, setWeatherType] = useState<WeatherType>(WeatherType.COSMIC_SPARKS);

  // Name submitting state for End Screen
  const [playerName, setPlayerName] = useState<string>("");
  const [scoreSaved, setScoreSaved] = useState<boolean>(false);

  // Active inputs
  const keysPressed = useRef<{ [key: string]: boolean }>({});

  // Engine Refs (to bypass React re-renders on 60 FPS loop)
  const levelRef = useRef<number>(1);
  const scoreRef = useRef<number>(0);
  const livesRef = useRef<number>(targetPreset.playerLives);
  const playerHPRef = useRef<number>(targetPreset.playerMaxHealth);
  const hasKeyRef = useRef<boolean>(false);
  const gameStateRef = useRef<string>("PLAYING");
  const weatherTypeRef = useRef<WeatherType>(WeatherType.COSMIC_SPARKS);

  // Map limits & level data
  const levelDataRef = useRef<LevelData>(MAPS[0]);

  // Game actor configurations
  const player = useRef<PlayerState>({
    x: MAPS[0].startX,
    y: MAPS[0].startY,
    size: 16,
    speed: 4.5,
    dirX: 0,
    dirY: 0,
    facing: "down",
    isJumping: false,
    jumpTick: 0,
    zHeight: 0,
    isCrawling: false,
    isAttacking: false,
    attackTick: 0,
    attackDuration: 10,
    attackRange: 42,
    attackCooldown: 0,
    health: targetPreset.playerMaxHealth,
    maxHealth: targetPreset.playerMaxHealth,
    lives: targetPreset.playerLives,
    isInvulnerable: false,
    invulnerableTick: 0,
    score: 0,
    hasKey: false
  });

  // Entities Ref list
  const enemies = useRef<Enemy[]>([]);
  const obstacles = useRef<Obstacle[]>([]);
  const powerups = useRef<PowerUp[]>([]);
  const projectiles = useRef<Projectile[]>([]);
  const particles = useRef<WeatherParticle[]>([]);
  const visualEffects = useRef<VisualEffect[]>([]);

  // Camera viewport tracking
  const viewport = useRef({ x: 0, y: 0, scale: 1 });
  const shakeIntensity = useRef<number>(0);
  const loopId = useRef<number | null>(null);

  // Spawn timers & limits
  const powerupSpawnTick = useRef<number>(0);

  // Chest & Blue Trophy states for Level 4
  const isChestOpenRef = useRef<boolean>(false);
  const trophySpawnedRef = useRef<boolean>(false);
  const trophyCollectedRef = useRef<boolean>(false);

  // Keep Sync between reactant states and Engine Refs
  useEffect(() => {
    levelRef.current = level;
    scoreRef.current = score;
    livesRef.current = lives;
    playerHPRef.current = playerHP;
    hasKeyRef.current = hasKey;
    gameStateRef.current = gameState;
    weatherTypeRef.current = weatherType;
  }, [level, score, lives, playerHP, hasKey, gameState, weatherType]);

  // Synchronize Preset Changes When settings.difficulty updates
  useEffect(() => {
    player.current.maxHealth = targetPreset.playerMaxHealth;
    player.current.health = targetPreset.playerMaxHealth;
    player.current.lives = targetPreset.playerLives;
    
    setPlayerHP(targetPreset.playerMaxHealth);
    setLives(targetPreset.playerLives);
  }, [settings.difficulty]);

  // Handle Level Loading & Re-population
  const loadLevel = (lIndex: number) => {
    const lData = MAPS[lIndex - 1] || MAPS[0];
    levelDataRef.current = lData;
    
    // Choose weather by level index
    let wt = WeatherType.CLEAR;
    if (lIndex === 1) wt = WeatherType.COSMIC_SPARKS;
    else if (lIndex === 2) wt = WeatherType.SOLAR_RAIN;
    else if (lIndex === 3) wt = WeatherType.NEBULA_DAMP;
    else if (lIndex === 4) wt = WeatherType.VOID_SNOW;
    
    setWeatherType(wt);
    weatherTypeRef.current = wt;

    // Position player
    player.current.x = lData.startX;
    player.current.y = lData.startY;
    player.current.isJumping = false;
    player.current.isCrawling = false;
    player.current.zHeight = 0;
    player.current.isInvulnerable = true;
    player.current.invulnerableTick = 60; // 1 second protection
    
    setHasKey(false);
    hasKeyRef.current = false;

    // Reset Level 4 chests and trophies
    isChestOpenRef.current = false;
    trophySpawnedRef.current = false;
    trophyCollectedRef.current = false;

    // Reset list
    projectiles.current = [];
    particles.current = [];
    visualEffects.current = [];

    // Setup Obstacles
    const tileGrid = lData.grid;
    const tileW = 32;
    const tileH = 32;
    const computedObstacles: Obstacle[] = [];
    const computedEnemies: Enemy[] = [];
    const computedPowerups: PowerUp[] = [];

    // Let's populate obstacles and enemies procedurally based on level structures!
    // Level 1: Ground Spikes (jump!)
    if (lIndex === 1) {
      computedObstacles.push(
        { id: "o-1", type: ObstacleType.SPIKES, x: 280, y: 140, width: 32, height: 32, color: "#ef4444", isMoving: false, moveRange: 0, moveSpeed: 0, moveAxis: "x", moveDir: 1, originX: 280, originY: 140, phaseOffset: 0, active: true },
        { id: "o-2", type: ObstacleType.SPIKES, x: 440, y: 140, width: 32, height: 32, color: "#ef4444", isMoving: false, moveRange: 0, moveSpeed: 0, moveAxis: "x", moveDir: 1, originX: 440, originY: 140, phaseOffset: Math.PI, active: true },
        { id: "o-3", type: ObstacleType.SPIKES, x: 480, y: 480, width: 32, height: 32, color: "#ef4444", isMoving: false, moveRange: 0, moveSpeed: 0, moveAxis: "x", moveDir: 1, originX: 480, originY: 480, phaseOffset: 0.5, active: true }
      );

      // Patrol bots
      computedEnemies.push(
        { id: "e-1", type: EnemyType.PATROL, x: 260, y: 140, startX: 200, startY: 140, size: 18, speed: 1.5, maxHealth: 30, health: 30, color: "#f59e0b", patrolRange: 160, patrolDir: 1, patrolAxis: "x", shootTick: 0, shootCooldown: 0, headingAngle: 0, invulnerableTick: 0 },
        { id: "e-2", type: EnemyType.PATROL, x: 740, y: 440, startX: 740, startY: 380, size: 18, speed: 1.8, maxHealth: 30, health: 30, color: "#f59e0b", patrolRange: 120, patrolDir: 1, patrolAxis: "y", shootTick: 0, shootCooldown: 0, headingAngle: 0, invulnerableTick: 0 }
      );

      // Procedural floating Diamonds
      computedPowerups.push(
        { id: "p-1", type: PowerUpType.DIAMOND, x: 380, y: 140, size: 12, pulseSpeed: 0.05, pulseVal: 0 },
        { id: "p-2", type: PowerUpType.DIAMOND, x: 290, y: 530, size: 12, pulseSpeed: 0.05, pulseVal: 0.5 },
        { id: "p-3", type: PowerUpType.DIAMOND, x: 800, y: 150, size: 12, pulseSpeed: 0.05, pulseVal: 0.2 },
        { id: "p-4", type: PowerUpType.HEALTH_PACK, x: 600, y: 140, size: 14, pulseSpeed: 0.03, pulseVal: 0.1 }
      );
    } 
    // Level 2: Lasers & hanging pipes, more aggressive Chaser bots
    else if (lIndex === 2) {
      computedObstacles.push(
        { id: "o-4", type: ObstacleType.LASER_BEAM, x: 300, y: 120, width: 32, height: 96, color: "#ec4899", isMoving: false, moveRange: 0, moveSpeed: 0, moveAxis: "x", moveDir: 1, originX: 300, originY: 120, phaseOffset: 0, active: true },
        { id: "o-5", type: ObstacleType.STEAM_PIPE, x: 480, y: 320, width: 120, height: 32, color: "#06b6d4", isMoving: false, moveRange: 0, moveSpeed: 0, moveAxis: "x", moveDir: 1, originX: 480, originY: 320, phaseOffset: 1, active: true },
        { id: "o-6", type: ObstacleType.HANGING_WIRES, x: 700, y: 150, width: 32, height: 60, color: "#eab308", isMoving: false, moveRange: 0, moveSpeed: 0, moveAxis: "x", moveDir: 1, originX: 700, originY: 150, phaseOffset: 0.2, active: true }
      );

      computedEnemies.push(
        { id: "e-3", type: EnemyType.CHASER, x: 740, y: 180, startX: 740, startY: 180, size: 18, speed: 2.2, maxHealth: 40, health: 40, color: "#ef4444", patrolRange: 0, patrolDir: 1, patrolAxis: "x", shootTick: 0, shootCooldown: 0, headingAngle: 0, invulnerableTick: 0 },
        { id: "e-4", type: EnemyType.PATROL, x: 220, y: 480, startX: 200, startY: 480, size: 18, speed: 2.0, maxHealth: 35, health: 35, color: "#f59e0b", patrolRange: 200, patrolDir: -1, patrolAxis: "x", shootTick: 0, shootCooldown: 0, headingAngle: 0, invulnerableTick: 0 }
      );

      // Star Diamonds
      computedPowerups.push(
        { id: "p-5", type: PowerUpType.DIAMOND, x: 800, y: 220, size: 12, pulseSpeed: 0.05, pulseVal: 0 },
        { id: "p-6", type: PowerUpType.DIAMOND, x: 260, y: 140, size: 12, pulseSpeed: 0.05, pulseVal: 0.4 },
        { id: "p-7", type: PowerUpType.ENERGY_SHIELD, x: 140, y: 480, size: 14, pulseSpeed: 0.04, pulseVal: 0.2 }
      );
    } 
    // Level 3: Moving laser grids, Shooter Turrets
    else if (lIndex === 3) {
      computedObstacles.push(
        { id: "o-7", type: ObstacleType.LASER_BEAM, x: 250, y: 100, width: 96, height: 32, color: "#ec4899", isMoving: true, moveRange: 160, moveSpeed: 2.5, moveAxis: "y", moveDir: 1, originX: 250, originY: 100, phaseOffset: 0, active: true },
        { id: "o-8", type: ObstacleType.SPIKES, x: 500, y: 310, width: 32, height: 32, color: "#ef4444", isMoving: false, moveRange: 0, moveSpeed: 0, moveAxis: "x", moveDir: 1, originX: 500, originY: 310, phaseOffset: 0, active: true },
        { id: "o-9", type: ObstacleType.HANGING_WIRES, x: 620, y: 300, width: 48, height: 50, color: "#eab308", isMoving: false, moveRange: 0, moveSpeed: 0, moveAxis: "x", moveDir: 1, originX: 620, originY: 300, phaseOffset: 0, active: true }
      );

      computedEnemies.push(
        { id: "e-5", type: EnemyType.SHOOTER, x: 840, y: 140, startX: 840, startY: 140, size: 22, speed: 0, maxHealth: 60, health: 60, color: "#a855f7", patrolRange: 0, patrolDir: 1, patrolAxis: "x", shootTick: 0, shootCooldown: 100, headingAngle: Math.PI, invulnerableTick: 0 },
        { id: "e-6", type: EnemyType.CHASER, x: 280, y: 460, startX: 280, startY: 460, size: 18, speed: 2.5, maxHealth: 45, health: 45, color: "#ef4444", patrolRange: 0, patrolDir: 1, patrolAxis: "x", shootTick: 0, shootCooldown: 0, headingAngle: 0, invulnerableTick: 0 }
      );

      computedPowerups.push(
        { id: "p-8", type: PowerUpType.HEALTH_PACK, x: 700, y: 530, size: 14, pulseSpeed: 0.04, pulseVal: 0 },
        { id: "p-9", type: PowerUpType.DIAMOND, x: 530, y: 310, size: 12, pulseSpeed: 0.05, pulseVal: 0.1 }
      );
    } 
    // Level 4: Final Reactor Overlord center boss arena!
    else if (lIndex === 4) {
      computedObstacles.push(
        { id: "o-10", type: ObstacleType.LASER_BEAM, x: 220, y: 280, width: 32, height: 160, color: "#ec4899", isMoving: false, moveRange: 0, moveSpeed: 0, moveAxis: "x", moveDir: 1, originX: 220, originY: 280, phaseOffset: 0, active: true },
        { id: "o-11", type: ObstacleType.SPIKES, x: 500, y: 512, width: 64, height: 32, color: "#ef4444", isMoving: false, moveRange: 0, moveSpeed: 0, moveAxis: "x", moveDir: 1, originX: 500, originY: 512, phaseOffset: 0.8, active: true }
      );

      // The mighty BOSS (At center reactor chunk 350, 160)
      computedEnemies.push(
        { id: "e-boss", type: EnemyType.BOSS, x: 420, y: 160, startX: 420, startY: 160, size: 36, speed: 2.8, maxHealth: 280, health: 280, color: "#dc2626", patrolRange: 180, patrolDir: 1, patrolAxis: "x", shootTick: 0, shootCooldown: 80, headingAngle: 0, invulnerableTick: 0 }
      );

      // Mini helper shooter Sentry
      computedEnemies.push(
        { id: "e-7", type: EnemyType.SHOOTER, x: 800, y: 160, startX: 800, startY: 160, size: 20, speed: 0, maxHealth: 50, health: 50, color: "#a855f7", patrolRange: 0, patrolDir: 1, patrolAxis: "x", shootTick: 0, shootCooldown: 120, headingAngle: Math.PI, invulnerableTick: 0 }
      );

      computedPowerups.push(
        { id: "p-10", type: PowerUpType.ENERGY_SHIELD, x: 220, y: 530, size: 14, pulseSpeed: 0.04, pulseVal: 0 },
        { id: "p-11", type: PowerUpType.HEALTH_PACK, x: 600, y: 160, size: 14, pulseSpeed: 0.04, pulseVal: 0.3 }
      );
    }

    // Assign to physics lists
    obstacles.current = computedObstacles;
    enemies.current = computedEnemies;
    powerups.current = computedPowerups;

    // Start correct loop music
    if (lIndex === 4) {
      soundManager.startMusic("boss");
    } else {
      soundManager.startMusic("level");
    }
  };

  // Run initial state loading on mount
  useEffect(() => {
    setLevel(1);
    levelRef.current = 1;
    loadLevel(1);
    
    // Bind Key events
    const handleKeyDown = (e: KeyboardEvent) => {
      const k = e.key.toLowerCase();
      keysPressed.current[k] = true;
      keysPressed.current[e.key] = true; // also store exact character for Capital letters if needed

      // Quick hotkeys
      if (e.key === "Escape" || e.key === "p" || e.key === "P") {
        togglePause();
      }
    };

    const handleKeyUp = (e: KeyboardEvent) => {
      const k = e.key.toLowerCase();
      keysPressed.current[k] = false;
      keysPressed.current[e.key] = false;
    };

    window.addEventListener("keydown", handleKeyDown);
    window.addEventListener("keyup", handleKeyUp);

    // Setup loop
    loopId.current = requestAnimationFrame(engineTicks);

    return () => {
      window.removeEventListener("keydown", handleKeyDown);
      window.removeEventListener("keyup", handleKeyUp);
      if (loopId.current) cancelAnimationFrame(loopId.current);
      soundManager.stopMusic();
    };
  }, []);

  const togglePause = () => {
    if (gameStateRef.current === "GAMEOVER" || gameStateRef.current === "VICTORY") return;
    
    if (gameStateRef.current === "PLAYING") {
      setGameState("PAUSED");
      gameStateRef.current = "PAUSED";
      soundManager.stopMusic();
    } else {
      setGameState("PLAYING");
      gameStateRef.current = "PLAYING";
      if (levelRef.current === 4) {
        soundManager.startMusic("boss");
      } else {
        soundManager.startMusic("level");
      }
    }
  };

  // Restart whole game
  const handleResetGame = () => {
    setLevel(1);
    levelRef.current = 1;
    setScore(0);
    scoreRef.current = 0;
    setLives(targetPreset.playerLives);
    livesRef.current = targetPreset.playerLives;
    
    setPlayerHP(targetPreset.playerMaxHealth);
    playerHPRef.current = targetPreset.playerMaxHealth;
    player.current.health = targetPreset.playerMaxHealth;
    player.current.lives = targetPreset.playerLives;
    player.current.score = 0;
    player.current.hasKey = false;
    
    setHasKey(false);
    hasKeyRef.current = false;
    setGameState("PLAYING");
    gameStateRef.current = "PLAYING";
    setScoreSaved(false);
    
    loadLevel(1);
  };

  // Perform Jump Action
  const performJump = () => {
    if (player.current.isJumping || player.current.isCrawling) return;
    player.current.isJumping = true;
    player.current.jumpTick = 0;
    player.current.zHeight = 0;
    soundManager.playSFX("jump");
  };

  // Toggle Crawl / Slide State
  const setCrawlState = (active: boolean) => {
    if (player.current.isJumping) return;
    
    if (active && !player.current.isCrawling) {
      player.current.isCrawling = true;
      soundManager.playSFX("crawl");
    } else if (!active && player.current.isCrawling) {
      player.current.isCrawling = false;
    }
  };

  // Perform Sabre Sweep Attack
  const performAttack = () => {
    if (player.current.attackCooldown > 0) return;
    player.current.isAttacking = true;
    player.current.attackTick = 0;
    player.current.attackCooldown = 28; // Cooldown frames
    soundManager.playSFX("attack");

    // Attack sweeps forward based on direction facing
    const self = player.current;
    let sweepCenterX = self.x;
    let sweepCenterY = self.y;
    
    if (self.facing === "left") sweepCenterX -= self.attackRange / 2;
    else if (self.facing === "right") sweepCenterX += self.attackRange / 2;
    else if (self.facing === "up") sweepCenterY -= self.attackRange / 2;
    else if (self.facing === "down") sweepCenterY += self.attackRange / 2;

    // Trigger visual spark swipe effect
    visualEffects.current.push({
      x: sweepCenterX,
      y: sweepCenterY,
      color: "#6366f1",
      size: 32,
      life: 0,
      maxLife: 10,
      type: "sparkle"
    });

    // Check hit on security robots!
    enemies.current.forEach((enemy) => {
      const dx = enemy.x - sweepCenterX;
      const dy = enemy.y - sweepCenterY;
      const dist = Math.sqrt(dx * dx + dy * dy);
      
      const reach = self.isCrawling ? self.attackRange * 0.75 : self.attackRange;

      if (dist < enemy.size + reach) {
        // Hit!
        const damage = 20; // base damage
        enemy.health -= damage;
        enemy.invulnerableTick = 15;
        soundManager.playSFX("hit");

        // Flash screen shake slightly
        shakeIntensity.current = 6;

        // Visual damage number tag
        visualEffects.current.push({
          x: enemy.x,
          y: enemy.y - 12,
          color: "#f87171",
          size: 14,
          life: 0,
          maxLife: 30,
          type: "damage_num",
          text: `-${damage}`
        });

        // Push enemy back briefly
        const angle = Math.atan2(enemy.y - self.y, enemy.x - self.x);
        enemy.x += Math.cos(angle) * 20;
        enemy.y += Math.sin(angle) * 20;
      }
    });
  };

  // Engine Physics & Frame Updates
  const engineTicks = () => {
    if (gameStateRef.current === "PLAYING") {
      updateGamePhysics();
    }
    
    renderGraphics();
    
    if (loopId.current !== null) {
      loopId.current = requestAnimationFrame(engineTicks);
    }
  };

  // Main high speed physics controller
  const updateGamePhysics = () => {
    const p = player.current;
    const lData = levelDataRef.current;
    const grid = lData.grid;
    const tileW = 32;
    const tileH = 32;

    // 1. Movement vector calculation
    let dx = 0;
    let dy = 0;

    if (keysPressed.current["w"] || keysPressed.current["arrowup"]) {
      dy = -1;
      p.facing = "up";
    }
    if (keysPressed.current["s"] || keysPressed.current["arrowdown"]) {
      dy = 1;
      p.facing = "down";
    }
    if (keysPressed.current["a"] || keysPressed.current["arrowleft"]) {
      dx = -1;
      p.facing = "left";
    }
    if (keysPressed.current["d"] || keysPressed.current["arrowright"]) {
      dx = 1;
      p.facing = "right";
    }

    // Attack trigger
    if (keysPressed.current[" "] || keysPressed.current["space"]) {
      performAttack();
    }

    // Jump & Crawl modifiers
    if (keysPressed.current["j"] || keysPressed.current["k"]) {
      performJump();
    }
    if (keysPressed.current["c"] || keysPressed.current["l"] || keysPressed.current["shift"]) {
      setCrawlState(true);
    } else {
      setCrawlState(false);
    }

    // Speed modifiers depending on action
    let activeSpeed = p.isCrawling ? p.speed * 0.55 : p.speed;
    
    // Level difficulty speeds (Sector speed increases dynamically)
    const stageMultiplier = 1.0 + (levelRef.current - 1) * 0.12;
    activeSpeed = activeSpeed * stageMultiplier;

    // Normalize movement vectors
    if (dx !== 0 && dy !== 0) {
      const len = Math.sqrt(dx * dx + dy * dy);
      dx /= len;
      dy /= len;
    }

    // Next intended position candidate
    const nextX = p.x + dx * activeSpeed;
    const nextY = p.y + dy * activeSpeed;

    // Wall collision checks (bounding box check against grid cells)
    // Map bounds clamping
    const halfS = p.size / 2;

    const checkWallCollision = (posX: number, posY: number) => {
      const topCell = Math.floor((posY - halfS) / tileH);
      const bottomCell = Math.floor((posY + halfS) / tileH);
      const leftCell = Math.floor((posX - halfS) / tileW);
      const rightCell = Math.floor((posX + halfS) / tileW);

      // Check boundary limits
      if (leftCell < 0 || rightCell >= 32 || topCell < 0 || bottomCell >= 20) {
        return true;
      }

      // Check all 4 boundary corners of player
      const corners = [
        [leftCell, topCell],
        [rightCell, topCell],
        [leftCell, bottomCell],
        [rightCell, bottomCell],
      ];

      for (const [col, row] of corners) {
        if (grid[row] && grid[row][col] !== 0) {
          return true; // Collides with solid wall or decorative machinery
        }
      }
      return false;
    };

    // Apply sliding along walls
    if (!checkWallCollision(nextX, p.y)) {
      p.x = nextX;
    }
    if (!checkWallCollision(p.x, nextY)) {
      p.y = nextY;
    }

    // 2. Player Jump Math
    if (p.isJumping) {
      p.jumpTick += 1.35;
      // Parabolic jump arc
      // zHeight = 4 * HeightPeak * (normalizedTick) * (1 - normalizedTick)
      const duration = 24; // frames
      const t = p.jumpTick / duration;
      if (t >= 1) {
        p.isJumping = false;
        p.zHeight = 0;
      } else {
        p.zHeight = Math.sin(t * Math.PI) * 28; // Up to 28px height
      }
    }

    // 3. Combat Tick reduction
    if (p.attackCooldown > 0) p.attackCooldown--;
    if (p.isAttacking) {
      p.attackTick++;
      if (p.attackTick >= p.attackDuration) {
        p.isAttacking = false;
      }
    }

    // Invulnerability safety ticks
    if (p.isInvulnerable) {
      p.invulnerableTick--;
      if (p.invulnerableTick <= 0) {
        p.isInvulnerable = false;
      }
    }

    // 4. Traps (Obstacles) Collisions & Jump/Crawl Check
    // If collides, the player loses health instantly and respawns.
    obstacles.current.forEach((obs) => {
      // Lasers pulse active/inactive
      if (obs.type === ObstacleType.LASER_BEAM) {
        // procedural pulsating active state based on time
        const cycle = (Date.now() + obs.phaseOffset * 220) % 2500;
        obs.active = cycle < 1300; // active for 1.3 seconds, quiet for 1.2s
      }

      // Spikes pulse active state
      if (obs.type === ObstacleType.SPIKES) {
        const cycle = (Date.now() + obs.phaseOffset * 300) % 2000;
        obs.active = cycle < 1200; // active for 1.2s
      }

      if (obs.type === ObstacleType.LASER_BEAM && !obs.active) return;
      if (obs.type === ObstacleType.SPIKES && !obs.active) return;

      // Update moving obstacles physics
      if (obs.isMoving) {
        obs.phaseOffset += 0.03 * obs.moveSpeed;
        const currentOffset = Math.sin(obs.phaseOffset) * obs.moveRange;
        if (obs.moveAxis === "x") {
          obs.x = obs.originX + currentOffset;
        } else {
          obs.y = obs.originY + currentOffset;
        }
      }

      // Collides calculation: simple bounding intersect
      const isIntersecting = 
        p.x + halfS > obs.x && 
        p.x - halfS < obs.x + obs.width &&
        p.y + halfS > obs.y &&
        p.y - halfS < obs.y + obs.height;

      if (isIntersecting && !p.isInvulnerable) {
        // Now determine if Jump/Crawl bypasses or crashes!
        let crash = false;

        if (obs.type === ObstacleType.SPIKES || obs.type === ObstacleType.LASER_BEAM) {
          // GROUND TRAP: Safe if Jumping high enough, highly fatal if crawling or normal walking
          if (p.zHeight > 8) {
            crash = false; // Leaped over safely!
          } else {
            crash = true; // Slam!
          }
        } 
        else if (obs.type === ObstacleType.HANGING_WIRES || obs.type === ObstacleType.STEAM_PIPE) {
          // OVERHEAD TRAP: Safe if crawling under, crash if jumping or normal walking
          if (p.isCrawling && p.zHeight === 0) {
            crash = false; // Squeezed under safely!
          } else {
            crash = true; // Shock/Scald!
          }
        }

        if (crash) {
          // FATAL! Instantly drains current HP to 0 and trigger a life lose
          soundManager.playSFX("hit");
          shakeIntensity.current = 15;
          
          p.health = 0;
          setPlayerHP(0);
          playerHPRef.current = 0;
          
          handleLoseLife();
        }
      }
    });

    // 5. Enemies update (AI chasing & patrol paths)
    enemies.current.forEach((enemy) => {
      if (enemy.health <= 0) return;

      if (enemy.invulnerableTick > 0) enemy.invulnerableTick--;

      // Patrol movement
      if (enemy.type === EnemyType.PATROL) {
        if (enemy.patrolAxis === "x") {
          enemy.x += enemy.speed * enemy.patrolDir;
          if (Math.abs(enemy.x - enemy.startX) >= enemy.patrolRange) {
            enemy.patrolDir *= -1;
          }
        } else {
          enemy.y += enemy.speed * enemy.patrolDir;
          if (Math.abs(enemy.y - enemy.startY) >= enemy.patrolRange) {
            enemy.patrolDir *= -1;
          }
        }
      } 
      // Chaser AI movement (target the player when they get close)
      else if (enemy.type === EnemyType.CHASER) {
        const dx = p.x - enemy.x;
        const dy = p.y - enemy.y;
        const dist = Math.sqrt(dx * dx + dy * dy);
        
        if (dist < 220) { // detection range
          const angle = Math.atan2(dy, dx);
          enemy.x += Math.cos(angle) * enemy.speed;
          enemy.y += Math.sin(angle) * enemy.speed;
          enemy.headingAngle = angle;
        } else {
          // slow walk randomly
          enemy.x += Math.sin(Date.now() / 800) * 0.4;
        }
      }
      // Shooter stationary security Turret
      else if (enemy.type === EnemyType.SHOOTER) {
        enemy.shootTick++;
        const pDx = p.x - enemy.x;
        const pDy = p.y - enemy.y;
        const pDist = Math.sqrt(pDx * pDx + pDy * pDy);

        if (pDist < 260) {
          enemy.headingAngle = Math.atan2(pDy, pDx);
          if (enemy.shootTick >= enemy.shootCooldown) {
            enemy.shootTick = 0;
            // Fire projectile directly at player
            const pAngle = enemy.headingAngle;
            projectiles.current.push({
              id: `pr-${Date.now()}-${Math.random()}`,
              x: enemy.x,
              y: enemy.y,
              vx: Math.cos(pAngle) * 4.5,
              vy: Math.sin(pAngle) * 4.5,
              size: 5,
              fromEnemy: true,
              damage: 15,
              life: 110
            });
            soundManager.playSFX("boss_shoot");
          }
        }
      }
      // FINAL BOSS Reactor Bio-Mech Overlord AI (Level 4)
      else if (enemy.type === EnemyType.BOSS) {
        enemy.shootTick++;
        
        // Random circular orbital drifting
        const tVal = Date.now() / 1500;
        enemy.x = enemy.startX + Math.sin(tVal) * 120;
        enemy.y = enemy.startY + Math.cos(tVal * 0.5) * 40;

        // Radial multi shooter
        if (enemy.shootTick >= enemy.shootCooldown) {
          enemy.shootTick = 0;
          soundManager.playSFX("boss_shoot");

          const targetAngle = Math.atan2(p.y - enemy.y, p.x - enemy.x);

          // Sprays 3 purple fireballs in spiral fan shape!
          for (let i = -1; i <= 1; i++) {
            const angle = targetAngle + (i * 0.22);
            projectiles.current.push({
              id: `pr-boss-${Date.now()}-${i}-${Math.random()}`,
              x: enemy.x,
              y: enemy.y,
              vx: Math.cos(angle) * 4.2,
              vy: Math.sin(angle) * 4.2,
              size: 7,
              fromEnemy: true,
              damage: 22,
              life: 140
            });
          }
        }
      }

      // Check player damage collision directly with active enemy orb
      const dxPlayer = enemy.x - p.x;
      const dyPlayer = enemy.y - p.y;
      const distPlayer = Math.sqrt(dxPlayer * dxPlayer + dyPlayer * dyPlayer);

      if (distPlayer < enemy.size + halfS && !p.isInvulnerable) {
        // Hit! Deduct customizable portion of HP
        const baseDmg = enemy.type === EnemyType.BOSS ? 25 : 15;
        const actualDmg = Math.round(baseDmg * targetPreset.damageMultiplier);

        p.health = Math.max(0, p.health - actualDmg);
        setPlayerHP(p.health);
        playerHPRef.current = p.health;

        p.isInvulnerable = true;
        p.invulnerableTick = 40; // 0.6 second shield

        shakeIntensity.current = 10;
        soundManager.playSFX("hit");

        visualEffects.current.push({
          x: p.x,
          y: p.y - 14,
          color: "#dc2626",
          size: 14,
          life: 0,
          maxLife: 30,
          type: "damage_num",
          text: `-${actualDmg}`
        });

        if (p.health <= 0) {
          handleLoseLife();
        }
      }
    });

    // Filter out deceased normal robots (except boss which triggers custom drops)
    const activeEnemies = enemies.current.filter((e) => {
      if (e.health <= 0) {
        // Reward score!
        const bonusPoints = Math.round((e.type === EnemyType.BOSS ? 2500 : 300) * targetPreset.scoreMultiplier);
        setScore((prev) => {
          const ns = prev + bonusPoints;
          scoreRef.current = ns;
          return ns;
        });

        // Spawn key on Boss death!
        if (e.type === EnemyType.BOSS) {
          // Drops large hidden golden access key exactly where he disintegrated
          lData.keyX = e.x;
          lData.keyY = e.y;
          soundManager.playSFX("powerup");
          
          visualEffects.current.push({
            x: e.x,
            y: e.y,
            color: "#fbbf24",
            size: 40,
            life: 0,
            maxLife: 60,
            type: "explosion"
          });
        } else {
          // standard explosion sparks
          soundManager.playSFX("enemy_die");
          visualEffects.current.push({
            x: e.x,
            y: e.y,
            color: "#f59e0b",
            size: 24,
            life: 0,
            maxLife: 20,
            type: "explosion"
          });
        }
        return false;
      }
      return true;
    });
    enemies.current = activeEnemies;

    // 6. Projectiles update
    projectiles.current.forEach((proj) => {
      proj.x += proj.vx;
      proj.y += proj.vy;
      proj.life--;

      // Hit player check
      if (proj.fromEnemy && !p.isInvulnerable) {
        const pdx = proj.x - p.x;
        const pdy = proj.y - p.y;
        const dist = Math.sqrt(pdx*pdx + pdy*pdy);

        if (dist < proj.size + halfS) {
          // Hit player!
          proj.life = 0; // destroy projectile
          const pDmg = Math.round(proj.damage * targetPreset.damageMultiplier);
          p.health = Math.max(0, p.health - pDmg);
          setPlayerHP(p.health);
          playerHPRef.current = p.health;

          p.isInvulnerable = true;
          p.invulnerableTick = 30;

          shakeIntensity.current = 8;
          soundManager.playSFX("hit");

          visualEffects.current.push({
            x: p.x,
            y: p.y - 12,
            color: "#dc2626",
            size: 13,
            life: 0,
            maxLife: 25,
            type: "damage_num",
            text: `-${pDmg}`
          });

          if (p.health <= 0) {
            handleLoseLife();
          }
        }
      }
    });
    projectiles.current = projectiles.current.filter((pr) => pr.life > 0);

    // 7. Power-ups collection check
    powerups.current.forEach((pw) => {
      const dx = pw.x - p.x;
      const dy = pw.y - p.y;
      const dist = Math.sqrt(dx*dx + dy*dy);

      if (dist < pw.size + halfS) {
        // Collect!
        if (pw.type === PowerUpType.HEALTH_PACK) {
          // Restore 40% health
          const healAmount = Math.round(p.maxHealth * 0.4);
          p.health = Math.min(p.maxHealth, p.health + healAmount);
          setPlayerHP(p.health);
          playerHPRef.current = p.health;

          soundManager.playSFX("powerup");
          visualEffects.current.push({
            x: pw.x,
            y: pw.y - 10,
            color: "#10b981",
            size: 14,
            life: 0,
            maxLife: 30,
            type: "heal_num",
            text: `+${healAmount} HP`
          });
        } 
        else if (pw.type === PowerUpType.DIAMOND) {
          // Score Diamond gems!
          const pts = Math.round(500 * targetPreset.scoreMultiplier);
          setScore((prev) => {
            const ns = prev + pts;
            scoreRef.current = ns;
            return ns;
          });
          soundManager.playSFX("key");

          visualEffects.current.push({
            x: pw.x,
            y: pw.y,
            color: "#fbbf24",
            size: 20,
            life: 0,
            maxLife: 20,
            type: "sparkle"
          });
        } 
        else if (pw.type === PowerUpType.ENERGY_SHIELD) {
          // Grant invulnerability ticks & speed briefly!
          p.isInvulnerable = true;
          p.invulnerableTick = 120; // 2 full seconds shield protection
          
          const pts = Math.round(200 * targetPreset.scoreMultiplier);
          setScore((prev) => {
            const ns = prev + pts;
            scoreRef.current = ns;
            return ns;
          });

          soundManager.playSFX("powerup");
          visualEffects.current.push({
            x: pw.x,
            y: pw.y - 10,
            color: "#3b82f6",
            size: 13,
            life: 0,
            maxLife: 30,
            type: "heal_num",
            text: "SHIELD PROTECT!"
          });
        }
        
        pw.id = "deleted"; // mark
      }
    });
    powerups.current = powerups.current.filter((pw) => pw.id !== "deleted");

    // Periodic procedual random spawning of powerups to restore health periodically!
    powerupSpawnTick.current++;
    if (powerupSpawnTick.current > 450) { // spawn every 7.5 seconds
      powerupSpawnTick.current = 0;
      
      // Select a random walk corridor cell in the active map and drop a Health cell!
      let safetyTries = 0;
      let randXIdx = 10;
      let randYIdx = 10;

      while (safetyTries < 15) {
        randXIdx = Math.floor(Math.random() * 28) + 2;
        randYIdx = Math.floor(Math.random() * 16) + 2;
        if (grid[randYIdx] && grid[randYIdx][randXIdx] === 0) {
          break; // found walkable space!
        }
        safetyTries++;
      }

      const spawnX = randXIdx * 32 + 16;
      const spawnY = randYIdx * 32 + 16;
      const isHealth = Math.random() > 0.45;

      powerups.current.push({
        id: `spawned-pw-${Date.now()}`,
        type: isHealth ? PowerUpType.HEALTH_PACK : PowerUpType.DIAMOND,
        x: spawnX,
        y: spawnY,
        size: isHealth ? 14 : 12,
        pulseSpeed: 0.04,
        pulseVal: 0
      });
    }

    // 8. Key Collection check!
    // Check if player walks close to the Key coordinate
    const dxKey = p.x - lData.keyX;
    const dyKey = p.y - lData.keyY;
    const distKey = Math.sqrt(dxKey*dxKey + dyKey*dyKey);

    // If level 4, key is hidden until the boss is slain! Check if boss still lives.
    const hasBossAlive = levelRef.current === 4 && enemies.current.some(e => e.type === EnemyType.BOSS);

    if (distKey < p.size + 16 && !hasKeyRef.current && !hasBossAlive) {
      setHasKey(true);
      hasKeyRef.current = true;
      soundManager.playSFX("key");

      visualEffects.current.push({
        x: lData.keyX,
        y: lData.keyY,
        color: "#fbbf24",
        size: 35,
        life: 0,
        maxLife: 40,
        type: "sparkle"
      });

      // Award bonus key find points!
      const bonusKey = Math.round(1000 * targetPreset.scoreMultiplier);
      setScore((prev) => {
        const ns = prev + bonusKey;
        scoreRef.current = ns;
        return ns;
      });
    }

    // 9. Door Unlock & Level Exit bulkway check!
    // Check if player is near Door coordinate
    const dxDoor = p.x - lData.doorX;
    const dyDoor = p.y - lData.doorY;
    const distDoor = Math.sqrt(dxDoor*dxDoor + dyDoor*dyDoor); // approximate box reach

    if (hasKeyRef.current) {
      if (levelRef.current === 4) {
        // If they approach the door with the final key: open the chest/cargo box!
        if (distDoor < p.size + 42) {
          if (!isChestOpenRef.current) {
            isChestOpenRef.current = true;
            trophySpawnedRef.current = true;
            soundManager.playSFX("powerup");
            
            // Add visual cue
            visualEffects.current.push({
              x: lData.doorX,
              y: lData.doorY,
              color: "#3b82f6",
              size: 20,
              life: 0,
              maxLife: 60,
              type: "heal_num",
              text: "GATE SYSTEM ALIGNED!"
            });

            visualEffects.current.push({
              x: lData.chestX || 864,
              y: lData.chestY || 530,
              color: "#60a5fa",
              size: 25,
              life: 0,
              maxLife: 80,
              type: "heal_num",
              text: "TROPHY RELEASED AT VAULT!"
            });
          }
        }

        // Check if player goes to the chest to claim the trophy
        if (trophySpawnedRef.current && !trophyCollectedRef.current) {
          const dxChest = p.x - (lData.chestX || 864);
          const dyChest = p.y - (lData.chestY || 530);
          const distChest = Math.sqrt(dxChest*dxChest + dyChest*dyChest);

          if (distChest < p.size + 30) {
            trophyCollectedRef.current = true;
            soundManager.playSFX("powerup");
            
            // Award high bonus score 
            const victoryBonus = 5000;
            setScore((prev) => {
              const ns = prev + victoryBonus;
              scoreRef.current = ns;
              return ns;
            });

            visualEffects.current.push({
              x: p.x,
              y: p.y,
              color: "#60a5fa",
              size: 30,
              life: 0,
              maxLife: 60,
              type: "heal_num",
              text: "+5000 STAR TROPHY CLAIMED!"
            });

            // Delayed victory trigger for cool sound & float effect feel
            setTimeout(() => {
              handleVictory();
            }, 600);
          }
        }
      } else {
        if (distDoor < p.size + 24) {
          // Advance to next level!
          soundManager.playSFX("powerup");
          const nextLvl = levelRef.current + 1;
          setLevel(nextLvl);
          levelRef.current = nextLvl;
          loadLevel(nextLvl);
        }
      }
    }

    // 10. Update weather particles & floating labels
    const pCountLimit = weatherTypeRef.current === WeatherType.CLEAR ? 0 : 45;
    if (particles.current.length < pCountLimit) {
      // Spawn new particles
      const wt = weatherTypeRef.current;
      let vx = (Math.random() - 0.5) * 1.5;
      let vy = 1.0;
      let color = "rgba(255, 255, 255, 0.4)";
      let size = Math.random() * 3 + 1;

      if (wt === WeatherType.COSMIC_SPARKS) {
        vx = (Math.random() - 0.3) * 2;
        vy = (Math.random() - 0.5) * 1.2;
        color = `rgba(249, 115, 22, ${Math.random() * 0.5 + 0.3})`;
        size = Math.random() * 4 + 1.5;
      } else if (wt === WeatherType.SOLAR_RAIN) {
        vx = -1.5;
        vy = 6.5; // fast slanting rain drops
        color = "rgba(16, 185, 129, 0.6)"; 
        size = 1.5;
      } else if (wt === WeatherType.NEBULA_DAMP) {
        vx = -0.5;
        vy = (Math.random() - 0.5) * 0.4;
        color = `rgba(236, 72, 153, ${Math.random() * 0.15 + 0.05})`; // thick fog cells
        size = Math.random() * 45 + 15;
      } else if (wt === WeatherType.VOID_SNOW) {
        vx = -0.8;
        vy = 1.8;
        color = "rgba(255, 255, 255, 0.65)";
        size = Math.random() * 3.5 + 1;
      }

      particles.current.push({
        x: Math.random() * lData.width,
        y: -10, // from top
        size,
        vx,
        vy,
        color,
        alpha: 1,
        life: 0,
        maxLife: 200
      });
    }

    // Tick Weather particles
    particles.current.forEach((part) => {
      part.x += part.vx;
      part.y += part.vy;
      part.life++;
      
      // If drifts beyond bottom floor, wrap to top
      if (part.y > lData.height) {
        part.y = -5;
        part.x = Math.random() * lData.width;
      }
    });

    // Tick visual floaters
    visualEffects.current.forEach((eff) => {
      eff.life++;
      if (eff.type === "damage_num" || eff.type === "heal_num") {
        eff.y -= 0.6; // rise upwards
      }
    });
    visualEffects.current = visualEffects.current.filter((eff) => eff.life < eff.maxLife);

    // 11. Screen shake reduction
    if (shakeIntensity.current > 0) {
      shakeIntensity.current *= 0.88;
      if (shakeIntensity.current < 0.2) shakeIntensity.current = 0;
    }

    // 12. Camera Viewport Tracking
    // Center smoothly around player
    const targetCamX = p.x - (canvasRef.current?.width || 0) / 2;
    const targetCamY = p.y - (canvasRef.current?.height || 0) / 2;

    // Damp camera movement
    viewport.current.x += (targetCamX - viewport.current.x) * 0.1;
    viewport.current.y += (targetCamY - viewport.current.y) * 0.1;

    // Clamp camera within map coordinates
    viewport.current.x = Math.max(0, Math.min(lData.width - (canvasRef.current?.width || 0), viewport.current.x));
    viewport.current.y = Math.max(0, Math.min(lData.height - (canvasRef.current?.height || 0), viewport.current.y));
  };

  const handleLoseLife = () => {
    const p = player.current;
    
    // Decrease lives
    const nextLives = Math.max(0, p.lives - 1);
    p.lives = nextLives;
    setLives(nextLives);
    livesRef.current = nextLives;

    if (nextLives <= 0) {
      // Trigger Game Over!
      setGameState("GAMEOVER");
      gameStateRef.current = "GAMEOVER";
      soundManager.stopMusic();
      soundManager.startMusic("gameover");
    } else {
      // Give partial heal and respawn at level start
      p.health = p.maxHealth;
      setPlayerHP(p.maxHealth);
      playerHPRef.current = p.maxHealth;

      const lData = levelDataRef.current;
      p.x = lData.startX;
      p.y = lData.startY;
      p.isJumping = false;
      p.isCrawling = false;
      p.zHeight = 0;

      // Provide temporary protection
      p.isInvulnerable = true;
      p.invulnerableTick = 90; // 1.5 seconds invul tag
    }
  };

  const handleVictory = () => {
    setGameState("VICTORY");
    gameStateRef.current = "VICTORY";
    soundManager.stopMusic();
    soundManager.startMusic("victory");
    
    // Trigger sparkling win visuals
    shakeIntensity.current = 25;
  };

  // Submit highscore data to local storage safely
  const handleSubmitScore = () => {
    if (!playerName.trim()) return;

    const newEntry = {
      id: `${Date.now()}-${Math.floor(Math.random() * 1000)}`,
      name: playerName.trim(),
      score: score,
      level: level,
      difficulty: difficulty,
      date: new Date().toISOString().split("T")[0]
    };

    try {
      const raw = localStorage.getItem("space_diamond_quest_leaderboard");
      let currentRecords = [];
      if (raw) {
        currentRecords = JSON.parse(raw);
      }
      currentRecords.push(newEntry);
      // Sort and truncate to top 20
      currentRecords.sort((a: any, b: any) => b.score - a.score);
      localStorage.setItem("space_diamond_quest_leaderboard", JSON.stringify(currentRecords.slice(0, 20)));
      setScoreSaved(true);
      soundManager.playSFX("key");
    } catch (e) {
      console.error("Failed saving highscore entry.", e);
    }
  };

  // Main Canvas Rendering Flow
  const renderGraphics = () => {
    const canvas = canvasRef.current;
    if (!canvas) return;
    const ctx = canvas.getContext("2d");
    if (!ctx) return;

    const lData = levelDataRef.current;
    const tileW = 32;
    const tileH = 32;
    const p = player.current;

    // Apply screen shake vectors
    let shakeX = 0;
    let shakeY = 0;
    if (settings.screenShake && shakeIntensity.current > 0) {
      shakeX = (Math.random() - 0.5) * shakeIntensity.current;
      shakeY = (Math.random() - 0.5) * shakeIntensity.current;
    }

    ctx.save();
    ctx.translate(shakeX, shakeY);

    // Clear Canvas
    ctx.fillStyle = "#0b1329"; // Dark space backdrop
    ctx.fillRect(0, 0, canvas.width, canvas.height);

    // Drawing viewport offsets
    const camX = viewport.current.x;
    const camY = viewport.current.y;

    // 1. Draw Grid Floor Plating and Walls
    const startCol = Math.max(0, Math.floor(camX / tileW));
    const endCol = Math.min(32, Math.ceil((camX + canvas.width) / tileW));
    const startRow = Math.max(0, Math.floor(camY / tileH));
    const endRow = Math.min(20, Math.ceil((camY + canvas.height) / tileH));

    for (let row = startRow; row < endRow; row++) {
      for (let col = startCol; col < endCol; col++) {
        const val = lData.grid[row][col];
        const tx = col * tileW - camX;
        const ty = row * tileH - camY;

        if (val === 0) {
          // Navigable Spaceship Floor: Dark plate tile with subtle grid joints
          ctx.fillStyle = "#1e293b";
          ctx.fillRect(tx, ty, tileW, tileH);
          ctx.strokeStyle = "#111827";
          ctx.lineWidth = 1;
          ctx.strokeRect(tx, ty, tileW, tileH);
          
          // Draw little rivets in corners of plates for extra retro charm
          ctx.fillStyle = "#334155";
          ctx.fillRect(tx + 2, ty + 2, 2, 2);
          ctx.fillRect(tx + tileW - 4, ty + 2, 2, 2);
          ctx.fillRect(tx + 2, ty + tileH - 4, 2, 2);
          ctx.fillRect(tx + tileW - 4, ty + tileH - 4, 2, 2);
        } 
        else if (val === 1) {
          // Solid Hull Wall: High contrast blue/slate metal wall blocks
          ctx.fillStyle = "#3b4f6e";
          ctx.fillRect(tx, ty, tileW, tileH);
          
          // Wall bevel highlight
          ctx.fillStyle = "#4a6288";
          ctx.fillRect(tx, ty, tileW, 4);
          ctx.fillRect(tx, ty, 4, tileH);
          
          // Outer border shadow
          ctx.fillStyle = "#223147";
          ctx.fillRect(tx, ty + tileH - 4, tileW, 4);
          ctx.fillRect(tx + tileW - 4, ty, 4, tileH);
        } 
        else if (val === 2) {
          // Solid Machine Terminal: Bouncing servers with blinking nodes
          ctx.fillStyle = "#111827";
          ctx.fillRect(tx, ty, tileW, tileH);
          
          // Tech wiring decoration
          ctx.strokeStyle = "#4b5563";
          ctx.lineWidth = 2;
          ctx.strokeRect(tx + 4, ty + 4, tileW - 8, tileH - 8);

          // LED blinks procedural
          const blink = (Date.now() + (row * 300) + (col * 500)) % 1000 > 500;
          ctx.fillStyle = blink ? "#ef4444" : "#10b981";
          ctx.fillRect(tx + 10, ty + 10, 4, 4);
          ctx.fillStyle = blink ? "#3b82f6" : "#eab308";
          ctx.fillRect(tx + 18, ty + 18, 4, 4);
        }
      }
    }

    // 2. Room Floating Title Banners (Like Among Us layout)
    ctx.font = "bold 13px 'JetBrains Mono', monospace";
    ctx.textAlign = "center";
    ctx.textBaseline = "middle";
    lData.rooms.forEach((rm) => {
      // Find room visual center
      const rx = (rm.x + rm.w / 2) * tileW - camX;
      const ry = (rm.y + rm.h / 2) * tileH - camY;
      
      // softly draw the room label only if on screen
      if (rx > -100 && rx < canvas.width + 100 && ry > -50 && ry < canvas.height + 50) {
        ctx.fillStyle = "rgba(148, 163, 184, 0.22)";
        ctx.fillText(rm.name.toUpperCase(), rx, ry);
      }
    });

    // 3. Draw Gate & Bulkway Door
    const gateX = lData.doorX - camX;
    const gateY = lData.doorY - camY;
    ctx.fillStyle = hasKeyRef.current ? "#10b981" : "#ef4444";
    ctx.fillRect(gateX - 16, gateY - 24, 32, 48);
    // Draw lock indicator overlay
    ctx.strokeStyle = "#ffffff";
    ctx.lineWidth = 2;
    ctx.strokeRect(gateX - 12, gateY - 18, 24, 36);
    
    // Draw gate lines
    ctx.fillStyle = "#374151";
    ctx.fillRect(gateX - 10, gateY - 4, 20, 8);
    ctx.fillStyle = "#ffffff";
    ctx.font = "8px sans-serif";
    ctx.fillText(hasKeyRef.current ? "OPEN" : "LOCK", gateX, gateY - 30);

    // If level 4 is active: draw the Golden Cargo Chest too!
    if (levelRef.current === 4) {
      const chestX = (lData.chestX || 864) - camX;
      const chestY = (lData.chestY || 530) - camY;
      
      const isOpen = isChestOpenRef.current;
      
      if (isOpen) {
        // Draw bottom box part of open chest
        ctx.fillStyle = "#fbbf24"; // golden box base
        ctx.fillRect(chestX - 16, chestY, 32, 12);
        ctx.strokeStyle = "#b45309";
        ctx.lineWidth = 2;
        ctx.strokeRect(chestX - 16, chestY, 32, 12);
        
        // Draw the inside glowing cyan/blue interior space
        ctx.fillStyle = "#3b82f6";
        ctx.fillRect(chestX - 12, chestY - 4, 24, 6);
        
        // Draw lid tipped open backwards/upwards
        ctx.fillStyle = "#f59e0b"; // golden lid
        ctx.fillRect(chestX - 16, chestY - 12, 32, 8);
        ctx.strokeStyle = "#b45309";
        ctx.lineWidth = 2;
        ctx.strokeRect(chestX - 16, chestY - 12, 32, 8);
        
        // Sparkle indicators
        ctx.fillStyle = "#93c5fd";
        if (Date.now() % 400 > 200) {
          ctx.fillRect(chestX - 8, chestY - 18, 3, 3);
          ctx.fillRect(chestX + 6, chestY - 14, 3, 3);
        }
      } else {
        // Closed chest (original layout)
        ctx.fillStyle = "#fbbf24"; // golden case
        ctx.fillRect(chestX - 16, chestY - 12, 32, 24);
        ctx.strokeStyle = "#b45309";
        ctx.lineWidth = 2;
        ctx.strokeRect(chestX - 16, chestY - 12, 32, 24);
        
        // Lock latch
        ctx.fillStyle = "#ef4444";
        ctx.fillRect(chestX - 4, chestY, 8, 8);
        
        // closed subtle sparkle
        ctx.fillStyle = "#ffffff";
        if (Date.now() % 600 > 300) {
          ctx.fillRect(chestX - 12, chestY - 16, 4, 4);
          ctx.fillRect(chestX + 10, chestY + 6, 2, 2);
        }
      }

      // Draw the beautiful floating blue star trophy!
      if (trophySpawnedRef.current && !trophyCollectedRef.current) {
        // Draw a shiny blue trophy floating near the chest!
        const tBounce = Math.sin(Date.now() / 150) * 6;
        const ty = chestY - 18 + tBounce; // float above the chest
        
        ctx.save();
        ctx.translate(chestX, ty);
        
        // Draw beautiful 8-bit blue trophy/cups/star!
        ctx.fillStyle = "#3b82f6"; // primary shiny blue
        ctx.strokeStyle = "#93c5fd"; // light blue border Highlight
        ctx.lineWidth = 1.5;
        
        // Trophy bowl shape
        ctx.beginPath();
        ctx.moveTo(-10, -12);
        ctx.lineTo(10, -12);
        ctx.lineTo(8, -2);
        ctx.quadraticCurveTo(0, 4, -8, -2);
        ctx.closePath();
        ctx.fill();
        ctx.stroke();
        
        // Trophy stem
        ctx.fillStyle = "#1d4ed8"; // deep blue
        ctx.fillRect(-2, 4, 4, 8);
        
        // Trophy base
        ctx.fillStyle = "#3b82f6";
        ctx.fillRect(-8, 12, 16, 4);
        ctx.strokeRect(-8, 12, 16, 4);
        
        // Trophy handles
        ctx.strokeStyle = "#60a5fa";
        ctx.lineWidth = 2;
        ctx.beginPath();
        // Left handle
        ctx.arc(-10, -7, 4, Math.PI * 1.5, Math.PI * 0.5, true);
        ctx.stroke();
        // Right handle
        ctx.beginPath();
        ctx.arc(10, -7, 4, Math.PI * 1.5, Math.PI * 0.5, false);
        ctx.stroke();
        
        // Glowing spark/star on trophy
        ctx.fillStyle = "#ffffff";
        ctx.beginPath();
        ctx.arc(0, -6, 2, 0, Math.PI * 2);
        ctx.fill();
        
        ctx.restore();
      }
    }

    // 4. Draw Space Key
    const bossIsStillAlive = levelRef.current === 4 && enemies.current.some(e => e.type === EnemyType.BOSS);
    if (!hasKeyRef.current && !bossIsStillAlive) {
      const kX = lData.keyX - camX;
      const kY = lData.keyY - camY;

      ctx.save();
      // key subtle hover bounce
      const kb = Math.sin(Date.now() / 150) * 4;
      ctx.translate(kX, kY + kb);

      // Render realistic 8-bit visual key
      ctx.fillStyle = "#fbbf24";
      ctx.strokeStyle = "#d97706";
      ctx.lineWidth = 1.5;
      
      // Loop loop top of key
      ctx.beginPath();
      ctx.arc(0, -6, 7, 0, Math.PI * 2);
      ctx.stroke();
      ctx.fill();

      ctx.fillStyle = "#1e293b"; // cutout slot inside circle
      ctx.beginPath();
      ctx.arc(0, -6, 3, 0, Math.PI * 2);
      ctx.fill();

      // Shaft of key
      ctx.fillStyle = "#fbbf24";
      ctx.fillRect(-2, 0, 4, 12);
      // Key teeth teeth
      ctx.fillRect(2, 6, 4, 3);
      ctx.fillRect(2, 10, 4, 3);

      ctx.restore();
    }

    // 5. Draw Obstacles (Spikes, Lasers, Wires, Steam)
    obstacles.current.forEach((obs) => {
      const ox = obs.x - camX;
      const oy = obs.y - camY;

      if (obs.type === ObstacleType.SPIKES) {
        // Red steel spikes
        ctx.fillStyle = obs.active ? "#dc2626" : "#64748b";
        ctx.beginPath();
        ctx.moveTo(ox, oy + obs.height);
        ctx.lineTo(ox + obs.width / 2, oy);
        ctx.lineTo(ox + obs.width, oy + obs.height);
        ctx.closePath();
        ctx.fill();

        // draw metal floor base
        ctx.fillStyle = "#334155";
        ctx.fillRect(ox, oy + obs.height - 4, obs.width, 4);
      } 
      else if (obs.type === ObstacleType.LASER_BEAM) {
        // Moving glow horizontal/vertical beams
        if (obs.active) {
          ctx.fillStyle = "rgba(236, 72, 153, 0.2)";
          ctx.fillRect(ox, oy, obs.width, obs.height);

          // Center direct laser beam core line
          ctx.strokeStyle = "#ffffff";
          ctx.lineWidth = 3;
          ctx.beginPath();
          if (obs.width > obs.height) { // horizontal laser core
            ctx.moveTo(ox, oy + obs.height/2);
            ctx.lineTo(ox + obs.width, oy + obs.height/2);
          } else { // vertical laser core
            ctx.moveTo(ox + obs.width/2, oy);
            ctx.lineTo(ox + obs.width/2, oy + obs.height);
          }
          ctx.stroke();

          // laser pink boundaries
          ctx.strokeStyle = "#ec4899";
          ctx.lineWidth = 1.5;
          ctx.strokeRect(ox, oy, obs.width, obs.height);
        }
      } 
      else if (obs.type === ObstacleType.HANGING_WIRES) {
        // Overhead sparking yellow wire lines
        ctx.strokeStyle = "#eab308";
        ctx.lineWidth = 3;
        ctx.beginPath();
        ctx.moveTo(ox + obs.width/2, oy);
        // wire curvature
        ctx.quadraticCurveTo(ox + obs.width/2 - 8, oy + obs.height/2, ox + obs.width/2 + 4, oy + obs.height);
        ctx.stroke();

        // ceiling mounting box
        ctx.fillStyle = "#4b5563";
        ctx.fillRect(ox + obs.width/2 - 6, oy, 12, 6);

        // draw spark particles at bottom
        if (Date.now() % 400 > 250) {
          ctx.fillStyle = "#dc2626";
          ctx.fillRect(ox + obs.width/2 + Math.random() * 8 - 4, oy + obs.height - Math.random() * 4, 3, 3);
        }
      } 
      else if (obs.type === ObstacleType.STEAM_PIPE) {
        // Cyan-colored overhead steam leaks
        ctx.fillStyle = "#334155";
        ctx.fillRect(ox, oy, obs.width, 8); // steel horizontal pipe

        // steam burst procedural
        const exhaust = (Date.now() / 4) % 180;
        ctx.fillStyle = "rgba(6, 182, 212, 0.15)";
        ctx.beginPath();
        ctx.arc(ox + obs.width/2, oy + 8, exhaust * 0.18, 0, Math.PI * 2);
        ctx.fill();
        ctx.fillStyle = "rgba(6, 182, 212, 0.45)";
        ctx.fillRect(ox + obs.width/2 - 3, oy + 8, 6, 12); // nozzle
      }
    });

    // 6. Draw PowerUps (Health Cell, Diamond, Shield)
    powerups.current.forEach((pw) => {
      const px = pw.x - camX;
      const py = pw.y - camY;
      pw.pulseVal += pw.pulseSpeed;

      const sizeScale = pw.size + Math.sin(pw.pulseVal) * 2;

      ctx.save();
      ctx.translate(px, py);

      if (pw.type === PowerUpType.HEALTH_PACK) {
        // Red/Green cross medkit
        ctx.fillStyle = "#ffffff";
        ctx.fillRect(-sizeScale, -sizeScale, sizeScale*2, sizeScale*2);
        ctx.fillStyle = "#10b981"; // green cross
        ctx.fillRect(-sizeScale*0.6, -sizeScale*0.2, sizeScale*1.2, sizeScale*0.4);
        ctx.fillRect(-sizeScale*0.2, -sizeScale*0.6, sizeScale*0.4, sizeScale*1.2);
      } 
      else if (pw.type === PowerUpType.DIAMOND) {
        // Spinning golden crystal diamond
        ctx.fillStyle = "#f59e0b";
        ctx.strokeStyle = "#ffffff";
        ctx.lineWidth = 1;
        ctx.beginPath();
        ctx.moveTo(0, -sizeScale);
        ctx.lineTo(sizeScale*0.7, 0);
        ctx.lineTo(0, sizeScale);
        ctx.lineTo(-sizeScale*0.7, 0);
        ctx.closePath();
        ctx.fill();
        ctx.stroke();
      } 
      else if (pw.type === PowerUpType.ENERGY_SHIELD) {
        // Glowing blue orb
        ctx.fillStyle = "rgba(59, 130, 246, 0.2)";
        ctx.beginPath();
        ctx.arc(0, 0, sizeScale * 1.3, 0, Math.PI*2);
        ctx.fill();
        ctx.strokeStyle = "#3b82f6";
        ctx.lineWidth = 2;
        ctx.stroke();
        ctx.fillStyle = "#ffffff";
        ctx.fillRect(-4, -4, 8, 8);
      }

      ctx.restore();
    });

    // 7. Draw Projectiles
    projectiles.current.forEach((proj) => {
      const prx = proj.x - camX;
      const pry = proj.y - camY;
      ctx.fillStyle = proj.fromEnemy ? "#c084fc" : "#eab308";
      ctx.beginPath();
      ctx.arc(prx, pry, proj.size, 0, Math.PI*2);
      ctx.fill();
    });

    // 8. Draw Security Drones / Enemies
    enemies.current.forEach((enemy) => {
      const ex = enemy.x - camX;
      const ey = enemy.y - camY;

      ctx.save();
      ctx.translate(ex, ey);

      if (enemy.invulnerableTick > 0 && Date.now() % 100 > 50) {
        ctx.restore();
        return; // blinking when wounded
      }

      if (enemy.type === EnemyType.PATROL) {
        // Hovering amber droid: glowing eye, small orbit rings
        ctx.fillStyle = enemy.color;
        ctx.beginPath();
        ctx.arc(0, -3, enemy.size, 0, Math.PI*2);
        ctx.fill();

        // Glowing cyan scanner sensor lens
        ctx.fillStyle = "#06b6d4";
        ctx.beginPath();
        ctx.arc(enemy.patrolDir * 6, -3, 3, 0, Math.PI*2);
        ctx.fill();

        // hover shadow
        ctx.fillStyle = "rgba(0,0,0,0.35)";
        ctx.beginPath();
        ctx.ellipse(0, enemy.size, enemy.size * 0.7, 3, 0, 0, Math.PI*2);
        ctx.fill();
      } 
      else if (enemy.type === EnemyType.CHASER) {
        // Red spider bug droid: multiple moving legs
        ctx.fillStyle = enemy.color;
        
        ctx.beginPath();
        ctx.arc(0, 0, enemy.size * 0.9, 0, Math.PI*2);
        ctx.fill();

        // Crab spider legs drawing
        ctx.strokeStyle = "#7f1d1d";
        ctx.lineWidth = 2.5;
        const legSway = Math.sin(Date.now() / 90) * 6;
        for (let i = -1; i <= 1; i += 2) {
          ctx.beginPath();
          ctx.moveTo(0, 0);
          ctx.lineTo(i * (enemy.size + 4), legSway);
          ctx.lineTo(i * (enemy.size + 8), 10);
          ctx.stroke();
        }

        // Angry yellow optical sensor
        ctx.fillStyle = "#eab308";
        ctx.beginPath();
        ctx.arc(Math.cos(enemy.headingAngle) * 5, Math.sin(enemy.headingAngle) * 5, 4, 0, Math.PI*2);
        ctx.fill();
      } 
      else if (enemy.type === EnemyType.SHOOTER) {
        // Purple turret pillar
        ctx.fillStyle = "#4c1d95";
        ctx.fillRect(-enemy.size, 0, enemy.size*2, enemy.size*1.3); // heavy base
        
        ctx.fillStyle = enemy.color;
        ctx.beginPath();
        ctx.arc(0, -5, enemy.size*0.75, 0, Math.PI*2);
        ctx.fill();

        // Gun barrel
        ctx.strokeStyle = "#ffffff";
        ctx.lineWidth = 4;
        ctx.beginPath();
        ctx.moveTo(0, -5);
        ctx.lineTo(Math.cos(enemy.headingAngle) * 16, -5 + Math.sin(enemy.headingAngle) * 16);
        ctx.stroke();
      } 
      else if (enemy.type === EnemyType.BOSS) {
        // Giant Overlord Mech core: heavy reactor frame
        const oscShield = Math.sin(Date.now() / 200) * 5;
        ctx.strokeStyle = "rgba(224, 30, 30, 0.4)";
        ctx.lineWidth = 4;
        ctx.beginPath();
        ctx.arc(0, 0, enemy.size + 14 + oscShield, 0, Math.PI*2);
        ctx.stroke();

        ctx.fillStyle = enemy.color;
        ctx.beginPath();
        ctx.arc(0, 0, enemy.size, 0, Math.PI*2);
        ctx.fill();

        // Blinking master lens
        ctx.fillStyle = Date.now() % 300 > 150 ? "#ffffff" : "#a855f7";
        ctx.beginPath();
        ctx.arc(0, -6, 8, 0, Math.PI*2);
        ctx.fill();

        // Draw Boss life rating overlay bar directly above
        const barW = 60;
        const healthRatio = enemy.health / enemy.maxHealth;
        ctx.fillStyle = "#374151";
        ctx.fillRect(-barW/2, -enemy.size - 18, barW, 5);
        ctx.fillStyle = "#dc2626";
        ctx.fillRect(-barW/2, -enemy.size - 18, barW * healthRatio, 5);
      }

      ctx.restore();
    });

    // 9. Draw Player Explorer (Among Us character style!)
    ctx.save();
    ctx.translate(p.x - camX, p.y - camY);

    // subtle character hop bump while moving
    const isMoving = keysPressed.current["w"] || keysPressed.current["s"] || keysPressed.current["a"] || keysPressed.current["d"];
    const characterBob = (isMoving && !p.isJumping) ? Math.abs(Math.sin(Date.now() / 110)) * 4 : 0;
    
    // Draw character drop shadow while jumping
    ctx.restore();
    if (p.zHeight > 0) {
      ctx.save();
      ctx.translate(p.x - camX, p.y - camY);
      ctx.fillStyle = "rgba(0,0,0,0.4)";
      ctx.beginPath();
      ctx.ellipse(0, p.size / 2 + 2, (p.size * 0.8) * (1 - p.zHeight/60), 3, 0, 0, Math.PI*2);
      ctx.fill();
      ctx.restore();
    }
    ctx.save();
    ctx.translate(p.x - camX, p.y - camY - p.zHeight - characterBob);

    // invulnerable flash
    let visible = true;
    if (p.isInvulnerable && Date.now() % 140 > 70) {
      visible = false;
    }

    if (visible) {
      // Determine Among Us character metrics
      let charColor = "#4f46e5"; // classic crew blue
      if (p.isCrawling) charColor = "#0284c7"; // blue lagoon flat when crawling
      if (p.isInvulnerable && !p.isCrawling) charColor = "#3b82f6";

      // Draw Crewmate Back Pack oxygen cylinder
      ctx.fillStyle = "#312e81";
      if (p.facing === "right") {
        ctx.fillRect(-p.size * 0.9, -p.size * 0.7, p.size * 0.4, p.size * 1.1);
      } else if (p.facing === "left" || p.facing === "up" || p.facing === "down") {
        ctx.fillRect(p.facing === "left" ? p.size * 0.5 : -p.size * 0.7, -p.size * 0.7, p.size * 0.4, p.size * 1.1);
      }

      // Main Capsule Body
      ctx.fillStyle = charColor;
      ctx.beginPath();
      // Round top head
      ctx.arc(0, -p.size * 0.3, p.size * 0.78, Math.PI, 0, false);
      // Leg bottom cuts
      ctx.fillRect(-p.size * 0.78, -p.size * 0.3, p.size * 1.56, p.size * 1.1);
      ctx.closePath();
      ctx.fill();

      // Separate 2 support legs at floor
      ctx.fillStyle = "#0b1329"; // background color mask
      ctx.fillRect(-p.size * 0.15, p.size * 0.4, p.size * 0.3, p.size * 0.45);

      ctx.fillStyle = charColor;
      // left leg cap
      ctx.fillRect(-p.size * 0.78, p.size * 0.6, p.size * 0.3, p.size * 0.25);
      // right leg cap
      ctx.fillRect(p.size * 0.48, p.size * 0.6, p.size * 0.3, p.size * 0.25);

      // Glasses Visor helmet (facing direction)
      ctx.fillStyle = "#93c5fd"; // glass visor
      ctx.strokeStyle = "#1e3a8a";
      ctx.lineWidth = 1.5;

      if (p.facing === "right") {
        ctx.beginPath();
        ctx.ellipse(p.size * 0.3, -p.size * 0.3, p.size * 0.45, p.size * 0.28, 0, 0, Math.PI*2);
        ctx.fill();
        ctx.stroke();
      } else if (p.facing === "left") {
        ctx.beginPath();
        ctx.ellipse(-p.size * 0.3, -p.size * 0.3, p.size * 0.45, p.size * 0.28, 0, 0, Math.PI*2);
        ctx.fill();
        ctx.stroke();
      } else if (p.facing === "down") {
        ctx.beginPath();
        ctx.ellipse(0, -p.size * 0.3, p.size * 0.55, p.size * 0.28, 0, 0, Math.PI*2);
        ctx.fill();
        ctx.stroke();
      } else if (p.facing === "up") {
        // No visor drawn when walking up (backpack is prominent)
        ctx.fillStyle = "#312e81";
        ctx.fillRect(-p.size * 0.4, -p.size * 0.4, p.size * 0.8, p.size * 0.15);
      }

      // Crawling helper squish indicator (drawn helmet ribbon)
      if (p.isCrawling) {
        ctx.fillStyle = "#06b6d4";
        ctx.fillRect(-6, -p.size * 0.7, 12, 3);
      }

      // Attack Arc blade flash sweep
      if (p.isAttacking) {
        ctx.strokeStyle = "#818cf8";
        ctx.lineWidth = 4;
        ctx.beginPath();
        const startRad = p.facing === "left" ? Math.PI*0.8 : p.facing === "right" ? -Math.PI*0.2 : p.facing === "up" ? Math.PI*1.3 : Math.PI*0.3;
        ctx.arc(0, 0, p.attackRange * 0.8, startRad, startRad + Math.PI*0.45);
        ctx.stroke();
      }
    }

    ctx.restore();

    // 10. Draw Weather particles (rain, sparkles, fog)
    particles.current.forEach((part) => {
      ctx.fillStyle = part.color;
      ctx.fillRect(part.x - camX, part.y - camY, part.size, part.size);
    });

    // 11. Draw Floating text/damage FX
    ctx.textAlign = "center";
    ctx.textBaseline = "middle";
    visualEffects.current.forEach((eff) => {
      const ex = eff.x - camX;
      const ey = eff.y - camY;

      if (eff.type === "damage_num" || eff.type === "heal_num") {
        ctx.font = `bold ${eff.size}px monospace`;
        ctx.fillStyle = eff.color;
        ctx.fillText(eff.text || "", ex, ey);
      } 
      else if (eff.type === "explosion") {
        ctx.strokeStyle = eff.color;
        ctx.lineWidth = 2;
        ctx.beginPath();
        ctx.arc(ex, ey, (eff.life / eff.maxLife) * eff.size, 0, Math.PI*2);
        ctx.stroke();
      } 
      else if (eff.type === "sparkle") {
        const rad = (eff.life / eff.maxLife) * eff.size;
        ctx.fillStyle = eff.color;
        ctx.fillRect(ex - rad/2, ey - rad/2, rad, rad);
      }
    });

    ctx.restore(); // end translations
  };

  return (
    <div className="w-full flex flex-col md:flex-row gap-6 items-start font-sans">
      {/* LEFT: Complete Action Screen & Play Canvas */}
      <div className="flex-1 w-full bg-slate-950 border-2 border-slate-700/80 rounded-2xl overflow-hidden relative shadow-2xl">
        
        {/* TOP PANEL: Dynamic Game HUD */}
        <div className="bg-slate-900 px-4 py-3 border-b-2 border-slate-800 flex justify-between items-center text-slate-100 relative z-10 self-stretch">
          
          {/* Level Info & Sector */}
          <div className="flex items-center gap-3">
            <div className="bg-indigo-600 px-2.5 py-1 rounded-lg text-xs font-mono font-bold tracking-wider shrink-0 uppercase">
              LVL {level}
            </div>
            <div>
              <div className="text-xs font-bold text-white tracking-wide">{levelDataRef.current.name}</div>
              {/* Weather tags */}
              <div className="flex items-center gap-1.5 text-[10px] font-sans font-medium text-slate-400">
                <CloudRain className="w-3 h-3 text-cyan-400" />
                Weather: <span className="text-cyan-400 font-bold font-mono tracking-wider">{weatherType.replace("_", " ")}</span>
              </div>
            </div>
          </div>

          {/* Health & Lives Bar */}
          <div className="flex flex-col items-center gap-1.5 max-w-[200px] w-full mx-2">
            <div className="flex justify-between w-full text-[10px] font-semibold text-slate-300">
              <span className="flex items-center gap-0.5"><LifeBuoy className="w-3 h-3 text-red-400 shrink-0" /> HEALTH</span>
              <span>{playerHP} HP</span>
            </div>
            {/* Green gradient Health Slot */}
            <div className="w-full h-2.5 bg-slate-950 rounded-full border border-slate-755 overflow-hidden relative">
              <div 
                className="h-full bg-gradient-to-r from-emerald-500 via-emerald-400 to-teal-400 transition-all duration-100 rounded-full"
                style={{ width: `${Math.max(0, Math.min(100, (playerHP / targetPreset.playerMaxHealth) * 100))}%` }}
              />
            </div>
            {/* Health Shield Protective flashing tag */}
            {player.current.isInvulnerable && (
              <span className="text-[9px] text-blue-400 animate-pulse font-bold tracking-wider font-mono uppercase">
                ⚙️ ACTIVE SYSTEM SHIELD ochronny
              </span>
            )}
          </div>

          {/* Key status & Score board */}
          <div className="flex items-center gap-4 text-right">
            {/* Access Key slot */}
            <div className="flex items-center gap-1.5 bg-slate-950/60 border border-slate-800/80 p-1.5 rounded-lg">
              <Key className={`w-5 h-5 transition-transform ${hasKey ? "text-yellow-400 fill-yellow-400 animate-bounce scale-110" : "text-slate-600"}`} />
              <span className={`text-[10px] font-mono font-bold ${hasKey ? "text-yellow-400" : "text-slate-500"}`}>
                {hasKey ? "ACCESS CAP" : "NO KEY"}
              </span>
            </div>

            {/* Lives Panel */}
            <div className="flex items-center gap-1">
              {Array.from({ length: 3 }).map((_, idx) => (
                <Heart 
                  key={idx} 
                  className={`w-4 h-4 shrink-0 transition-all ${idx < lives ? "text-red-500 fill-red-500" : "text-slate-700"}`} 
                />
              ))}
            </div>

            {/* Score points */}
            <div>
              <div className="text-[10px] font-bold text-slate-400 uppercase tracking-widest font-mono">Score</div>
              <div className="text-lg font-serif font-sans font-extrabold text-yellow-300 font-mono tracking-tight">{score.toLocaleString()}</div>
            </div>
          </div>
        </div>

        {/* PRIMARY GAME VIEWPORT GRAPHICS STAGE */}
        <div ref={containerRef} className="w-full relative bg-slate-950 overflow-hidden flex justify-center items-center h-[460px]">
          <canvas
            ref={canvasRef}
            width={720}
            height={460}
            className="block max-w-full shadow-inner shadow-black cursor-crosshair border border-slate-900"
          />

          {/* PAUSE POPUP SCREEN OVERLAY */}
          {gameState === "PAUSED" && (
            <div className="absolute inset-0 bg-slate-950/80 backdrop-blur-sm flex justify-center items-center z-20 transition-all">
              <div className="bg-slate-900 border-2 border-slate-700/80 rounded-xl p-6 text-center max-w-xs shadow-2xl relative">
                <button 
                  onClick={togglePause}
                  className="absolute top-3 right-3 text-slate-400 hover:text-white cursor-pointer"
                >
                  <X className="w-4 h-4" />
                </button>
                <Pause className="w-12 h-12 text-indigo-400 mx-auto mb-3 animate-pulse" />
                <h3 className="text-xl font-bold text-white mb-2 font-mono tracking-wide">SYSTEM PAUSED</h3>
                <p className="text-xs text-slate-400 mb-6 font-sans">
                  The Star Cruiser reactor is frozen. Resume your Diamond mission whenever you are ready.
                </p>

                <div className="space-y-2.5">
                  <button 
                    onClick={togglePause}
                    className="w-full bg-indigo-600 hover:bg-indigo-500 py-2.5 rounded-lg text-sm font-bold text-white tracking-widest cursor-pointer transition-all border border-indigo-400/30"
                  >
                    RESUME GAME
                  </button>
                  <button 
                    onClick={handleResetGame}
                    className="w-full bg-slate-800 hover:bg-slate-700 py-2 rounded-lg text-xs font-semibold text-slate-350 cursor-pointer transition-all border border-slate-700"
                  >
                    RESTART STAGE
                  </button>
                  <button 
                    onClick={onBackToMenu}
                    className="w-full bg-slate-900 hover:bg-slate-800 py-2 rounded-lg text-xs font-semibold text-slate-450 cursor-pointer transition-all border border-slate-800 text-slate-400"
                  >
                    ABORT TO MENU
                  </button>
                </div>
              </div>
            </div>
          )}

          {/* GAME OVER LOSE SCREEN */}
          {gameState === "GAMEOVER" && (
            <div className="absolute inset-0 bg-red-950/90 backdrop-blur-md flex justify-center items-center z-20">
              <div className="bg-slate-900 border-2 border-red-500/80 rounded-xl p-6 text-center max-w-sm shadow-2xl w-full mx-4">
                <h2 className="text-3xl font-extrabold text-red-500 tracking-wider font-sans mb-1">
                  CREWMATE ELIMINATED
                </h2>
                <div className="text-slate-400 text-xs font-mono tracking-widest uppercase mb-4">
                  Sector {level} - Final Score: <span className="text-yellow-300 font-bold">{score.toLocaleString()}</span>
                </div>

                {!scoreSaved ? (
                  <div className="bg-slate-950/80 p-4 rounded-xl border border-slate-800 mb-6 text-left">
                    <label className="block text-xs font-bold text-indigo-300 mb-2 font-sans tracking-wide uppercase">
                      🚀 PERSIST Flight Log (Leaderboard)
                    </label>
                    <input 
                      type="text"
                      maxLength={14}
                      placeholder="Your Astronaut Name"
                      value={playerName}
                      onChange={(e) => setPlayerName(e.target.value)}
                      className="w-full bg-slate-900 border border-slate-700 text-slate-100 rounded-lg px-3 py-2 text-sm focus:outline-none focus:ring-1 focus:ring-indigo-500 font-mono mb-3"
                    />
                    <button
                      onClick={handleSubmitScore}
                      disabled={!playerName.trim()}
                      className="w-full bg-indigo-600 hover:bg-indigo-500 disabled:opacity-50 text-white font-bold py-2 rounded-lg text-xs tracking-wider cursor-pointer font-sans transition-all"
                    >
                      SUBMIT SCORE
                    </button>
                  </div>
                ) : (
                  <div className="bg-emerald-950/30 text-emerald-400 border border-emerald-800/40 py-2.5 px-3 rounded-lg text-xs font-semibold mb-6">
                    ✓ Score log recorded successfully!
                  </div>
                )}

                <div className="flex gap-3">
                  <button
                    onClick={handleResetGame}
                    className="flex-1 bg-red-700 hover:bg-red-600 text-white font-bold py-3.5 rounded-lg text-xs tracking-widest transition-all cursor-pointer shadow-md shadow-red-900/30"
                  >
                    DEPLOY AGAIN
                  </button>
                  <button
                    onClick={onBackToMenu}
                    className="flex-1 bg-slate-800 hover:bg-slate-700 text-slate-300 font-bold py-3.5 rounded-lg text-xs tracking-widest transition-all cursor-pointer border border-slate-700"
                  >
                    MAIN MENU
                  </button>
                </div>
              </div>
            </div>
          )}

          {/* DYNAMIC VICTORY COMPACT SCREEN */}
          {gameState === "VICTORY" && (
            <div className="absolute inset-0 bg-indigo-950/90 backdrop-blur-md flex justify-center items-center z-20">
              <div className="bg-slate-900 border-2 border-yellow-500/80 rounded-2xl p-6 text-center max-w-md shadow-2xl w-full mx-4 relative overflow-hidden">
                {/* Visual celebratory ribbon sparks */}
                <div className="absolute top-0 left-0 w-full h-1.5 bg-gradient-to-r from-yellow-400 via-amber-500 to-indigo-500" />
                
                <Award className="w-16 h-16 text-yellow-400 mx-auto mb-3 fill-yellow-400/10 animate-bounce" />
                
                <h2 className="text-3xl font-extrabold text-transparent bg-clip-text bg-gradient-to-r from-yellow-400 to-amber-300 tracking-wider uppercase mb-1">
                  MISSION ACCOMPLISHED!
                </h2>
                <p className="text-xs text-slate-300 leading-relaxed mb-4 px-2 font-sans">
                  The Secure Vault is unlocked! Crucial spaceship parts and Diamond files saved successfully! You defeated the corrupted overseer robot.
                </p>

                <div className="bg-slate-950 px-4 py-3 rounded-xl border border-slate-800 inline-block mb-5">
                  <div className="text-[10px] text-indigo-300 tracking-widest uppercase font-semibold font-mono">GRAND TOTAL HIGHSCORE</div>
                  <div className="text-3xl font-serif font-sans font-extrabold text-yellow-300 font-mono tracking-tight">{score.toLocaleString()}</div>
                </div>

                {!scoreSaved ? (
                  <div className="bg-slate-950/80 p-4 rounded-xl border border-slate-800 mb-6 text-left max-w-sm mx-auto">
                    <label className="block text-xs font-bold text-indigo-300 mb-1.5 font-sans tracking-wide uppercase">
                      🏆 RECORD FLIGHT REGISTER log
                    </label>
                    <div className="flex gap-2">
                      <input 
                        type="text"
                        maxLength={14}
                        placeholder="Astronaut Champion Name"
                        value={playerName}
                        onChange={(e) => setPlayerName(e.target.value)}
                        className="flex-1 bg-slate-900 border border-slate-700 text-slate-100 rounded-lg px-3 py-1 text-xs focus:outline-none focus:ring-1 focus:ring-indigo-500 font-mono"
                      />
                      <button
                        onClick={handleSubmitScore}
                        disabled={!playerName.trim()}
                        className="bg-indigo-600 hover:bg-indigo-500 disabled:opacity-50 text-white font-bold px-4 py-1.5 rounded-lg text-xs tracking-wider cursor-pointer transition-all shrink-0"
                      >
                        SUBMIT
                      </button>
                    </div>
                  </div>
                ) : (
                  <div className="bg-emerald-950/30 text-emerald-400 border border-emerald-800/40 py-2.5 px-3 rounded-lg text-xs font-semibold mb-6 max-w-sm mx-auto">
                    ✓ Champ registered on the High Score Wall!
                  </div>
                )}

                <div className="flex gap-3 justify-center max-w-sm mx-auto">
                  <button
                    onClick={handleResetGame}
                    className="flex-1 bg-indigo-600 hover:bg-indigo-500 text-white font-bold py-3.5 rounded-lg text-xs tracking-wider transition-all cursor-pointer uppercase shadow-lg shadow-indigo-500/20"
                  >
                    PLAY AGAIN
                  </button>
                  <button
                    onClick={onBackToMenu}
                    className="flex-1 bg-slate-800 hover:bg-slate-705 text-slate-300 font-bold py-3.5 rounded-lg text-xs tracking-wider transition-all cursor-pointer border border-slate-700"
                  >
                    MAIN MENU
                  </button>
                </div>
              </div>
            </div>
          )}
        </div>

        {/* BOTTOM HUD ACTION SYSTEM BUTTON PANEL FOR EASY MOBILITY */}
        <div className="bg-slate-900 border-t border-slate-800 px-4 py-3 flex flex-wrap justify-between items-center gap-3 relative z-10 select-none">
          {/* Audio volume slider quick panel */}
          <div className="flex items-center gap-2">
            <button 
              onClick={() => {
                const updated = { ...settings, soundEnabled: !settings.soundEnabled };
                onUpdateSettings(updated);
                soundManager.setVolumes(updated.musicVolume, updated.sfxVolume, updated.soundEnabled);
                if (updated.soundEnabled) soundManager.startMusic(level === 4 ? "boss" : "level");
                else soundManager.stopMusic();
              }}
              className="text-indigo-400 hover:text-white transition-all cursor-pointer"
            >
              {settings.soundEnabled ? <Volume2 className="w-5 h-5" /> : <VolumeX className="w-5 h-5 text-red-400" />}
            </button>
            <div className="text-slate-400 text-xs hidden sm:block">Chiptunes Synth</div>
          </div>

          {/* ACTIVE RETRO ON-SCREEN BUTTONS */}
          <div className="flex items-center gap-2">
            {/* CRAWL (Hold or Click) */}
            <button
              onMouseDown={() => setCrawlState(true)}
              onMouseUp={() => setCrawlState(false)}
              onMouseLeave={() => setCrawlState(false)}
              onTouchStart={(e) => { e.preventDefault(); setCrawlState(true); }}
              onTouchEnd={(e) => { e.preventDefault(); setCrawlState(false); }}
              className="bg-cyan-900/60 active:bg-cyan-600/80 border border-cyan-700/80 hover:border-cyan-500/90 text-cyan-300 px-3.5 py-2 rounded-xl text-xs font-mono font-bold tracking-widest cursor-pointer transition-all uppercase flex items-center gap-1.5"
            >
              <Compass className="w-3.5 h-3.5" /> Crawl [C]
            </button>

            {/* JUMP */}
            <button
              onClick={performJump}
              className="bg-purple-900/60 active:bg-purple-600/80 border border-purple-700/80 hover:border-purple-500/90 text-purple-300 px-4 py-2 rounded-xl text-xs font-mono font-bold tracking-widest cursor-pointer transition-all uppercase flex items-center gap-1.5"
            >
              <Zap className="w-3.5 h-3.5" /> Jump [J]
            </button>

            {/* ATTACK SABRE */}
            <button
              onClick={performAttack}
              className="bg-red-900/70 active:bg-red-650/80 border border-red-700/80 hover:border-red-500/90 text-red-300 px-5 py-2.5 rounded-xl text-xs font-mono font-extrabold tracking-widest cursor-pointer transition-all uppercase flex items-center gap-1.5"
            >
              <Sword className="w-4 h-4 fill-red-300/10 shrink-0" /> ATTACK [Space]
            </button>
          </div>

          {/* Pause Resume button */}
          <button
            onClick={togglePause}
            className="bg-slate-800 hover:bg-slate-700 border border-slate-700 text-slate-300 font-bold px-3.5 py-1.5 rounded-xl text-xs font-mono cursor-pointer transition-all"
          >
            {gameState === "PAUSED" ? "PLAY" : "PAUSE [ESC]"}
          </button>
        </div>
      </div>

      {/* RIGHT SIDEBAR: QUICK STATISTICS & CAMPAIGN FLOW CARD */}
      <div className="w-full md:w-64 bg-slate-900 border border-slate-800 rounded-2xl p-5 shadow-xl text-slate-200">
        <h3 className="text-sm font-bold text-white mb-3.5 flex items-center gap-1.5 border-b border-slate-800 pb-2 font-mono uppercase">
          <TrendingUp className="w-4 h-4 text-indigo-400" /> Sector Statistics
        </h3>

        {/* Info Grid */}
        <div className="space-y-4 text-xs">
          <div>
            <div className="text-[10px] text-slate-500 font-bold font-mono uppercase mb-0.5">Preset Scale</div>
            <div className="font-semibold text-white tracking-wide uppercase font-mono">{difficulty} Mode</div>
          </div>

          <div>
            <div className="text-[10px] text-slate-500 font-bold font-mono uppercase mb-0.5">Points Multiplier</div>
            <div className="font-mono text-yellow-400 font-bold">{targetPreset.scoreMultiplier}x</div>
          </div>

          <div>
            <div className="text-[10px] text-slate-500 font-bold font-mono uppercase mb-0.5">Lethal Obstacles</div>
            <div className="text-slate-350 space-y-1 mt-1 font-sans font-normal">
              <div className="flex justify-between">
                <span>Spikes / Lasers:</span>
                <span className="text-purple-400 font-bold font-mono">JUMP</span>
              </div>
              <div className="flex justify-between">
                <span>Pipes / Wires:</span>
                <span className="text-cyan-400 font-bold font-mono">CRAWL</span>
              </div>
            </div>
          </div>

          {/* Progress Tracker map */}
          <div className="pt-2">
            <div className="text-[10px] text-slate-500 font-bold font-mono uppercase mb-2">Cruiser Sectors</div>
            <div className="space-y-1.5 font-mono text-[10px]">
              {MAPS.map((m) => {
                const isPassed = level > m.id;
                const isCurrent = level === m.id;

                return (
                  <div 
                    key={m.id}
                    className={`flex items-center gap-2 p-1.5 rounded-lg border leading-tight ${
                      isCurrent 
                        ? "bg-indigo-600/25 border-indigo-500/50 text-white font-bold" 
                        : isPassed 
                        ? "bg-emerald-950/30 border-emerald-900/30 text-emerald-400" 
                        : "bg-slate-950/40 border-slate-900 text-slate-600"
                    }`}
                  >
                    <div className={`w-2 h-2 rounded-full ${isCurrent ? "bg-indigo-400 animate-ping" : isPassed ? "bg-emerald-500" : "bg-slate-700"}`} />
                    <span className="flex-1 truncate">Sec {m.id}: {m.name}</span>
                  </div>
                );
              })}
            </div>
          </div>
        </div>
      </div>
    </div>
  );
};

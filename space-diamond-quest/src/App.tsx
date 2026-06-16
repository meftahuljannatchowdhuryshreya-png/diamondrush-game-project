/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 */

import React, { useState, useEffect } from "react";
import { 
  Play, 
  Settings, 
  HelpCircle, 
  Award, 
  LogOut, 
  Compass, 
  Volume2, 
  VolumeX, 
  Gamepad2,
  Moon,
  Sparkles
} from "lucide-react";
import { GameScreen, Difficulty, GameSettingsState } from "./types";
import { GameManual } from "./components/GameManual";
import { GameSettings } from "./components/GameSettings";
import { Leaderboard } from "./components/Leaderboard";
import { GameCanvas } from "./components/GameCanvas";
import { soundManager } from "./utils/audio";

export default function App() {
  const [activeScreen, setActiveScreen] = useState<GameScreen>(GameScreen.MENU);
  
  // Game General Config State
  const [settings, setSettings] = useState<GameSettingsState>({
    musicVolume: 0.35,
    sfxVolume: 0.45,
    soundEnabled: true,
    screenShake: true,
    difficulty: Difficulty.MEDIUM,
  });

  // Galaxy background star nodes
  const [stars, setStars] = useState<Array<{ x: number; y: number; s: number; alpha: number }>>([]);

  // Generate Menu Star Backdrop
  useEffect(() => {
    const generatedStars = Array.from({ length: 80 }).map(() => ({
      x: Math.random() * 100,
      y: Math.random() * 100,
      s: Math.random() * 2 + 0.5,
      alpha: Math.random() * 0.7 + 0.3
    }));
    setStars(generatedStars);
  }, []);

  // Sync Audio music tracks depending on Screen change
  useEffect(() => {
    // Make sure we enable context on first interaction
    soundManager.setVolumes(settings.musicVolume, settings.sfxVolume, settings.soundEnabled);

    if (activeScreen === GameScreen.MENU || activeScreen === GameScreen.SETTINGS || activeScreen === GameScreen.MANUAL || activeScreen === GameScreen.LEADERBOARD) {
      soundManager.startMusic("menu");
    } else {
      soundManager.stopMusic(); // Game Canvas runs its own context streams
    }

    return () => {
      soundManager.stopMusic();
    };
  }, [activeScreen]);

  const handleScreenChange = (screen: GameScreen) => {
    soundManager.ensureContextStarted();
    soundManager.playSFX("key");
    setActiveScreen(screen);
  };

  const handleUpdateSettings = (updated: GameSettingsState) => {
    setSettings(updated);
  };

  const terminateLaunch = () => {
    soundManager.playSFX("hit");
    // Show polite browser exit alert
    alert("Cruiser simulation terminated. Clear skies, astronaut!");
  };

  const quickStartGame = () => {
    soundManager.ensureContextStarted();
    soundManager.playSFX("powerup");
    setActiveScreen(GameScreen.GAME);
  };

  return (
    <div className="min-h-screen bg-slate-950 text-slate-100 flex flex-col relative overflow-hidden select-none select-none">
      
      {/* Animated Floating Starfield backdrop */}
      <div className="absolute inset-0 pointer-events-none z-0">
        {stars.map((st, i) => (
          <div 
            key={i}
            className="absolute rounded-full bg-white transition-opacity duration-1000"
            style={{
              left: `${st.x}%`,
              top: `${st.y}%`,
              width: `${st.s}px`,
              height: `${st.s}px`,
              opacity: st.alpha,
              boxShadow: st.s > 1.8 ? "0 0 6px rgba(255, 255, 255, 0.4)" : "none"
            }}
          />
        ))}

        {/* Space Nebular glowing color discs */}
        <div className="absolute top-1/4 left-1/4 w-96 h-96 rounded-full bg-indigo-900/10 blur-3xl pointer-events-none" />
        <div className="absolute bottom-1/3 right-1/4 w-96 h-96 rounded-full bg-pink-900/10 blur-3xl pointer-events-none" />
      </div>

      {/* Primary content area */}
      <main className="flex-1 w-full flex items-center justify-center p-4 md:p-8 relative z-10">
        
        {/* SCREEN ROUTING */}

        {/* 1. MAIN MENU SCREEN */}
        {activeScreen === GameScreen.MENU && (
          <div className="w-full max-w-lg bg-slate-900/80 backdrop-blur-md border border-slate-700/60 rounded-3xl p-8 shadow-2xl flex flex-col items-center">
            
            {/* Logo, subtitle & visual emblem */}
            <div className="text-center mb-8 relative">
              <div className="absolute -top-6 -right-6 text-yellow-400 rotate-12 animate-pulse">
                <Sparkles className="w-5 h-5 fill-yellow-400/20" />
              </div>
              <div className="flex justify-center mb-3">
                <div className="bg-gradient-to-tr from-yellow-500 to-amber-400 p-3 rounded-2xl shadow-lg ring-4 ring-amber-500/15">
                  <span className="text-3xl font-bold font-mono tracking-wider text-slate-955 select-none pr-1">◆</span>
                </div>
              </div>
              <h1 className="text-3xl sm:text-4xl font-serif font-sans tracking-widest font-extrabold text-transparent bg-clip-text bg-gradient-to-r from-yellow-300 via-amber-200 to-white leading-tight">
                SPACE DIAMOND
              </h1>
              <span className="text-[10px] font-mono tracking-[0.3em] text-cyan-400 uppercase font-bold block mt-1">
                QUEST CORRIDORS
              </span>
            </div>

            {/* Quick Difficulty Selection segment inside Main Menu */}
            <div className="w-full bg-slate-950/70 py-2.5 px-4 rounded-xl border border-slate-800/80 flex items-center justify-between mb-6 shadow-inner">
              <span className="text-[10px] font-mono font-bold text-slate-400 uppercase tracking-wider flex items-center gap-1.5">
                <Gamepad2 className="w-3.5 h-3.5 text-indigo-400" />
                Difficulty Level:
              </span>
              <select
                value={settings.difficulty}
                onChange={(e) => {
                  const val = e.target.value as Difficulty;
                  setSettings(prev => ({ ...prev, difficulty: val }));
                  soundManager.playSFX("key");
                }}
                className="bg-slate-900 text-xs font-mono font-bold text-indigo-300 outline-none border border-indigo-500/20 px-2 py-1.5 rounded-lg cursor-pointer"
              >
                <option value={Difficulty.EASY}>Easy preset</option>
                <option value={Difficulty.MEDIUM}>Medium mode</option>
                <option value={Difficulty.HARD}>Hard champion</option>
              </select>
            </div>

            {/* Main Menu Action Controls list */}
            <div className="w-full space-y-3 font-sans">
              
              {/* Play Quest buttons */}
              <button
                onClick={quickStartGame}
                className="w-full bg-gradient-to-r from-indigo-600 to-violet-600 hover:from-indigo-500 hover:to-violet-500 text-white font-extrabold py-4 rounded-xl shadow-lg shadow-indigo-600/15 transition-all text-sm tracking-[0.2em] transform hover:-translate-y-0.5 active:translate-y-0 text-center flex justify-center items-center gap-3 border border-indigo-400/30 cursor-pointer uppercase"
              >
                <Play className="w-4 h-4 fill-white" /> DEPLOY TO STARSHIP
              </button>

              {/* Setings */}
              <button
                onClick={() => handleScreenChange(GameScreen.SETTINGS)}
                className="w-full bg-slate-800 hover:bg-slate-705 border border-slate-700/60 text-slate-200 font-bold py-3 px-4 rounded-xl transition-all text-xs tracking-widest text-center flex justify-center items-center gap-2 cursor-pointer uppercase"
              >
                <Settings className="w-4 h-4 text-slate-400" /> Settings Panel
              </button>

              {/* Handbook Manual */}
              <button
                onClick={() => handleScreenChange(GameScreen.MANUAL)}
                className="w-full bg-slate-800 hover:bg-slate-705 border border-slate-700/60 text-slate-200 font-bold py-3 px-4 rounded-xl transition-all text-xs tracking-widest text-center flex justify-center items-center gap-2 cursor-pointer uppercase"
              >
                <HelpCircle className="w-4 h-4 text-slate-400" /> Expedition Manual
              </button>

              {/* Leaderboard Highscores */}
              <button
                onClick={() => handleScreenChange(GameScreen.LEADERBOARD)}
                className="w-full bg-slate-800 hover:bg-slate-755 border border-slate-700/60 text-slate-200 font-bold py-3 px-4 rounded-xl transition-all text-xs tracking-widest text-center flex justify-center items-center gap-2 cursor-pointer uppercase"
              >
                <Award className="w-4 h-4 text-yellow-400" /> High Score Wall
              </button>

              {/* Exit out */}
              <button
                onClick={terminateLaunch}
                className="w-full hover:bg-red-950/20 border border-slate-800 hover:border-red-900/30 text-slate-450 text-slate-400 font-bold py-3 px-4 rounded-xl transition-colors text-xs tracking-widest text-center flex justify-center items-center gap-2 cursor-pointer uppercase"
              >
                <LogOut className="w-4 h-4 text-slate-500" /> Turn Off system
              </button>
            </div>

            {/* Footer label */}
            <div className="mt-8 text-center text-slate-500 text-[10px] font-mono flex items-center gap-1">
              <Compass className="w-3 h-3 text-slate-600 animate-spin" />
              SYSTEM PORT: 3000 • CHIPTUNE CHANNELS LIVE
            </div>
          </div>
        )}

        {/* 2. OPTIONS SETTINGS PANEL SCREEN */}
        {activeScreen === GameScreen.SETTINGS && (
          <GameSettings 
            settings={settings}
            onUpdateSettings={handleUpdateSettings}
            onBack={() => handleScreenChange(GameScreen.MENU)}
          />
        )}

        {/* 3. INSTRUCTION HANDBOOK SCREEN */}
        {activeScreen === GameScreen.MANUAL && (
          <GameManual 
            onBack={() => handleScreenChange(GameScreen.MENU)}
          />
        )}

        {/* 4. LEADERBOARD HIGHSCORES SCREEN */}
        {activeScreen === GameScreen.LEADERBOARD && (
          <Leaderboard 
            onBack={() => handleScreenChange(GameScreen.MENU)}
          />
        )}

        {/* 5. PLAYING MAPS GAME CANVAS STAGE SCREEN */}
        {activeScreen === GameScreen.GAME && (
          <GameCanvas 
            settings={settings}
            onBackToMenu={() => handleScreenChange(GameScreen.MENU)}
            onUpdateSettings={handleUpdateSettings}
          />
        )}
      </main>

      {/* QUICK SYSTEM FOOTER */}
      <footer className="py-3 px-4 bg-slate-900/60 border-t border-slate-800 text-[10px] text-slate-500 font-mono flex flex-wrap justify-between items-center relative z-10 self-stretch">
        <span>© Space Quest Engine. Decoded under Diamond Rule instructions.</span>
        <span className="flex items-center gap-2 text-indigo-400">
          <Moon className="w-3.5 h-3.5" /> High-Performance Web Audio API Synthesis Active
        </span>
      </footer>
    </div>
  );
}

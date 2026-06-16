/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 */

import React from "react";
import { 
  Volume2, 
  VolumeX, 
  Sliders, 
  Settings, 
  Zap, 
  ArrowLeft,
  Flame,
  Gamepad2
} from "lucide-react";
import { DIFFICULTY_PRESETS } from "../data/presets"; // Will create this soon
import { Difficulty, GameSettingsState } from "../types";
import { soundManager } from "../utils/audio";

interface GameSettingsProps {
  settings: GameSettingsState;
  onUpdateSettings: (settings: GameSettingsState) => void;
  onBack: () => void;
}

export const GameSettings: React.FC<GameSettingsProps> = ({
  settings,
  onUpdateSettings,
  onBack,
}) => {
  const handleMusicChange = (e: React.ChangeEvent<HTMLInputElement>) => {
    const val = parseFloat(e.target.value);
    const updated = { ...settings, musicVolume: val };
    onUpdateSettings(updated);
    soundManager.setVolumes(updated.musicVolume, updated.sfxVolume, updated.soundEnabled);
  };

  const handleSfxChange = (e: React.ChangeEvent<HTMLInputElement>) => {
    const val = parseFloat(e.target.value);
    const updated = { ...settings, sfxVolume: val };
    onUpdateSettings(updated);
    soundManager.setVolumes(updated.musicVolume, updated.sfxVolume, updated.soundEnabled);
    soundManager.playSFX("attack");
  };

  const handleSoundToggle = () => {
    const updated = { ...settings, soundEnabled: !settings.soundEnabled };
    onUpdateSettings(updated);
    soundManager.setVolumes(updated.musicVolume, updated.sfxVolume, updated.soundEnabled);
    if (updated.soundEnabled) {
      soundManager.playSFX("powerup");
    }
  };

  const handleShakeToggle = () => {
    const updated = { ...settings, screenShake: !settings.screenShake };
    onUpdateSettings(updated);
    soundManager.playSFX("jump");
  };

  const handleDifficultySelect = (diff: Difficulty) => {
    const updated = { ...settings, difficulty: diff };
    onUpdateSettings(updated);
    soundManager.playSFX("key");
  };

  return (
    <div className="w-full max-w-2xl mx-auto bg-slate-900 border-2 border-slate-755 border-slate-705 border-slate-700 rounded-2xl shadow-2xl p-6 text-slate-100 font-sans my-4">
      {/* Header */}
      <div className="flex items-center justify-between border-b border-slate-700 pb-4 mb-6">
        <div className="flex items-center gap-3">
          <Settings className="w-8 h-8 text-indigo-400" />
          <h1 className="text-3xl font-serif font-sans tracking-wide font-extrabold text-white">
            SETTINGS Panel
          </h1>
        </div>
        <button
          onClick={onBack}
          className="flex items-center gap-2 bg-slate-800 hover:bg-slate-700 px-4 py-2 rounded-xl text-sm font-semibold text-slate-300 transition-all border border-slate-700 cursor-pointer"
        >
          <ArrowLeft className="w-4 h-4" /> Save & Exit
        </button>
      </div>

      <div className="space-y-8">
        {/* Section 1: Gameplay Difficulty */}
        <div className="bg-slate-805/40 bg-slate-800/50 p-5 rounded-xl border border-slate-700/60 shadow-inner">
          <h2 className="text-lg font-bold text-white flex items-center gap-2 mb-4">
            <Gamepad2 className="w-5 h-5 text-indigo-400" />
            GAMEPLAY DIFFICULTY
          </h2>
          <p className="text-xs text-slate-400 mb-4 font-sans leading-relaxed">
            Select a difficulty preset. Starting health cell capacity, enemies damage multipliers, and baseline score incentives will adjust automatically.
          </p>

          <div className="grid grid-cols-3 gap-3">
            {(Object.keys(Difficulty) as Array<keyof typeof Difficulty>).map((key) => {
              const val = Difficulty[key];
              const isActive = settings.difficulty === val;
              const meta = DIFFICULTY_PRESETS[val];

              return (
                <button
                  key={val}
                  type="button"
                  onClick={() => handleDifficultySelect(val)}
                  className={`relative p-3 rounded-xl border transition-all flex flex-col justify-between items-center text-center cursor-pointer ${
                    isActive
                      ? "bg-indigo-600/30 border-indigo-400 text-white shadow-lg shadow-indigo-500/10 ring-1 ring-indigo-500/30 font-bold"
                      : "bg-slate-900/60 border-slate-700/60 text-slate-400 hover:border-slate-650 hover:bg-slate-800/40"
                  }`}
                >
                  <span className={`text-sm tracking-wider font-mono uppercase ${isActive ? "text-indigo-300" : ""}`}>
                    {val}
                  </span>
                  <div className="mt-2 text-[10px] space-y-0.5 text-slate-400 font-sans font-normal">
                    <div>Health: {meta.playerMaxHealth} HP</div>
                    <div>Dmg Penalty: {meta.damageMultiplier}x</div>
                    <div className="text-yellow-400/90 font-mono">Multi: {meta.scoreMultiplier}x</div>
                  </div>
                </button>
              );
            })}
          </div>
        </div>

        {/* Section 2: Audio Config */}
        <div className="bg-slate-800/50 p-5 rounded-xl border border-slate-700/60 shadow-inner space-y-5">
          <div className="flex justify-between items-center border-b border-slate-700 pb-2 mb-3">
            <h2 className="text-lg font-bold text-white flex items-center gap-2">
              <Sliders className="w-5 h-5 text-indigo-400" />
              CHIPTUNE SOUND TRACKS
            </h2>

            <button
              onClick={handleSoundToggle}
              className={`flex items-center gap-2 px-3 py-1.5 rounded-lg text-xs font-semibold cursor-pointer border transition-all ${
                settings.soundEnabled
                  ? "bg-emerald-600/25 text-emerald-400 border-emerald-500/40"
                  : "bg-red-600/25 text-red-400 border-red-500/40"
              }`}
            >
              {settings.soundEnabled ? <Volume2 className="w-4 h-4" /> : <VolumeX className="w-4 h-4" />}
              {settings.soundEnabled ? "Audio On" : "Muted"}
            </button>
          </div>

          {/* Volume bars */}
          <div className="space-y-4">
            {/* Music */}
            <div className={`space-y-1.5 transition-all ${settings.soundEnabled ? "opacity-100" : "opacity-40"}`}>
              <div className="flex justify-between text-xs font-semibold text-slate-300">
                <span>Procedural 8-bit Synthesizer Music Volume</span>
                <span className="font-mono text-indigo-300">
                  {Math.round(settings.musicVolume * 100)}%
                </span>
              </div>
              <input
                type="range"
                min="0"
                max="1"
                step="0.05"
                value={settings.musicVolume}
                onChange={handleMusicChange}
                disabled={!settings.soundEnabled}
                className="w-full accent-indigo-500 h-2 bg-slate-900 rounded-lg cursor-pointer"
              />
            </div>

            {/* SFX */}
            <div className={`space-y-1.5 transition-all ${settings.soundEnabled ? "opacity-100" : "opacity-40"}`}>
              <div className="flex justify-between text-xs font-semibold text-slate-300">
                <span>Explosive Chiptune SFX Volume</span>
                <span className="font-mono text-indigo-300">
                  {Math.round(settings.sfxVolume * 100)}%
                </span>
              </div>
              <input
                type="range"
                min="0"
                max="1"
                step="0.05"
                value={settings.sfxVolume}
                onChange={handleSfxChange}
                disabled={!settings.soundEnabled}
                className="w-full accent-indigo-500 h-2 bg-slate-900 rounded-lg cursor-pointer"
              />
            </div>
          </div>
        </div>

        {/* Section 3: Visual Comfort */}
        <div className="bg-slate-800/50 p-5 rounded-xl border border-slate-700/60 shadow-inner flex justify-between items-center transition-all">
          <div>
            <h2 className="text-base font-bold text-white flex items-center gap-2">
              <Zap className="w-4 h-4 text-yellow-400" />
              TACTILE SCREEN SHAKING EFFECTS
            </h2>
            <p className="text-xs text-slate-400 mt-1 font-sans">
              Enable subtle screen shaking whenever taking damage, hitting walls, or detonating high-speed energy cells.
            </p>
          </div>
          <button
            onClick={handleShakeToggle}
            className={`w-14 h-7 rounded-full p-1 transition-all cursor-pointer ${
              settings.screenShake ? "bg-indigo-600" : "bg-slate-950"
            }`}
          >
            <div
              className={`w-5 h-5 rounded-full bg-white shadow-md transform transition-all ${
                settings.screenShake ? "translate-x-7" : "translate-x-0"
              }`}
            />
          </button>
        </div>
      </div>
    </div>
  );
};

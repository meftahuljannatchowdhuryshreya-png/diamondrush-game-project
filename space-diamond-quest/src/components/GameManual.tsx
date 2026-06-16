/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 */

import React from "react";
import { 
  Keyboard, 
  Flame, 
  ShieldAlert, 
  Zap, 
  HelpCircle, 
  Award, 
  Heart, 
  Key, 
  ArrowLeft 
} from "lucide-react";

interface GameManualProps {
  onBack: () => void;
}

export const GameManual: React.FC<GameManualProps> = ({ onBack }) => {
  return (
    <div className="w-full max-w-4xl mx-auto bg-slate-900 border-2 border-slate-700 rounded-2xl shadow-2xl p-6 text-slate-100 font-sans my-4 max-h-[85vh] overflow-y-auto">
      {/* Header */}
      <div className="flex items-center justify-between border-b border-slate-700 pb-4 mb-6">
        <div className="flex items-center gap-3">
          <HelpCircle className="w-8 h-8 text-indigo-400" />
          <h1 className="text-3xl font-sans tracking-wider font-extrabold text-white">
            EXPLORER'S HANDBOOK
          </h1>
        </div>
        <button
          onClick={onBack}
          className="flex items-center gap-2 bg-slate-800 hover:bg-slate-700 px-4 py-2 rounded-xl text-sm font-semibold text-slate-300 transition-all border border-slate-700 cursor-pointer"
        >
          <ArrowLeft className="w-4 h-4" /> Back to Menu
        </button>
      </div>

      <p className="text-slate-300 leading-relaxed mb-6 text-base">
        Welcome, Space Explorer! Under the codename <strong className="text-indigo-300">Diamond Quest: Space Corridor</strong>, 
        your mission is to navigate 4 highly classified sectors of an infected Star Cruiser map. 
        Each level holds a locked bulkway leading deeper into the ship. You must recover the hidden Access Keys, 
        avoid lethal machinery, neutralize defensive robots, and ultimately defeat the legendary star boss to unlock the cargo capsule!
      </p>

      {/* Grid Layout of Controls vs Mechanics */}
      <div className="grid grid-cols-1 md:grid-cols-2 gap-6">
        {/* Row 1 Col 1: Action Controls */}
        <div className="bg-slate-800/80 border border-slate-700/60 rounded-xl p-5">
          <h2 className="text-lg font-bold text-indigo-400 flex items-center gap-2 mb-4 border-b border-slate-700 pb-2">
            <Keyboard className="w-5 h-5" /> MOVEMENT & CONTROLS
          </h2>
          <div className="space-y-3 font-mono text-sm text-slate-300">
            <div className="flex justify-between items-center bg-slate-905/50 p-2 rounded border border-slate-700/30">
              <span className="font-semibold text-white">W, A, S, D Keys</span>
              <span className="text-indigo-300">Move Player</span>
            </div>
            <div className="flex justify-between items-center bg-slate-905/50 p-2 rounded border border-slate-700/30">
              <span className="font-semibold text-white">SPACE BAR</span>
              <span className="text-indigo-300">Attack with Energy Sabre</span>
            </div>
            <div className="flex justify-between items-center bg-slate-905/50 p-2 rounded border border-slate-700/30">
              <span className="font-semibold text-white">J Key</span>
              <span className="text-indigo-300 font-sans">Jump (Leap spikes/lasers)</span>
            </div>
            <div className="flex justify-between items-center bg-slate-905/50 p-2 rounded border border-slate-700/30">
              <span className="font-semibold text-white">C Key</span>
              <span className="text-indigo-300 font-sans">Crawl (Slide under pipes/wires)</span>
            </div>
            <div className="flex justify-between items-center bg-slate-905/50 p-2 rounded border border-slate-700/30">
              <span className="font-semibold text-white">ESC / P Keys</span>
              <span className="text-indigo-300 text-xs">Pause / Resume</span>
            </div>
          </div>
        </div>

        {/* Row 1 Col 2: Obstacles & Traps */}
        <div className="bg-slate-800/80 border border-slate-700/60 rounded-xl p-5">
          <h2 className="text-lg font-bold text-red-400 flex items-center gap-2 mb-4 border-b border-slate-700 pb-2">
            <ShieldAlert className="w-5 h-5" /> HAZARDS & TRAPS (Lethal!)
          </h2>
          <p className="text-slate-400 text-xs mb-3 font-sans">
            Spaceway paths are rigged. Colliding with static traps instantly drains <strong className="text-white">all your current health</strong> (losing an immediate Explorer Life)!
          </p>
          <div className="space-y-3 font-mono text-sm text-slate-300">
            <div className="flex justify-between items-center bg-slate-905/50 p-2 rounded border border-slate-700/30">
              <span className="font-semibold text-red-300">Ground Spikes</span>
              <span className="text-emerald-400 font-sans text-xs">JUMP to bypass</span>
            </div>
            <div className="flex justify-between items-center bg-slate-905/50 p-2 rounded border border-slate-700/30">
              <span className="font-semibold text-red-300">High Lasers</span>
              <span className="text-emerald-400 font-sans text-xs">JUMP to bypass</span>
            </div>
            <div className="flex justify-between items-center bg-slate-905/50 p-2 rounded border border-slate-700/30">
              <span className="font-semibold text-amber-300">Hanging High Wires</span>
              <span className="text-cyan-400 font-sans text-xs">CRAWL to bypass</span>
            </div>
            <div className="flex justify-between items-center bg-slate-905/50 p-2 rounded border border-slate-700/30">
              <span className="font-semibold text-amber-300">Steam Pipes</span>
              <span className="text-cyan-400 font-sans text-xs">CRAWL to bypass</span>
            </div>
          </div>
        </div>

        {/* Row 2 Col 1: Enemies */}
        <div className="bg-slate-800/80 border border-slate-700/60 rounded-xl p-5">
          <h2 className="text-lg font-bold text-amber-400 flex items-center gap-2 mb-4 border-b border-slate-700 pb-2">
            <Flame className="w-5 h-5" /> DEFENSIVE CREW & AI
          </h2>
          <p className="text-slate-400 text-xs mb-3 font-sans">
            Bumping into robots causes major health damage. Slice them with your Energy Sabre!
          </p>
          <div className="space-y-3 font-sans text-xs text-slate-300">
            <div className="p-2 bg-slate-900/40 rounded border border-slate-700/30">
              <strong className="text-yellow-400 block mb-1 font-mono">1. Cyber Patrol</strong>
              Grid guardians walking back and forth. They deal standard physical impact damage.
            </div>
            <div className="p-2 bg-slate-900/40 rounded border border-slate-700/30">
              <strong className="text-orange-400 block mb-1 font-mono">2. Hunter Chaser</strong>
              Aggressive spider drones. If they spot you in their chamber, they track you down.
            </div>
            <div className="p-2 bg-slate-900/40 rounded border border-slate-700/30">
              <strong className="text-purple-400 block mb-1 font-mono">3. Laser Sentry</strong>
              Stationary security nodes that shoot energetic plasma charges directly at you.
            </div>
            <div className="p-2 bg-slate-900/40 rounded border border-slate-700/30">
              <strong className="text-red-500 block mb-1 font-mono font-bold">4. IMPOS-OVERLORD BOSS (Level 4)</strong>
              The final giant bio-mech. Shoots rapid fireballs and moves randomly. Key to victory!
            </div>
          </div>
        </div>

        {/* Row 2 Col 2: Powerups */}
        <div className="bg-slate-800/80 border border-slate-700/60 rounded-xl p-5">
          <h2 className="text-lg font-bold text-emerald-400 flex items-center gap-2 mb-4 border-b border-slate-700 pb-2">
            <Zap className="w-5 h-5" /> EXPEDITION RESOURCES
          </h2>
          <div className="space-y-3 font-mono text-sm text-slate-300">
            <div className="flex items-center gap-3 bg-slate-900/40 p-2 rounded border border-slate-700/30">
              <Heart className="w-5 h-5 text-red-400 fill-red-400 animate-pulse shrink-0" />
              <div className="font-sans text-xs">
                <span className="text-emerald-400 block font-bold font-mono">Health Cells (Medkit)</span>
                Quickly restores 40% of maximum health points.
              </div>
            </div>
            <div className="flex items-center gap-3 bg-slate-900/40 p-2 rounded border border-slate-700/30">
              <Award className="w-5 h-5 text-yellow-400 fill-yellow-400 shrink-0" />
              <div className="font-sans text-xs">
                <span className="text-yellow-400 block font-bold font-mono">Cosmic Diamonds</span>
                Increases score. Collect as many as you can for higher leaderboard listings.
              </div>
            </div>
            <div className="flex items-center gap-3 bg-slate-900/40 p-2 rounded border border-slate-700/30">
              <Key className="w-5 h-5 text-indigo-400 fill-indigo-400 shrink-0 animate-bounce" />
              <div className="font-sans text-xs">
                <span className="text-indigo-400 block font-bold font-mono font-sans font-semibold">Access Keys</span>
                Unlocks the Level Door. In Level 4, drops from the dead boss to open the Cargo Vault.
              </div>
            </div>
          </div>
        </div>
      </div>

      {/* Play Guide */}
      <div className="mt-6 bg-indigo-950/40 border border-indigo-800/40 rounded-xl p-5 text-slate-300">
        <h3 className="font-bold text-white mb-2 text-base flex items-center gap-2">
          🏆 SURVIVAL TIP
        </h3>
        <p className="text-sm leading-relaxed">
          Watch the weather! Weather elements like <span className="text-red-400 font-semibold">Solar Rain</span> or <span className="text-amber-400 font-semibold">Cosmic Sparks</span> create particles that drift based on wind speed. Higher levels have significantly faster obstacles and robots. Ensure you time your jumps and crawls carefully to preserve health, collect energy shields when possible, and slay patrols before they corner you in reactor corridors!
        </p>
      </div>
    </div>
  );
};

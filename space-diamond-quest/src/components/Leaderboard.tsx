/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 */

import React, { useState, useEffect } from "react";
import { 
  Award, 
  Trash2, 
  Search, 
  Cpu, 
  ArrowLeft,
  Calendar,
  Gamepad,
  Sparkles
} from "lucide-react";
import { LeaderboardEntry, Difficulty } from "../types";
import { soundManager } from "../utils/audio";

interface LeaderboardProps {
  onBack: () => void;
}

export const Leaderboard: React.FC<LeaderboardProps> = ({ onBack }) => {
  const [entries, setEntries] = useState<LeaderboardEntry[]>([]);
  const [filterDifficulty, setFilterDifficulty] = useState<string>("ALL");
  const [searchQuery, setSearchQuery] = useState<string>("");

  useEffect(() => {
    // Load leaderboard from localStorage or bootstrap if empty
    const raw = localStorage.getItem("space_diamond_quest_leaderboard");
    if (raw) {
      try {
        const parsed = JSON.parse(raw) as LeaderboardEntry[];
        // Sort descending
        parsed.sort((a, b) => b.score - a.score);
        setEntries(parsed);
      } catch (e) {
        bootstrapLeaderboard();
      }
    } else {
      bootstrapLeaderboard();
    }
  }, []);

  const bootstrapLeaderboard = () => {
    const initial: LeaderboardEntry[] = [
      {
        id: "1",
        name: "Cyan_Sus",
        score: 12500,
        level: 4,
        difficulty: Difficulty.HARD,
        date: "2026-06-12",
      },
      {
        id: "2",
        name: "RedImpostor",
        score: 9100,
        level: 4,
        difficulty: Difficulty.MEDIUM,
        date: "2026-06-14",
      },
      {
        id: "3",
        name: "OrangeCrew",
        score: 6400,
        level: 3,
        difficulty: Difficulty.HARD,
        date: "2026-06-15",
      },
      {
        id: "4",
        name: "GreenGardener",
        score: 4100,
        level: 2,
        difficulty: Difficulty.EASY,
        date: "2026-06-11",
      },
      {
        id: "5",
        name: "CaptainSpace",
        score: 2500,
        level: 1,
        difficulty: Difficulty.EASY,
        date: "2026-06-15",
      },
    ];
    localStorage.setItem("space_diamond_quest_leaderboard", JSON.stringify(initial));
    setEntries(initial);
  };

  const handleClear = () => {
    if (window.confirm("Are you sure you want to purge all space flight logs? This is irreversible!")) {
      localStorage.removeItem("space_diamond_quest_leaderboard");
      setEntries([]);
      soundManager.playSFX("hit");
    }
  };

  const filtered = entries.filter((item) => {
    const matchesDiff = filterDifficulty === "ALL" || item.difficulty === filterDifficulty;
    const matchesSearch = item.name.toLowerCase().includes(searchQuery.toLowerCase());
    return matchesDiff && matchesSearch;
  });

  return (
    <div className="w-full max-w-3xl mx-auto bg-slate-900 border-2 border-slate-700 rounded-2xl shadow-2xl p-6 text-slate-100 font-sans my-4">
      {/* Header */}
      <div className="flex items-center justify-between border-b border-slate-700 pb-4 mb-6">
        <div className="flex items-center gap-3">
          <Award className="w-8 h-8 text-yellow-400 fill-yellow-400/10 animate-bounce" />
          <h1 className="text-3xl font-sans tracking-tight font-extrabold text-white">
            HIGH SCORE BOARD
          </h1>
        </div>
        <button
          onClick={onBack}
          className="flex items-center gap-2 bg-slate-800 hover:bg-slate-700 px-4 py-2 rounded-xl text-sm font-semibold text-slate-300 transition-all border border-slate-700 cursor-pointer"
        >
          <ArrowLeft className="w-4 h-4" /> Back to Menu
        </button>
      </div>

      {/* Filters and Search Bar */}
      <div className="grid grid-cols-1 sm:grid-cols-3 gap-3 mb-6 bg-slate-800/50 p-4 rounded-xl border border-slate-700/60">
        {/* Search */}
        <div className="relative cols-span-1">
          <Search className="w-4 h-4 absolute top-3 left-3 text-slate-400" />
          <input
            type="text"
            placeholder="Search Runner..."
            value={searchQuery}
            onChange={(e) => setSearchQuery(e.target.value)}
            className="w-full bg-slate-900 border border-slate-700 rounded-xl py-2 pl-9 pr-3 text-xs focus:ring-1 focus:ring-indigo-500 focus:outline-none"
          />
        </div>

        {/* Difficulty Filter */}
        <div className="relative col-span-1">
          <select
            value={filterDifficulty}
            onChange={(e) => setFilterDifficulty(e.target.value)}
            className="w-full bg-slate-900 border border-slate-700 rounded-xl py-2 px-3 text-xs focus:ring-1 focus:ring-indigo-500 focus:outline-none text-slate-350 cursor-pointer"
          >
            <option value="ALL">Difficulty: All</option>
            <option value={Difficulty.EASY}>Easy</option>
            <option value={Difficulty.MEDIUM}>Medium</option>
            <option value={Difficulty.HARD}>Hard</option>
          </select>
        </div>

        {/* Purge / Reset */}
        <div className="col-span-1 flex justify-end">
          <button
            onClick={handleClear}
            disabled={entries.length === 0}
            className="flex items-center gap-2 justify-center w-full sm:w-auto bg-red-950 hover:bg-red-900/80 disabled:opacity-50 disabled:hover:bg-red-950 px-4 py-2 rounded-xl text-xs font-semibold text-red-300 border border-red-800/40 cursor-pointer transition-all"
          >
            <Trash2 className="w-3.5 h-3.5" /> Purge Logs
          </button>
        </div>
      </div>

      {/* Leaderboard Table */}
      <div className="overflow-hidden border border-slate-700/80 rounded-xl bg-slate-950">
        <table className="w-full text-left border-collapse">
          <thead>
            <tr className="bg-slate-800/70 border-b border-slate-700/80 text-xs text-indigo-300 font-mono tracking-wider uppercase">
              <th className="py-3 px-4">Rank</th>
              <th className="py-3 px-4">Astronaut</th>
              <th className="py-3 px-4">Difficulty</th>
              <th className="py-3 px-4">Max Level</th>
              <th className="py-3 px-4 text-right">Score</th>
            </tr>
          </thead>
          <tbody className="divide-y divide-slate-800/80 font-sans text-xs">
            {filtered.length > 0 ? (
              filtered.map((item, index) => {
                let rankStyle = "text-slate-400";
                if (index === 0) rankStyle = "text-yellow-400 font-extrabold flex items-center gap-1";
                else if (index === 1) rankStyle = "text-slate-300 font-bold";
                else if (index === 2) rankStyle = "text-amber-500 font-semibold";

                let diffBadge = "bg-slate-800 text-slate-300";
                if (item.difficulty === Difficulty.EASY) diffBadge = "bg-emerald-900/30 text-emerald-400 border border-emerald-800/30";
                else if (item.difficulty === Difficulty.MEDIUM) diffBadge = "bg-amber-900/30 text-amber-400 border border-amber-800/30";
                else if (item.difficulty === Difficulty.HARD) diffBadge = "bg-red-900/30 text-red-400 border border-red-800/30";

                return (
                  <tr key={item.id} className="hover:bg-slate-900/40 transition-colors">
                    {/* Rank */}
                    <td className="py-3.5 px-4 font-mono font-bold">
                      <span className={rankStyle}>
                        {index === 0 && <Sparkles className="w-3 h-3 animate-spin text-yellow-400 shrink-0" />}
                        #{index + 1}
                      </span>
                    </td>
                    
                    {/* Name */}
                    <td className="py-3.5 px-4 font-bold text-white flex items-center gap-2">
                      <Cpu className="w-3.5 h-3.5 text-slate-500" />
                      {item.name}
                    </td>

                    {/* Difficulty Badge */}
                    <td className="py-3.5 px-4">
                      <span className={`px-2 py-0.5 rounded-md text-[10px] font-mono tracking-wide ${diffBadge}`}>
                        {item.difficulty}
                      </span>
                    </td>

                    {/* Max Level */}
                    <td className="py-3.5 px-4 text-slate-300 font-mono">
                      Sector {item.level}
                    </td>

                    {/* Score */}
                    <td className="py-3.5 px-4 text-right font-mono font-bold text-sm text-yellow-300">
                      {item.score.toLocaleString()}
                    </td>
                  </tr>
                );
              })
            ) : (
              <tr>
                <td colSpan={5} className="py-10 text-center text-slate-500 font-medium">
                  No flight records found matching the filter criteria.
                </td>
              </tr>
            )}
          </tbody>
        </table>
      </div>

      <div className="mt-4 flex items-center gap-2 text-slate-500 text-xs">
        <Calendar className="w-3.5 h-3.5" />
        Record values include local session and historical leaderboard calibrations.
      </div>
    </div>
  );
};

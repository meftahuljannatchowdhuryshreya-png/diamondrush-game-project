/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 */

class ChiptuneSynth {
  private ctx: AudioContext | null = null;
  private musicVolumeNode: GainNode | null = null;
  private sfxVolumeNode: GainNode | null = null;
  private musicVolume: number = 0.4;
  private sfxVolume: number = 0.5;
  private soundEnabled: boolean = true;
  private currentSource: OscillatorNode | null = null;
  private currentBassSource: OscillatorNode | null = null;
  private musicScheduleInterval: number | any = null;
  private isMusicPlaying: boolean = false;
  private activeSequenceName: string = "";

  constructor() {
    // Lazy initialized on first user interaction
  }

  private initContext() {
    if (this.ctx) return;
    try {
      const AudioCtx = window.AudioContext || (window as any).webkitAudioContext;
      this.ctx = new AudioCtx();
      this.musicVolumeNode = this.ctx.createGain();
      this.sfxVolumeNode = this.ctx.createGain();
      
      this.musicVolumeNode.gain.setValueAtTime(this.musicVolume, this.ctx.currentTime);
      this.sfxVolumeNode.gain.setValueAtTime(this.sfxVolume, this.ctx.currentTime);

      this.musicVolumeNode.connect(this.ctx.destination);
      this.sfxVolumeNode.connect(this.ctx.destination);
    } catch (e) {
      console.warn("Web Audio API is not supported in this environment.", e);
    }
  }

  public setVolumes(music: number, sfx: number, enabled: boolean) {
    this.musicVolume = music;
    this.sfxVolume = sfx;
    this.soundEnabled = enabled;

    if (this.ctx && this.musicVolumeNode && this.sfxVolumeNode) {
      this.musicVolumeNode.gain.setValueAtTime(enabled ? music : 0, this.ctx.currentTime);
      this.sfxVolumeNode.gain.setValueAtTime(enabled ? sfx : 0, this.ctx.currentTime);
    }
  }

  public ensureContextStarted() {
    this.initContext();
    if (this.ctx && this.ctx.state === "suspended") {
      this.ctx.resume();
    }
  }

  // Plays custom synthesized sound effects instantly
  public playSFX(type: "jump" | "crawl" | "attack" | "hit" | "key" | "powerup" | "boss_shoot" | "enemy_die") {
    this.ensureContextStarted();
    if (!this.soundEnabled || !this.ctx || !this.sfxVolumeNode) return;

    const now = this.ctx.currentTime;

    try {
      switch (type) {
        case "jump": {
          const osc = this.ctx.createOscillator();
          const gain = this.ctx.createGain();
          osc.type = "triangle";
          
          osc.frequency.setValueAtTime(150, now);
          osc.frequency.exponentialRampToValueAtTime(600, now + 0.15);
          
          gain.gain.setValueAtTime(0.3, now);
          gain.gain.exponentialRampToValueAtTime(0.01, now + 0.15);

          osc.connect(gain);
          gain.connect(this.sfxVolumeNode);
          osc.start(now);
          osc.stop(now + 0.16);
          break;
        }
        case "crawl": {
          // Soft swoop frequency drop
          const osc = this.ctx.createOscillator();
          const gain = this.ctx.createGain();
          osc.type = "sine";
          
          osc.frequency.setValueAtTime(300, now);
          osc.frequency.exponentialRampToValueAtTime(100, now + 0.2);
          
          gain.gain.setValueAtTime(0.4, now);
          gain.gain.exponentialRampToValueAtTime(0.01, now + 0.2);

          osc.connect(gain);
          gain.connect(this.sfxVolumeNode);
          osc.start(now);
          osc.stop(now + 0.21);
          break;
        }
        case "attack": {
          // Fast pulse or noise
          const osc = this.ctx.createOscillator();
          const gain = this.ctx.createGain();
          osc.type = "square";
          
          osc.frequency.setValueAtTime(600, now);
          osc.frequency.linearRampToValueAtTime(100, now + 0.1);
          
          gain.gain.setValueAtTime(0.2, now);
          gain.gain.exponentialRampToValueAtTime(0.01, now + 0.12);

          osc.connect(gain);
          gain.connect(this.sfxVolumeNode);
          osc.start(now);
          osc.stop(now + 0.12);
          break;
        }
        case "hit": {
          // Low aggressive punch
          const osc = this.ctx.createOscillator();
          const gain = this.ctx.createGain();
          osc.type = "sawtooth";
          
          osc.frequency.setValueAtTime(120, now);
          osc.frequency.linearRampToValueAtTime(40, now + 0.18);
          
          gain.gain.setValueAtTime(0.5, now);
          gain.gain.exponentialRampToValueAtTime(0.01, now + 0.18);

          osc.connect(gain);
          gain.connect(this.sfxVolumeNode);
          osc.start(now);
          osc.stop(now + 0.19);
          break;
        }
        case "enemy_die": {
          const osc = this.ctx.createOscillator();
          const gain = this.ctx.createGain();
          osc.type = "square";
          
          osc.frequency.setValueAtTime(250, now);
          osc.frequency.linearRampToValueAtTime(80, now + 0.25);
          
          gain.gain.setValueAtTime(0.4, now);
          gain.gain.exponentialRampToValueAtTime(0.001, now + 0.25);

          osc.connect(gain);
          gain.connect(this.sfxVolumeNode);
          osc.start(now);
          osc.stop(now + 0.26);
          break;
        }
        case "key": {
          // Dual happy sparkling chime
          const osc1 = this.ctx.createOscillator();
          const osc2 = this.ctx.createOscillator();
          const gain1 = this.ctx.createGain();
          const gain2 = this.ctx.createGain();
          
          osc1.type = "square";
          osc1.frequency.setValueAtTime(523.25, now); // C5
          osc1.frequency.setValueAtTime(659.25, now + 0.08); // E5
          osc1.frequency.setValueAtTime(783.99, now + 0.16); // G5
          
          gain1.gain.setValueAtTime(0.2, now);
          gain1.gain.exponentialRampToValueAtTime(0.01, now + 0.25);

          osc1.connect(gain1);
          gain1.connect(this.sfxVolumeNode);
          osc1.start(now);
          osc1.stop(now + 0.26);
          break;
        }
        case "powerup": {
          // Retro upward scale
          const notes = [261.63, 329.63, 392.00, 523.25, 659.25]; // C4, E4, G4, C5, E5
          notes.forEach((freq, index) => {
            if (!this.ctx) return;
            const osc = this.ctx.createOscillator();
            const gain = this.ctx.createGain();
            osc.type = "triangle";
            osc.frequency.setValueAtTime(freq, now + index * 0.05);
            gain.gain.setValueAtTime(0.25, now + index * 0.05);
            gain.gain.exponentialRampToValueAtTime(0.01, now + index * 0.05 + 0.15);
            osc.connect(gain);
            gain.connect(this.sfxVolumeNode!);
            osc.start(now + index * 0.05);
            osc.stop(now + index * 0.05 + 0.16);
          });
          break;
        }
        case "boss_shoot": {
          const osc = this.ctx.createOscillator();
          const gain = this.ctx.createGain();
          osc.type = "sawtooth";
          osc.frequency.setValueAtTime(400, now);
          osc.frequency.exponentialRampToValueAtTime(100, now + 0.3);
          gain.gain.setValueAtTime(0.15, now);
          gain.gain.exponentialRampToValueAtTime(0.01, now + 0.3);
          osc.connect(gain);
          gain.connect(this.sfxVolumeNode);
          osc.start(now);
          osc.stop(now + 0.3);
          break;
        }
      }
    } catch (err) {
      console.warn("Error playing audio SFX:", err);
    }
  }

  // Loop procedural 8-bit tunes
  public startMusic(theme: "menu" |"level" | "boss" | "victory" | "gameover") {
    this.ensureContextStarted();
    if (!this.soundEnabled || !this.ctx || !this.musicVolumeNode) return;

    if (this.isMusicPlaying && this.activeSequenceName === theme) {
      return; // Already playing this track
    }

    this.stopMusic();
    this.isMusicPlaying = true;
    this.activeSequenceName = theme;

    let melody: number[] = [];
    let bassline: number[] = [];
    let speed = 150; // bpm (ms per step)
    let patternLength = 16;
    let type: OscillatorType = "square";
    let bassType: OscillatorType = "triangle";

    // Standard Retro Game Note Frequencies (A=440Hz baseline)
    const C2 = 65.41, F2 = 87.31, G2 = 98.00, A2 = 110.00, B2 = 123.47;
    const C3 = 130.81, E3 = 164.81, F3 = 174.61, D3 = 146.83, G3 = 196.00, A3 = 220.00, B3 = 246.94;
    const C4 = 261.63, D4 = 293.66, E4 = 329.63, F4 = 349.23, G4 = 392.00, A4 = 440.00, B4 = 493.88;
    const C5 = 523.25, D5 = 587.33, E5 = 659.25, G5 = 783.99, A5 = 880.00;

    if (theme === "menu") {
      // Cheerful, exploration vibe
      // Play a nice arpeggiated loop
      melody = [C5, E5, G5, C5, B4, D5, G5, B4, A4, C5, E5, A4, G4, B4, D5, G4];
      bassline = [C4, C4, C4, C4, G3, G3, G3, G3, A3, A3, A3, A3, G3, G3, G3, G3];
      speed = 180;
      type = "sine";
      bassType = "triangle";
    } else if (theme === "level") {
      // Mysterious space corridor vibe
      melody = [E5, 0, D5, E5, G5, 0, E5, D5, B4, 0, C5, B4, A3, B4, 0, 0];
      bassline = [A3, A3, E4, A3, G3, G3, D4, G3, F3, F3, C4, F3, E3, E3, B3, E3];
      speed = 150;
      type = "square";
      bassType = "triangle";
    } else if (theme === "boss") {
      // Intense Boss Combat theme
      const DS5 = 622.25, FS5 = 739.99, F5 = 698.46;
      const DS4 = 311.13, F4 = 349.23, FS4 = 369.99;
      melody = [DS5, FS5, DS5, F5, DS5, FS5, DS5, A5, DS5, FS5, DS5, F5, F5, DS5, F5, FS5];
      bassline = [DS4, DS4, DS4, FS4, DS4, DS4, DS4, FS4, F4, F4, F4, A4, F4, F4, DS4, FS4];
      speed = 120; // fast step speed
      type = "sawtooth";
      bassType = "sawtooth";
    } else if (theme === "victory") {
      // Upbeat major fanfare
      melody = [C4, E4, G4, C5, 0, G4, 0, C5, 0, D5, 0, E5, 0, 0, C5, E5];
      bassline = [C4, C4, E4, E4, G3, G3, C4, C4, B3, B3, B3, B3, C4, G4, C5, C5];
      speed = 140;
      type = "square";
      bassType = "square";
      patternLength = 16;
    } else if (theme === "gameover") {
      // Melancholic descending sequence
      melody = [G4, F4, E4, D4, C4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0];
      bassline = [C3, C3, B2, B2, A2, A2, G2, G2, F2, F2, F2, F2, C2, 0, 0, 0];
      speed = 250;
      type = "triangle";
      bassType = "sine";
    }

    let step = 0;
    const scheduleNextStep = () => {
      if (!this.soundEnabled || !this.isMusicPlaying || !this.ctx || !this.musicVolumeNode) return;

      const now = this.ctx.currentTime;
      const note = melody[step % patternLength];
      const bassNote = bassline[step % patternLength];

      // Play main melody node
      if (note > 0) {
        const osc = this.ctx.createOscillator();
        const gain = this.ctx.createGain();
        osc.type = type;
        osc.frequency.setValueAtTime(note, now);
        
        gain.gain.setValueAtTime(theme === "boss" ? 0.08 : 0.12, now);
        gain.gain.exponentialRampToValueAtTime(0.001, now + (speed / 1000) * 0.95);
        
        osc.connect(gain);
        gain.connect(this.musicVolumeNode);
        osc.start(now);
        osc.stop(now + (speed / 1000));
      }

      // Play bassline
      if (bassNote > 0) {
        const bassOsc = this.ctx.createOscillator();
        const bassGain = this.ctx.createGain();
        bassOsc.type = bassType;
        bassOsc.frequency.setValueAtTime(bassNote, now);
        
        bassGain.gain.setValueAtTime(theme === "boss" ? 0.15 : 0.2, now);
        bassGain.gain.exponentialRampToValueAtTime(0.001, now + (speed / 1000) * 0.95);
        
        bassOsc.connect(bassGain);
        bassGain.connect(this.musicVolumeNode);
        bassOsc.start(now);
        bassOsc.stop(now + (speed / 1000));
      }

      step = (step + 1) % patternLength;

      // For victory or gameover, play once or twice, then don't repeat endlessly unless desired
      if ((theme === "victory" || theme === "gameover") && step === 0) {
        // Stop slowly after playing the full loop once to preserve user ears
        this.musicScheduleInterval = setTimeout(scheduleNextStep, speed);
        return;
      }

      this.musicScheduleInterval = setTimeout(scheduleNextStep, speed);
    };

    scheduleNextStep();
  }

  public stopMusic() {
    if (this.musicScheduleInterval) {
      clearTimeout(this.musicScheduleInterval);
      this.musicScheduleInterval = null;
    }
    this.isMusicPlaying = false;
    this.activeSequenceName = "";
  }
}

export const soundManager = new ChiptuneSynth();

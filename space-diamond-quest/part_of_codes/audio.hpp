#ifndef AUDIO_HPP
#define AUDIO_HPP

#include "raylib.h"
#include <cstdlib>
#include <cmath>

//----------------------------------------------------------------------------------
// Sound Handles
//----------------------------------------------------------------------------------
inline Sound sfxJump;
inline Sound sfxCrawl;
inline Sound sfxAttack;
inline Sound sfxHit;
inline Sound sfxDefeat;
inline Sound sfxPowerup;
inline Sound sfxExplosion;
inline Sound sfxSelect;

//----------------------------------------------------------------------------------
// Sound Synthesizers
//----------------------------------------------------------------------------------
// Synthesizes a configurable 8-bit procedural Waveform structure directly into a Raylib Sound
inline Sound GenerateProceduralSound(float startFreq, float endFreq, float duration, char waveType, float waveSpeed = 1.0f) {
    int sampleRate = 44100;
    int sampleCount = (int)(sampleRate * duration);
    short *samples = (short *)malloc(sampleCount * sizeof(short));
    
    for (int i = 0; i < sampleCount; i++) {
        float progress = (float)i / sampleCount;
        float currentFreq = startFreq + (endFreq - startFreq) * progress;
        float phaseAngle = (float)i * 2.0f * 3.14159f * currentFreq / sampleRate;
        float ampEnvelope = 1.0f - progress; // Linear decline envelope
        
        float sampleVal = 0.0f;
        if (waveType == 's') { // Sine Wave
            sampleVal = sinf(phaseAngle);
        } else if (waveType == 'q') { // Square Wave
            sampleVal = (sinf(phaseAngle) >= 0.0f) ? 1.0f : -1.0f;
        } else if (waveType == 't') { // Triangle Wave
            sampleVal = (2.0f / 3.14159f) * asinf(sinf(phaseAngle));
        } else if (waveType == 'n') { // Retro Noise/Static
            sampleVal = ((float)rand() / RAND_MAX) * 2.0f - 1.0f;
        }
        
        // Clamp and save
        samples[i] = (short)(sampleVal * 10000.0f * ampEnvelope);
    }
    
    Wave wave = { 0 };
    wave.frameCount = sampleCount;
    wave.sampleRate = sampleRate;
    wave.sampleSize = 16;
    wave.channels = 1;
    wave.data = samples;
    
    Sound sound = LoadSoundFromWave(wave);
    UnloadWave(wave); // Frees local allocation
    return sound;
}

inline void InitChiptunes() {
    InitAudioDevice();
    
    sfxJump = GenerateProceduralSound(240.0f, 580.0f, 0.16f, 't');
    sfxCrawl = GenerateProceduralSound(100.0f, 60.0f, 0.22f, 't');
    sfxAttack = GenerateProceduralSound(80.0f, 900.0f, 0.12f, 'q');
    sfxHit = GenerateProceduralSound(400.0f, 180.0f, 0.10f, 'n');
    sfxDefeat = GenerateProceduralSound(200.0f, 50.0f, 1.20f, 's');
    sfxPowerup = GenerateProceduralSound(440.0f, 880.0f, 0.35f, 's');
    sfxExplosion = GenerateProceduralSound(180.0f, 40.0f, 0.48f, 'n');
    sfxSelect = GenerateProceduralSound(330.0f, 330.0f, 0.08f, 'q');
}

inline void CloseChiptunes() {
    UnloadSound(sfxJump);
    UnloadSound(sfxCrawl);
    UnloadSound(sfxAttack);
    UnloadSound(sfxHit);
    UnloadSound(sfxDefeat);
    UnloadSound(sfxPowerup);
    UnloadSound(sfxExplosion);
    UnloadSound(sfxSelect);
    CloseAudioDevice();
}

inline void PlayGameSFX(Sound snd) {
    if (IsAudioDeviceReady()) {
        PlaySound(snd);
    }
}

#endif // AUDIO_HPP

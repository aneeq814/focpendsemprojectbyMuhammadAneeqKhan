// ============================================================================
// audio.cpp — Procedural Sound Effect Synthesizer & Background Music Player
// ============================================================================
// HOW THIS FILE WORKS (in plain English):
//   Instead of loading 28 separate .wav files from disk, this game generates
//   every sound effect mathematically in code at startup ("procedural audio").
//
//   What is digital audio?
//     Sound is air vibrating over time. To store sound on a computer, we record
//     the speaker's position 44,100 times every second (kSampleRate = 44100).
//     Each measurement is called a "sample":
//       - In our math formulas, each sample is a float from -1.0 to +1.0.
//       - Before handing the sound to raylib, we convert each float sample into
//         a 16-bit signed integer ("PCM" format, stored in a `short` array on
//         the heap using `new[]` and freed with `delete[]`).
//
//   Building blocks used to synthesize all 28 sound effects:
//     1. Sine waves:  sin(2 * pi * frequency * time) creates a pure musical
//                     tone at `frequency` Hz (vibrations per second).
//     2. White noise: random numbers between -1.0 and +1.0 sound like static,
//                     air blasts, or paper tearing.
//     3. Low-pass filter: smooths out white noise so it sounds deep and muffled
//                     (like a gunshot boom or explosion rumble) instead of sharp.
//     4. Exponential decay: multiplying by exp(-time * decayRate) makes a sound
//                     start loud and fade smoothly to silence.
//     5. Soft clipping: tanh(value) gently rounds off peaks that go past +/-1.0
//                     so loud layers (like gunshots) feel punchy without harsh
//                     digital distortion.
//
//   Background music (.mp3 files) is streamed from disk by raylib so we do not
//   have to decompress an entire song into RAM at once.
// ============================================================================

#include "audio.hpp"
#include "range_model.hpp"

#include <cmath>
#include <cstdint>

namespace sr {

namespace {

// Number of audio samples per second (CD-quality mono audio).
const int kSampleRate = 44100;

// Mathematical constants for sine waves (one full wave cycle = 2 * pi radians).
const float kPi = 3.14159265f;
const float kTwoPi = 6.28318530718f;

// Larger streaming buffer (~682 ms per half at 48 kHz) prevents MP3 stutter
// while the menu MP4 background video is decoding.
const int kMusicStreamBufferFrames = 32768;

// Compensates for raylib's built-in stereo pan law (0.6875 -> ~1.0 loudness).
const float kStereoUnityGain = 1.45f;

// ----------------------------------------------------------------------------
// NextNoiseSigned
// ----------------------------------------------------------------------------
// Generates a fast pseudo-random float in the range [-1.0, +1.0) using the
// "xorshift32" algorithm. Because we pass in our own `rngState` seed, every
// sound effect comes out identical every time the game starts.
// ----------------------------------------------------------------------------
float NextNoiseSigned(unsigned int& rngState) {
    std::uint32_t bits = rngState;

    // Scramble the bits with three XOR-and-shift steps (xorshift32 formula).
    bits ^= (bits << 13);
    bits ^= (bits >> 17);
    bits ^= (bits << 5);

    rngState = bits;

    // Take the top 24 bits (an integer from 0 to 16,777,215), scale it to
    // [0.0, 2.0), and subtract 1.0 so the final result sits in [-1.0, +1.0).
    std::uint32_t top24Bits = bits >> 8;
    float zeroToTwo = static_cast<float>(top24Bits) * (2.0f / 16777216.0f);
    float signedSample = zeroToTwo - 1.0f;
    return signedSample;
}

// ----------------------------------------------------------------------------
// FloatToPcmHeap (Dynamic Heap Allocation — Lecture 39)
// ----------------------------------------------------------------------------
// Converts an array of floating-point samples in [-1.0, +1.0] into a newly
// heap-allocated array of 16-bit signed PCM integers (short).
// The caller is responsible for freeing the returned array with `delete[]`.
// ----------------------------------------------------------------------------
short* FloatToPcmHeap(const float* floatSamples, int sampleCount) {
    short* pcmSamples = new short[sampleCount];

    for (int sampleIndex = 0; sampleIndex < sampleCount; ++sampleIndex) {
        float clampedSample = ClampFloat(floatSamples[sampleIndex], -1.0f, 1.0f);
        float scaledSample = clampedSample * 32000.0f;
        pcmSamples[sampleIndex] = static_cast<short>(scaledSample);
    }

    return pcmSamples;
}

// ----------------------------------------------------------------------------
// MakeGunshotPcm
// ----------------------------------------------------------------------------
// Synthesizes a gunshot by layering 4 parts:
//   1. High-frequency crack (fast-fading raw noise)
//   2. Deep blast tail (low-pass filtered noise)
//   3. Low-end punch ("body" sine wave whose pitch drops rapidly)
//   4. Optional metallic ring (bolt/chamber resonance)
// ----------------------------------------------------------------------------
short* MakeGunshotPcm(float durationSeconds,
                      float bodyFrequency,
                      float decayRate,
                      float lowPassAlpha,
                      float punchMix,
                      float metalFrequency,
                      unsigned int seed,
                      int& sampleCount) {
    sampleCount = static_cast<int>(durationSeconds * static_cast<float>(kSampleRate));
    float* floatBuffer = new float[sampleCount];

    // xorshift32 must never start at 0, so fall back to 1 if seed is 0.
    unsigned int rngState = 1u;
    if (seed != 0u) {
        rngState = seed;
    }

    // Running average for our simple 1-pole low-pass filter.
    float lowPassNoise = 0.0f;

    for (int sampleIndex = 0; sampleIndex < sampleCount; ++sampleIndex) {
        float timeSeconds = static_cast<float>(sampleIndex) / static_cast<float>(kSampleRate);

        // Step 1: Generate white noise and smooth it with a low-pass filter.
        // Smaller lowPassAlpha values remove more high frequencies (deeper sound).
        float rawNoise = NextNoiseSigned(rngState);
        lowPassNoise += lowPassAlpha * (rawNoise - lowPassNoise);

        // Step 2: Punchy low-end "thump" whose pitch drops from (bodyFrequency + 38 Hz)
        // down toward 38 Hz right after the trigger is pulled.
        float currentBodyFreq = bodyFrequency * std::exp(-timeSeconds * 18.0f) + 38.0f;
        float bodyWave = std::sin(kTwoPi * currentBodyFreq * timeSeconds);
        float bodyEnvelope = std::exp(-timeSeconds * decayRate * 1.45f);
        float bodyLayer = bodyWave * bodyEnvelope;

        // Step 3: Optional high metallic click/ring from the weapon's slide or action.
        float metalLayer = 0.0f;
        if (metalFrequency > 0.0f) {
            float metalWave = std::sin(kTwoPi * metalFrequency * timeSeconds);
            float metalEnvelope = std::exp(-timeSeconds * 42.0f);
            metalLayer = metalWave * metalEnvelope * 0.16f;
        }

        // Step 4: Combine sharp crack + muffled blast + body punch + metallic ring.
        float crackLayer = rawNoise * std::exp(-timeSeconds * 95.0f) * 0.85f;
        float blastLayer = lowPassNoise * std::exp(-timeSeconds * decayRate) * 0.85f;
        float mixedSample = crackLayer + blastLayer + (bodyLayer * punchMix) + metalLayer;

        // Step 5: Soft-clip with tanh so the loud mix stays punchy without clipping.
        floatBuffer[sampleIndex] = std::tanh(mixedSample * 1.75f) * 0.92f;
    }

    short* pcmSamples = FloatToPcmHeap(floatBuffer, sampleCount);
    delete[] floatBuffer;
    return pcmSamples;
}

// ----------------------------------------------------------------------------
// MakePaperHitPcm
// ----------------------------------------------------------------------------
// Synthesizes a paper target hit:
//   - Normal hit: short paper tear + cardboard thump
//   - Bullseye hit: adds a bright two-tone bell chime (D6 + A6)
//   - Bonus hit: adds a celebratory ascending two-step chime
// ----------------------------------------------------------------------------
short* MakePaperHitPcm(bool isBullseye, bool isBonus, int& sampleCount) {
    float durationSeconds = 0.09f;
    if (isBonus) {
        durationSeconds = 0.34f;
    } else if (isBullseye) {
        durationSeconds = 0.28f;
    }

    sampleCount = static_cast<int>(durationSeconds * static_cast<float>(kSampleRate));
    float* floatBuffer = new float[sampleCount];

    unsigned int rngState = 0x2468u;
    if (isBullseye) {
        rngState = 0x1357u;
    }

    float lowPassNoise = 0.0f;

    for (int sampleIndex = 0; sampleIndex < sampleCount; ++sampleIndex) {
        float timeSeconds = static_cast<float>(sampleIndex) / static_cast<float>(kSampleRate);

        // Step 1: Filtered noise for the bullet punching through paper.
        float rawNoise = NextNoiseSigned(rngState);
        lowPassNoise += 0.28f * (rawNoise - lowPassNoise);
        float paperTear = lowPassNoise * std::exp(-timeSeconds * 48.0f) * 0.72f;

        // Step 2: Low 170 Hz thump for the cardboard backing.
        float cardboardWave = std::sin(kTwoPi * 170.0f * timeSeconds);
        float cardboardThump = cardboardWave * std::exp(-timeSeconds * 52.0f) * 0.35f;

        float mixedSample = paperTear + cardboardThump;

        // Step 3: Optional bullseye bell chime (1174.66 Hz + 1760 Hz).
        if (isBullseye) {
            float bellMain = std::sin(kTwoPi * 1174.66f * timeSeconds) * 0.40f;
            float bellOver = std::sin(kTwoPi * 1760.0f * timeSeconds) * 0.22f;
            float bellEnvelope = std::exp(-timeSeconds * 12.0f);
            mixedSample += (bellMain + bellOver) * bellEnvelope;
        }

        // Step 4: Optional bonus target sparkle (two staggered chords).
        if (isBonus) {
            float firstChime = std::sin(kTwoPi * 880.0f * timeSeconds) * std::exp(-timeSeconds * 10.0f);

            float secondChimeTime = timeSeconds - 0.055f;
            float secondChime = 0.0f;
            if (secondChimeTime >= 0.0f) {
                float highNoteA = std::sin(kTwoPi * 1318.5f * secondChimeTime);
                float highNoteB = 0.6f * std::sin(kTwoPi * 1760.0f * secondChimeTime);
                float secondEnvelope = std::exp(-secondChimeTime * 9.0f);
                secondChime = (highNoteA + highNoteB) * secondEnvelope;
            }

            mixedSample += (firstChime * 0.35f) + (secondChime * 0.38f);
        }

        floatBuffer[sampleIndex] = std::tanh(mixedSample * 1.15f) * 0.85f;
    }

    short* pcmSamples = FloatToPcmHeap(floatBuffer, sampleCount);
    delete[] floatBuffer;
    return pcmSamples;
}

// ----------------------------------------------------------------------------
// MakeToneClickPcm
// ----------------------------------------------------------------------------
// General-purpose short click/beep generator used for UI buttons, dry fire,
// countdown ticks, typewriter keys, and miss thuds. Blends two sine tones
// (`freqA` and `freqB`) with white noise using `noiseMix`.
// ----------------------------------------------------------------------------
short* MakeToneClickPcm(float durationSeconds,
                        float freqA,
                        float freqB,
                        float decayRate,
                        float noiseMix,
                        unsigned int seed,
                        int& sampleCount) {
    sampleCount = static_cast<int>(durationSeconds * static_cast<float>(kSampleRate));
    float* floatBuffer = new float[sampleCount];

    unsigned int rngState = 1u;
    if (seed != 0u) {
        rngState = seed;
    }

    for (int sampleIndex = 0; sampleIndex < sampleCount; ++sampleIndex) {
        float timeSeconds = static_cast<float>(sampleIndex) / static_cast<float>(kSampleRate);

        // Blend two pure sine tones (65% first frequency, 35% second frequency).
        float primaryWave = 0.65f * std::sin(kTwoPi * freqA * timeSeconds);
        float secondaryWave = 0.35f * std::sin(kTwoPi * freqB * timeSeconds);
        float combinedTone = primaryWave + secondaryWave;

        // Apply exponential fade-out to both the tone part and the noise part.
        float toneEnvelope = std::exp(-timeSeconds * decayRate);
        float toneLayer = combinedTone * (1.0f - noiseMix) * toneEnvelope;

        float rawNoise = NextNoiseSigned(rngState);
        float noiseEnvelope = std::exp(-timeSeconds * decayRate * 1.4f);
        float noiseLayer = rawNoise * noiseMix * noiseEnvelope;

        floatBuffer[sampleIndex] = (toneLayer + noiseLayer) * 0.82f;
    }

    short* pcmSamples = FloatToPcmHeap(floatBuffer, sampleCount);
    delete[] floatBuffer;
    return pcmSamples;
}

// ----------------------------------------------------------------------------
// MakeReloadPcm
// ----------------------------------------------------------------------------
// Synthesizes a two-part mechanical magazine sound:
//   - isFinish == false: magazine eject / release clicks (lower pitch)
//   - isFinish == true:  magazine lock / bolt rack clicks (brighter pitch)
// ----------------------------------------------------------------------------
short* MakeReloadPcm(bool isFinish, int& sampleCount) {
    float durationSeconds = 0.16f;
    unsigned int rngState = 0x7766u;
    float firstClickFreq = 920.0f;
    float secondClickDelay = 0.05f;
    float secondClickFreq = 640.0f;

    if (isFinish) {
        durationSeconds = 0.20f;
        rngState = 0x9988u;
        firstClickFreq = 1450.0f;
        secondClickDelay = 0.065f;
        secondClickFreq = 2150.0f;
    }

    sampleCount = static_cast<int>(durationSeconds * static_cast<float>(kSampleRate));
    float* floatBuffer = new float[sampleCount];

    for (int sampleIndex = 0; sampleIndex < sampleCount; ++sampleIndex) {
        float timeSeconds = static_cast<float>(sampleIndex) / static_cast<float>(kSampleRate);

        // First mechanical click right at t = 0.
        float firstTone = std::sin(kTwoPi * firstClickFreq * timeSeconds);
        float firstNoise = 0.5f * NextNoiseSigned(rngState);
        float firstClick = (firstTone + firstNoise) * std::exp(-timeSeconds * 65.0f);

        // Second mechanical click delayed by `secondClickDelay` seconds.
        float secondClickTime = timeSeconds - secondClickDelay;
        float secondClick = 0.0f;
        if (secondClickTime > 0.0f) {
            float secondTone = std::sin(kTwoPi * secondClickFreq * secondClickTime) * 0.55f;
            float secondNoise = 0.65f * NextNoiseSigned(rngState);
            secondClick = (secondTone + secondNoise) * std::exp(-secondClickTime * 52.0f);
        }

        float mixedSample = (firstClick * 0.55f) + (secondClick * 0.72f);
        floatBuffer[sampleIndex] = std::tanh(mixedSample * 1.2f) * 0.8f;
    }

    short* pcmSamples = FloatToPcmHeap(floatBuffer, sampleCount);
    delete[] floatBuffer;
    return pcmSamples;
}

// ----------------------------------------------------------------------------
// MakeStreakPcm
// ----------------------------------------------------------------------------
// Plays a quick 3-note rising arpeggio (D5 -> A5 -> D6) when the player builds
// a hit streak. Each note starts 0.065 seconds after the previous one.
// ----------------------------------------------------------------------------
short* MakeStreakPcm(int& sampleCount) {
    sampleCount = static_cast<int>(0.32f * static_cast<float>(kSampleRate));
    float* floatBuffer = new float[sampleCount];

    const float noteFrequencies[3] = {587.33f, 880.0f, 1174.66f};
    const float noteStartTimes[3] = {0.0f, 0.065f, 0.13f};

    for (int sampleIndex = 0; sampleIndex < sampleCount; ++sampleIndex) {
        float timeSeconds = static_cast<float>(sampleIndex) / static_cast<float>(kSampleRate);
        float mixedSample = 0.0f;

        for (int noteIndex = 0; noteIndex < 3; ++noteIndex) {
            if (timeSeconds >= noteStartTimes[noteIndex]) {
                float noteElapsed = timeSeconds - noteStartTimes[noteIndex];
                float baseFreq = noteFrequencies[noteIndex];

                // Combine the fundamental note with a softer octave harmonic (2x frequency).
                float fundamentalWave = std::sin(kTwoPi * baseFreq * noteElapsed);
                float octaveWave = 0.3f * std::sin(kTwoPi * baseFreq * 2.0f * noteElapsed);
                float noteEnvelope = std::exp(-noteElapsed * 12.0f);

                mixedSample += (fundamentalWave + octaveWave) * noteEnvelope * 0.34f;
            }
        }

        floatBuffer[sampleIndex] = ClampFloat(mixedSample, -1.0f, 1.0f);
    }

    short* pcmSamples = FloatToPcmHeap(floatBuffer, sampleCount);
    delete[] floatBuffer;
    return pcmSamples;
}

// ----------------------------------------------------------------------------
// MakeStampPcm
// ----------------------------------------------------------------------------
// Heavy rubber-stamp thud played when the final grade is stamped onto the
// results clipboard. Combines a low pitch-dropping thump with muffled noise.
// ----------------------------------------------------------------------------
short* MakeStampPcm(int& sampleCount) {
    sampleCount = static_cast<int>(0.24f * static_cast<float>(kSampleRate));
    float* floatBuffer = new float[sampleCount];

    unsigned int rngState = 0x55aau;
    float lowPassNoise = 0.0f;

    for (int sampleIndex = 0; sampleIndex < sampleCount; ++sampleIndex) {
        float timeSeconds = static_cast<float>(sampleIndex) / static_cast<float>(kSampleRate);

        // Heavily muffled noise (lowPassAlpha = 0.12) simulates paper/desk impact.
        float rawNoise = NextNoiseSigned(rngState);
        lowPassNoise += 0.12f * (rawNoise - lowPassNoise);

        // Deep bass thump dropping from ~142 Hz down to 32 Hz.
        float thumpFrequency = 110.0f * std::exp(-timeSeconds * 14.0f) + 32.0f;
        float thumpWave = std::sin(kTwoPi * thumpFrequency * timeSeconds);
        float thumpLayer = thumpWave * std::exp(-timeSeconds * 18.0f);

        float impactNoiseLayer = lowPassNoise * std::exp(-timeSeconds * 25.0f) * 0.75f;
        float mixedSample = (thumpLayer * 0.95f) + impactNoiseLayer;

        floatBuffer[sampleIndex] = std::tanh(mixedSample * 1.4f) * 0.9f;
    }

    short* pcmSamples = FloatToPcmHeap(floatBuffer, sampleCount);
    delete[] floatBuffer;
    return pcmSamples;
}

// ----------------------------------------------------------------------------
// MakeArmorClangPcm
// ----------------------------------------------------------------------------
// Metallic impact sound for armored targets:
//   - isShatter == false: sharp steel clang (armor absorbed the shot)
//   - isShatter == true:  longer clang + debris crunch + break chime
// ----------------------------------------------------------------------------
short* MakeArmorClangPcm(bool isShatter, int& sampleCount) {
    float durationSeconds = 0.22f;
    unsigned int rngState = 0x44ddu;
    float ringDecayRate = 18.0f;
    float crunchDecayRate = 60.0f;
    float crunchGain = 0.32f;

    if (isShatter) {
        durationSeconds = 0.30f;
        rngState = 0x33ccu;
        ringDecayRate = 14.0f;
        crunchDecayRate = 26.0f;
        crunchGain = 0.58f;
    }

    sampleCount = static_cast<int>(durationSeconds * static_cast<float>(kSampleRate));
    float* floatBuffer = new float[sampleCount];

    for (int sampleIndex = 0; sampleIndex < sampleCount; ++sampleIndex) {
        float timeSeconds = static_cast<float>(sampleIndex) / static_cast<float>(kSampleRate);

        // Three non-harmonic high frequencies create a realistic steel "ping".
        float overtone1 = std::sin(kTwoPi * 1680.0f * timeSeconds) * 0.42f;
        float overtone2 = std::sin(kTwoPi * 2415.0f * timeSeconds) * 0.32f;
        float overtone3 = std::sin(kTwoPi * 3620.0f * timeSeconds) * 0.20f;
        float metallicPing = overtone1 + overtone2 + overtone3;

        float ringLayer = metallicPing * std::exp(-timeSeconds * ringDecayRate);

        // Short burst of white noise adds the sharp impact/shatter crunch.
        float rawNoise = NextNoiseSigned(rngState);
        float crunchLayer = rawNoise * std::exp(-timeSeconds * crunchDecayRate) * crunchGain;

        // Extra bright E6 chime when the armor plate finally breaks off.
        float shatterChimeLayer = 0.0f;
        if (isShatter) {
            float chimeWave = std::sin(kTwoPi * 1318.5f * timeSeconds);
            shatterChimeLayer = chimeWave * std::exp(-timeSeconds * 11.0f) * 0.32f;
        }

        float mixedSample = ringLayer + crunchLayer + shatterChimeLayer;
        floatBuffer[sampleIndex] = std::tanh(mixedSample * 1.35f) * 0.88f;
    }

    short* pcmSamples = FloatToPcmHeap(floatBuffer, sampleCount);
    delete[] floatBuffer;
    return pcmSamples;
}

// ----------------------------------------------------------------------------
// MakeHostagePenaltyPcm
// ----------------------------------------------------------------------------
// Harsh two-tone game-show buzzer (210 Hz -> 155 Hz) played if the player
// accidentally shoots a civilian hostage target.
// ----------------------------------------------------------------------------
short* MakeHostagePenaltyPcm(int& sampleCount) {
    sampleCount = static_cast<int>(0.34f * static_cast<float>(kSampleRate));
    float* floatBuffer = new float[sampleCount];

    for (int sampleIndex = 0; sampleIndex < sampleCount; ++sampleIndex) {
        float timeSeconds = static_cast<float>(sampleIndex) / static_cast<float>(kSampleRate);

        // Drop from 210 Hz to 155 Hz halfway through the buzzer.
        float buzzerFrequency = 155.0f;
        if (timeSeconds < 0.16f) {
            buzzerFrequency = 210.0f;
        }

        // Square wave (+0.65 or -0.65) gives a harsh, unmistakable buzzer timbre.
        float sineCheck = std::sin(kTwoPi * buzzerFrequency * timeSeconds);
        float squareWave = -0.65f;
        if (sineCheck >= 0.0f) {
            squareWave = 0.65f;
        }

        // Slightly detuned 1.49x harmonic makes the buzzer sound dissonant.
        float dissonantHarmonic = std::sin(kTwoPi * (buzzerFrequency * 1.49f) * timeSeconds) * 0.35f;

        // Brief volume dip around 0.16 s separates the first beep from the second.
        float gapScale = 1.0f;
        if (timeSeconds > 0.15f && timeSeconds < 0.175f) {
            gapScale = 0.2f;
        }
        float envelope = std::exp(-timeSeconds * 5.2f) * gapScale;

        float mixedSample = (squareWave + dissonantHarmonic) * envelope;
        floatBuffer[sampleIndex] = std::tanh(mixedSample * 1.15f) * 0.78f;
    }

    short* pcmSamples = FloatToPcmHeap(floatBuffer, sampleCount);
    delete[] floatBuffer;
    return pcmSamples;
}

// ----------------------------------------------------------------------------
// MakeActiveReloadOkPcm
// ----------------------------------------------------------------------------
// Crisp mechanical snap followed by a bright C6+G6 confirmation chord when
// the player nails the active-reload sweet spot.
// ----------------------------------------------------------------------------
short* MakeActiveReloadOkPcm(int& sampleCount) {
    sampleCount = static_cast<int>(0.24f * static_cast<float>(kSampleRate));
    float* floatBuffer = new float[sampleCount];

    unsigned int rngState = 0x7171u;

    for (int sampleIndex = 0; sampleIndex < sampleCount; ++sampleIndex) {
        float timeSeconds = static_cast<float>(sampleIndex) / static_cast<float>(kSampleRate);

        // Part 1: Fast crisp snap at t = 0.
        float snapTone = std::sin(kTwoPi * 1850.0f * timeSeconds) * 0.5f;
        float snapNoise = NextNoiseSigned(rngState) * 0.45f;
        float snapLayer = (snapTone + snapNoise) * std::exp(-timeSeconds * 75.0f);

        // Part 2: Musical fifth chord (1046.5 Hz + 1567.98 Hz) starting at 0.045 s.
        float lockElapsed = timeSeconds - 0.045f;
        float lockLayer = 0.0f;
        if (lockElapsed > 0.0f) {
            float noteC6 = std::sin(kTwoPi * 1046.5f * lockElapsed) * 0.45f;
            float noteG6 = std::sin(kTwoPi * 1567.98f * lockElapsed) * 0.40f;
            lockLayer = (noteC6 + noteG6) * std::exp(-lockElapsed * 13.0f);
        }

        float mixedSample = snapLayer + lockLayer;
        floatBuffer[sampleIndex] = std::tanh(mixedSample * 1.25f) * 0.86f;
    }

    short* pcmSamples = FloatToPcmHeap(floatBuffer, sampleCount);
    delete[] floatBuffer;
    return pcmSamples;
}

// ----------------------------------------------------------------------------
// MakeReloadJamPcm
// ----------------------------------------------------------------------------
// Dull metallic clunk followed by a low scrape when the player misses the
// active-reload timing window and jams the gun.
// ----------------------------------------------------------------------------
short* MakeReloadJamPcm(int& sampleCount) {
    sampleCount = static_cast<int>(0.22f * static_cast<float>(kSampleRate));
    float* floatBuffer = new float[sampleCount];

    unsigned int rngState = 0x8282u;

    for (int sampleIndex = 0; sampleIndex < sampleCount; ++sampleIndex) {
        float timeSeconds = static_cast<float>(sampleIndex) / static_cast<float>(kSampleRate);

        // Part 1: Heavy low clunk at t = 0.
        float clunkToneA = std::sin(kTwoPi * 310.0f * timeSeconds) * 0.6f;
        float clunkToneB = std::sin(kTwoPi * 440.0f * timeSeconds) * 0.35f;
        float clunkNoise = NextNoiseSigned(rngState) * 0.5f;
        float clunkLayer = (clunkToneA + clunkToneB + clunkNoise) * std::exp(-timeSeconds * 32.0f);

        // Part 2: Rough low scrape starting at 0.07 s.
        float scrapeElapsed = timeSeconds - 0.07f;
        float scrapeLayer = 0.0f;
        if (scrapeElapsed > 0.0f) {
            float scrapeTone = std::sin(kTwoPi * 195.0f * scrapeElapsed) * 0.55f;
            float scrapeNoise = NextNoiseSigned(rngState) * 0.35f;
            scrapeLayer = (scrapeTone + scrapeNoise) * std::exp(-scrapeElapsed * 22.0f);
        }

        float mixedSample = clunkLayer + scrapeLayer;
        floatBuffer[sampleIndex] = std::tanh(mixedSample * 1.3f) * 0.82f;
    }

    short* pcmSamples = FloatToPcmHeap(floatBuffer, sampleCount);
    delete[] floatBuffer;
    return pcmSamples;
}

// ----------------------------------------------------------------------------
// MakeLifeLostPcm
// ----------------------------------------------------------------------------
// Descending double-pulse warning tone played when an enemy target escapes
// or damages the player in Survival mode.
// ----------------------------------------------------------------------------
short* MakeLifeLostPcm(int& sampleCount) {
    sampleCount = static_cast<int>(0.36f * static_cast<float>(kSampleRate));
    float* floatBuffer = new float[sampleCount];

    for (int sampleIndex = 0; sampleIndex < sampleCount; ++sampleIndex) {
        float timeSeconds = static_cast<float>(sampleIndex) / static_cast<float>(kSampleRate);

        // Pitch slides steadily downward from 520 Hz toward ~286 Hz.
        float frequency = 520.0f - (timeSeconds * 650.0f);

        // Two distinct pulses: [0.00..0.14 s] and [0.18..0.34 s], silent in between.
        bool inFirstPulse = (timeSeconds < 0.14f);
        bool inSecondPulse = (timeSeconds > 0.18f && timeSeconds < 0.34f);
        float pulseGate = 0.0f;
        if (inFirstPulse || inSecondPulse) {
            pulseGate = 1.0f;
        }

        float mainWave = std::sin(kTwoPi * frequency * timeSeconds) * 0.7f;
        float subOctaveWave = std::sin(kTwoPi * frequency * 0.5f * timeSeconds) * 0.3f;
        float envelope = std::exp(-timeSeconds * 3.2f);
        float mixedSample = (mainWave + subOctaveWave) * pulseGate * envelope;

        floatBuffer[sampleIndex] = std::tanh(mixedSample * 1.25f) * 0.80f;
    }

    short* pcmSamples = FloatToPcmHeap(floatBuffer, sampleCount);
    delete[] floatBuffer;
    return pcmSamples;
}

// ----------------------------------------------------------------------------
// MakeExplosionPcm
// ----------------------------------------------------------------------------
// Big red-barrel explosion combining a sub-bass boom, an initial sharp crack,
// and a long deep low-pass filtered rumble.
// ----------------------------------------------------------------------------
short* MakeExplosionPcm(int& sampleCount) {
    sampleCount = static_cast<int>(0.58f * static_cast<float>(kSampleRate));
    float* floatBuffer = new float[sampleCount];

    unsigned int rngState = 0xbeef42u;
    float lowPassNoise = 0.0f;

    for (int sampleIndex = 0; sampleIndex < sampleCount; ++sampleIndex) {
        float timeSeconds = static_cast<float>(sampleIndex) / static_cast<float>(kSampleRate);

        // Very heavy low-pass filter (alpha = 0.07) creates deep thunderous rumble.
        float rawNoise = NextNoiseSigned(rngState);
        lowPassNoise += 0.07f * (rawNoise - lowPassNoise);

        // Layer 1: Pitch-dropping sub-bass boom (120 Hz -> 28 Hz).
        float boomFrequency = 92.0f * std::exp(-timeSeconds * 6.5f) + 28.0f;
        float boomLayer = std::sin(kTwoPi * boomFrequency * timeSeconds) * std::exp(-timeSeconds * 4.8f);

        // Layer 2: Sharp initial blast crack.
        float crackLayer = rawNoise * std::exp(-timeSeconds * 28.0f) * 0.70f;

        // Layer 3: Long low-frequency rumble tail.
        float rumbleLayer = lowPassNoise * std::exp(-timeSeconds * 4.2f) * 1.15f;

        float mixedSample = (boomLayer * 0.95f) + crackLayer + rumbleLayer;
        floatBuffer[sampleIndex] = std::tanh(mixedSample * 1.55f) * 0.94f;
    }

    short* pcmSamples = FloatToPcmHeap(floatBuffer, sampleCount);
    delete[] floatBuffer;
    return pcmSamples;
}

// ----------------------------------------------------------------------------
// MakeBulletTimePcm
// ----------------------------------------------------------------------------
// Sci-fi slow-motion "power down" whoosh. Uses phase accumulation (`phase +=
// 2*pi*freq / sampleRate`) so the frequency sweep stays completely smooth.
// ----------------------------------------------------------------------------
short* MakeBulletTimePcm(int& sampleCount) {
    sampleCount = static_cast<int>(0.52f * static_cast<float>(kSampleRate));
    float* floatBuffer = new float[sampleCount];

    float phasePrimary = 0.0f;
    float phaseFifth = 0.0f;

    for (int sampleIndex = 0; sampleIndex < sampleCount; ++sampleIndex) {
        float timeSeconds = static_cast<float>(sampleIndex) / static_cast<float>(kSampleRate);

        // Smooth pitch drop from 1040 Hz down toward 120 Hz.
        float currentFrequency = 920.0f * std::exp(-timeSeconds * 4.2f) + 120.0f;

        // Advance each oscillator's phase angle by one sample's worth of rotation.
        phasePrimary += kTwoPi * currentFrequency / static_cast<float>(kSampleRate);
        phaseFifth += kTwoPi * (currentFrequency * 1.5f) / static_cast<float>(kSampleRate);

        // Smooth 0.06 s fade-in curve multiplied by a long exponential fade-out.
        float fadeInProgress = ClampFloat(timeSeconds / 0.06f, 0.0f, 1.0f);
        float fadeInCurve = std::sin(kPi * fadeInProgress * 0.5f);
        float fadeOutCurve = std::exp(-timeSeconds * 3.8f);
        float envelope = fadeInCurve * fadeOutCurve;

        float shimmerWave = (std::sin(phasePrimary) * 0.62f) + (std::sin(phaseFifth) * 0.34f);
        floatBuffer[sampleIndex] = std::tanh(shimmerWave * envelope * 1.35f) * 0.85f;
    }

    short* pcmSamples = FloatToPcmHeap(floatBuffer, sampleCount);
    delete[] floatBuffer;
    return pcmSamples;
}

// ----------------------------------------------------------------------------
// MakeBossAlarmPcm
// ----------------------------------------------------------------------------
// Pulsing brassy siren played when a boss wave enters the range. Modulates a
// 3-harmonic horn tone up and down at 3.7 Hz and chops it into 0.27 s bursts.
// ----------------------------------------------------------------------------
short* MakeBossAlarmPcm(int& sampleCount) {
    sampleCount = static_cast<int>(0.55f * static_cast<float>(kSampleRate));
    float* floatBuffer = new float[sampleCount];

    for (int sampleIndex = 0; sampleIndex < sampleCount; ++sampleIndex) {
        float timeSeconds = static_cast<float>(sampleIndex) / static_cast<float>(kSampleRate);

        // Repeat a 0.27-second siren pulse: loud for 0.21 s, quiet for 0.06 s.
        float cycleTime = std::fmod(timeSeconds, 0.27f);
        float gateLevel = 0.08f;
        if (cycleTime < 0.21f) {
            gateLevel = 1.0f;
        }

        // Wobble the siren pitch between 110 Hz and 260 Hz.
        float wobbleFrequency = 185.0f + (75.0f * std::sin(kTwoPi * 3.7f * timeSeconds));

        // Stack 1st, 2nd, and 3rd harmonics to create a harsh brass horn timbre.
        float harmonic1 = std::sin(kTwoPi * wobbleFrequency * timeSeconds) * 0.55f;
        float harmonic2 = std::sin(kTwoPi * wobbleFrequency * 2.0f * timeSeconds) * 0.28f;
        float harmonic3 = std::sin(kTwoPi * wobbleFrequency * 3.0f * timeSeconds) * 0.14f;
        float hornWave = harmonic1 + harmonic2 + harmonic3;

        float envelope = std::exp(-timeSeconds * 1.4f);
        floatBuffer[sampleIndex] = std::tanh(hornWave * gateLevel * envelope * 1.4f) * 0.82f;
    }

    short* pcmSamples = FloatToPcmHeap(floatBuffer, sampleCount);
    delete[] floatBuffer;
    return pcmSamples;
}

}  // namespace

// ============================================================================
// AudioEngine Implementation
// ============================================================================

void AudioEngine::Init(bool noAudio,
                       const std::string& musicPath,
                       const std::string& menuMusicPath,
                       bool startMuted,
                       bool sfxEnabled) {
    // Clean up any previously loaded audio before re-initializing.
    Shutdown();

    musicMuted_ = startMuted;
    sfxEnabled_ = sfxEnabled;
    musicStatus_ = "Music not supplied: assets/gta6_theme.mp3";

    if (!noAudio) {
        InitAudioDevice();
        audioReady_ = IsAudioDeviceReady();
    }

    if (audioReady_) {
        SetMasterVolume(masterVolume_);
        SetAudioStreamBufferSizeDefault(kMusicStreamBufferFrames);
        SynthesizeAll();
    }

    // Load optional Main Menu MP3 music stream if the file exists.
    if (audioReady_ && !menuMusicPath.empty() && FileExists(menuMusicPath.c_str())) {
        menuMusic_ = LoadMusicStream(menuMusicPath.c_str());
        menuMusicLoaded_ = (menuMusic_.ctxData != nullptr);
        if (menuMusicLoaded_) {
            menuMusic_.looping = true;
            SetMusicVolume(menuMusic_, musicVolume_ * kStereoUnityGain);
        }
    }

    // Load optional End Screen MP3 music stream and update the status string.
    if (audioReady_ && !musicPath.empty() && FileExists(musicPath.c_str())) {
        endScreenMusic_ = LoadMusicStream(musicPath.c_str());
        musicLoaded_ = (endScreenMusic_.ctxData != nullptr);
        if (musicLoaded_) {
            endScreenMusic_.looping = true;
            SetMusicVolume(endScreenMusic_, musicVolume_ * kStereoUnityGain);
            musicStatus_ = "RESULTS MUSIC  /  M to mute or unmute";
        } else {
            musicStatus_ = "Music could not be decoded; continuing with synthesized SFX.";
        }
    } else if (!audioReady_) {
        if (noAudio) {
            musicStatus_ = "Audio disabled (--no-audio)";
        } else {
            musicStatus_ = "No audio device; continuing silently.";
        }
    }
}

void AudioEngine::LoadAndFreePcm(SoundId id, short* samples, int sampleCount, float baseVolume) {
    if (audioReady_ && samples != nullptr && sampleCount > 0) {
        // Describe our raw 16-bit mono PCM array using raylib's Wave struct.
        Wave wave = {};
        wave.frameCount = static_cast<unsigned int>(sampleCount);
        wave.sampleRate = static_cast<unsigned int>(kSampleRate);
        wave.sampleSize = 16;
        wave.channels = 1;
        wave.data = samples;

        SoundSlot& slot = slots_[id];
        slot.base = LoadSoundFromWave(wave);
        slot.baseVolume = baseVolume;
        SetSoundVolume(slot.base, baseVolume * sfxVolume_);

        // Create 4 playable aliases that share the same audio buffer in memory.
        // This lets rapid gunshots overlap without cutting each other off.
        for (int aliasIndex = 0; aliasIndex < kAudioPolyphony; ++aliasIndex) {
            slot.aliases[aliasIndex] = LoadSoundAlias(slot.base);
            SetSoundVolume(slot.aliases[aliasIndex], baseVolume * sfxVolume_);
        }

        slot.cursor = 0;
        slot.loaded = true;
    }

    // Always free the temporary heap buffer created by FloatToPcmHeap().
    delete[] samples;
}

void AudioEngine::SynthesizeAll() {
    // Table of synthesis parameters for all 6 firearms.
    struct GunSpec {
        SoundId id;
        float durationSeconds;
        float bodyFrequency;
        float decayRate;
        float lowPassAlpha;
        float punchMix;
        float metalFrequency;
        float baseVolume;
        unsigned int seed;
    };

    const GunSpec gunSpecs[6] = {
        {SND_GUN_P9,       0.16f, 220.0f, 26.0f, 0.38f, 0.45f, 1850.0f, 0.55f, 101u},
        {SND_GUN_SMG,      0.11f, 280.0f, 34.0f, 0.46f, 0.35f, 2400.0f, 0.45f, 202u},
        {SND_GUN_AR,       0.19f, 185.0f, 21.0f, 0.32f, 0.55f, 1600.0f, 0.54f, 303u},
        {SND_GUN_SHOTGUN,  0.35f, 105.0f, 11.5f, 0.22f, 0.85f,  620.0f, 0.72f, 404u},
        {SND_GUN_DMR,      0.26f, 155.0f, 15.0f, 0.28f, 0.65f, 2100.0f, 0.64f, 505u},
        {SND_GUN_REVOLVER, 0.32f, 125.0f, 12.5f, 0.24f, 0.80f, 1320.0f, 0.70f, 606u}
    };

    // Table of synthesis parameters for the 6 simple click/tone effects.
    struct ToneSpec {
        SoundId id;
        float durationSeconds;
        float freqA;
        float freqB;
        float decayRate;
        float noiseMix;
        float baseVolume;
        unsigned int seed;
    };

    const ToneSpec toneSpecs[6] = {
        {SND_MISS_THUD,      0.080f,  115.0f,   74.0f,  36.0f, 0.65f, 0.32f,  707u},
        {SND_DRY_FIRE,       0.045f, 2200.0f, 3400.0f,  85.0f, 0.50f, 0.48f,  808u},
        {SND_UI_HOVER,       0.025f,  920.0f, 1380.0f, 130.0f, 0.10f, 0.14f,  909u},
        {SND_UI_CLICK,       0.045f,  640.0f, 1280.0f,  72.0f, 0.20f, 0.32f, 1010u},
        {SND_COUNTDOWN_TICK, 0.075f,  980.0f, 1960.0f,  34.0f, 0.05f, 0.36f, 1111u},
        {SND_TYPEWRITER_KEY, 0.032f, 1650.0f, 2900.0f, 105.0f, 0.65f, 0.24f, 1212u}
    };

    int sampleCount = 0;
    short* pcmSamples = nullptr;

    // 1. Synthesize all 6 weapon gunshots.
    for (int gunIndex = 0; gunIndex < 6; ++gunIndex) {
        const GunSpec& spec = gunSpecs[gunIndex];
        pcmSamples = MakeGunshotPcm(spec.durationSeconds,
                                    spec.bodyFrequency,
                                    spec.decayRate,
                                    spec.lowPassAlpha,
                                    spec.punchMix,
                                    spec.metalFrequency,
                                    spec.seed,
                                    sampleCount);
        LoadAndFreePcm(spec.id, pcmSamples, sampleCount, spec.baseVolume);
    }

    // 2. Synthesize all 6 short click/tone effects.
    for (int toneIndex = 0; toneIndex < 6; ++toneIndex) {
        const ToneSpec& spec = toneSpecs[toneIndex];
        pcmSamples = MakeToneClickPcm(spec.durationSeconds,
                                      spec.freqA,
                                      spec.freqB,
                                      spec.decayRate,
                                      spec.noiseMix,
                                      spec.seed,
                                      sampleCount);
        LoadAndFreePcm(spec.id, pcmSamples, sampleCount, spec.baseVolume);
    }

    // 3. Synthesize target hits, reloads, and gameplay feedback sounds.
    pcmSamples = MakePaperHitPcm(false, false, sampleCount);
    LoadAndFreePcm(SND_HIT_PAPER, pcmSamples, sampleCount, 0.48f);

    pcmSamples = MakePaperHitPcm(true, false, sampleCount);
    LoadAndFreePcm(SND_HIT_BULLSEYE, pcmSamples, sampleCount, 0.56f);

    pcmSamples = MakePaperHitPcm(true, true, sampleCount);
    LoadAndFreePcm(SND_HIT_BONUS, pcmSamples, sampleCount, 0.60f);

    pcmSamples = MakeReloadPcm(false, sampleCount);
    LoadAndFreePcm(SND_RELOAD_START, pcmSamples, sampleCount, 0.52f);

    pcmSamples = MakeReloadPcm(true, sampleCount);
    LoadAndFreePcm(SND_RELOAD_FINISH, pcmSamples, sampleCount, 0.58f);

    pcmSamples = MakeStampPcm(sampleCount);
    LoadAndFreePcm(SND_STAMP_THUD, pcmSamples, sampleCount, 0.72f);

    pcmSamples = MakeStreakPcm(sampleCount);
    LoadAndFreePcm(SND_STREAK_UP, pcmSamples, sampleCount, 0.46f);

    pcmSamples = MakeArmorClangPcm(false, sampleCount);
    LoadAndFreePcm(SND_ARMOR_CLANG, pcmSamples, sampleCount, 0.62f);

    pcmSamples = MakeArmorClangPcm(true, sampleCount);
    LoadAndFreePcm(SND_ARMOR_BREAK, pcmSamples, sampleCount, 0.66f);

    pcmSamples = MakeHostagePenaltyPcm(sampleCount);
    LoadAndFreePcm(SND_HOSTAGE_PENALTY, pcmSamples, sampleCount, 0.62f);

    pcmSamples = MakeActiveReloadOkPcm(sampleCount);
    LoadAndFreePcm(SND_ACTIVE_RELOAD_OK, pcmSamples, sampleCount, 0.62f);

    pcmSamples = MakeReloadJamPcm(sampleCount);
    LoadAndFreePcm(SND_RELOAD_JAM, pcmSamples, sampleCount, 0.58f);

    pcmSamples = MakeLifeLostPcm(sampleCount);
    LoadAndFreePcm(SND_LIFE_LOST, pcmSamples, sampleCount, 0.60f);

    pcmSamples = MakeExplosionPcm(sampleCount);
    LoadAndFreePcm(SND_EXPLOSION, pcmSamples, sampleCount, 0.76f);

    pcmSamples = MakeBulletTimePcm(sampleCount);
    LoadAndFreePcm(SND_BULLET_TIME, pcmSamples, sampleCount, 0.64f);

    pcmSamples = MakeBossAlarmPcm(sampleCount);
    LoadAndFreePcm(SND_BOSS_ALARM, pcmSamples, sampleCount, 0.64f);
}

void AudioEngine::Shutdown() {
    if (menuMusicLoaded_) {
        StopMusicStream(menuMusic_);
        UnloadMusicStream(menuMusic_);
        menuMusicLoaded_ = false;
        menuMusicPlaying_ = false;
    }

    if (musicLoaded_) {
        StopMusicStream(endScreenMusic_);
        UnloadMusicStream(endScreenMusic_);
        musicLoaded_ = false;
        musicPlaying_ = false;
    }

    // Unload every sound slot's aliases first, then its base Sound buffer.
    for (int slotIndex = 0; slotIndex < SND_COUNT; ++slotIndex) {
        if (!slots_[slotIndex].loaded) {
            continue;
        }

        for (int aliasIndex = 0; aliasIndex < kAudioPolyphony; ++aliasIndex) {
            UnloadSoundAlias(slots_[slotIndex].aliases[aliasIndex]);
        }

        UnloadSound(slots_[slotIndex].base);
        slots_[slotIndex].loaded = false;
    }

    if (audioReady_) {
        CloseAudioDevice();
        audioReady_ = false;
    }
}

void AudioEngine::Play(SoundId id, float pitchJitter, float volumeScale) {
    PlayPitched(id, 1.0f, pitchJitter, volumeScale);
}

void AudioEngine::PlayPitched(SoundId id, float basePitch, float pitchJitter, float volumeScale) {
    if (!audioReady_ || !sfxEnabled_ || !slots_[id].loaded) {
        return;
    }

    // Pick the next alias in round-robin order so overlapping plays don't interrupt each other.
    SoundSlot& slot = slots_[id];
    Sound& voice = slot.aliases[slot.cursor];
    slot.cursor = (slot.cursor + 1) % kAudioPolyphony;

    // Add tiny random pitch variation so repeated gunshots sound natural, not robotic.
    float randomOffset = NextNoiseSigned(jitterRng_) * pitchJitter;
    float finalPitch = ClampFloat(basePitch + randomOffset, 0.5f, 2.2f);
    float finalVolume = ClampFloat(slot.baseVolume * volumeScale * sfxVolume_, 0.0f, 1.0f);

    SetSoundPitch(voice, finalPitch);
    SetSoundVolume(voice, finalVolume);
    PlaySound(voice);
}

void AudioEngine::PlayWeaponFire(int gunIndex) {
    int safeGunIndex = ClampInt(gunIndex, 0, 5);
    SoundId gunSoundId = static_cast<SoundId>(safeGunIndex);
    Play(gunSoundId, 0.045f);
}

void AudioEngine::StartMenuMusic() {
    if (!menuMusicLoaded_) {
        return;
    }

    PlayMusicStream(menuMusic_);
    menuMusicPlaying_ = true;

    if (musicMuted_) {
        PauseMusicStream(menuMusic_);
    } else {
        UpdateMusicStream(menuMusic_);
    }
}

void AudioEngine::StopMenuMusic() {
    if (menuMusicLoaded_) {
        StopMusicStream(menuMusic_);
    }
    menuMusicPlaying_ = false;
}

void AudioEngine::StartResultsMusic() {
    if (!musicLoaded_) {
        return;
    }

    PlayMusicStream(endScreenMusic_);
    musicPlaying_ = true;

    if (musicMuted_) {
        PauseMusicStream(endScreenMusic_);
    } else {
        UpdateMusicStream(endScreenMusic_);
    }
}

void AudioEngine::StopResultsMusic() {
    if (musicLoaded_) {
        StopMusicStream(endScreenMusic_);
    }
    musicPlaying_ = false;
}

void AudioEngine::UpdateMusic() {
    // Streaming audio must be refilled every frame so the buffer never runs dry.
    if (menuMusicLoaded_ && menuMusicPlaying_ && !musicMuted_) {
        UpdateMusicStream(menuMusic_);
    }

    if (musicLoaded_ && musicPlaying_ && !musicMuted_) {
        UpdateMusicStream(endScreenMusic_);
    }
}

void AudioEngine::ToggleMusicMute() {
    musicMuted_ = !musicMuted_;

    if (menuMusicLoaded_ && menuMusicPlaying_) {
        if (musicMuted_) {
            PauseMusicStream(menuMusic_);
        } else {
            ResumeMusicStream(menuMusic_);
            UpdateMusicStream(menuMusic_);
        }
    }

    if (musicLoaded_ && musicPlaying_) {
        if (musicMuted_) {
            PauseMusicStream(endScreenMusic_);
        } else {
            ResumeMusicStream(endScreenMusic_);
            UpdateMusicStream(endScreenMusic_);
        }
    }
}

void AudioEngine::SetMasterVolumeLevel(float volume) {
    masterVolume_ = ClampFloat(volume, 0.0f, 1.0f);
    if (audioReady_) {
        SetMasterVolume(masterVolume_);
    }
}

void AudioEngine::SetMusicVolumeLevel(float volume) {
    musicVolume_ = ClampFloat(volume, 0.0f, 1.0f);

    if (menuMusicLoaded_) {
        SetMusicVolume(menuMusic_, musicVolume_ * kStereoUnityGain);
    }

    if (musicLoaded_) {
        SetMusicVolume(endScreenMusic_, musicVolume_ * kStereoUnityGain);
    }
}

void AudioEngine::SetSfxVolumeLevel(float volume) {
    sfxVolume_ = ClampFloat(volume, 0.0f, 1.0f);
}

}  // namespace sr

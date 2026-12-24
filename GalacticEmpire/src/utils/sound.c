#include <string.h>
#include <c64.h>
#include <peekpoke.h>
#include "sound.h"


/*****************************************************************************/
/*                              Variables                                    */
/*****************************************************************************/


// Frequency, waveform and attack/decay of each sound effect.
static const unsigned effectFrequency[7] = {12000U, 1200, 9000, 1800, 8900, 5000, 2200};
static const unsigned char effectWave[7] = {0x10, 0x20, 0x80, 0x80, 0x10, 0x20, 0x20};
static const unsigned char effectDecay[7] = {0x02, 0x08, 0x06, 0x0B, 0x2A, 0x2A, 0x5C};

// Frequencies of the highest octave, lower ones are divided from it.
static const unsigned noteFrequency[12] = {
        17820, 18880, 20003, 21192, 22452, 23787, 25202, 26700, 28288, 29970, 31752, 33640U
};

// Notes are octave * 16 + semitone, 0 is a pause.
static const unsigned char titleMelody[64] = {
        0x49, 0, 0x50, 0, 0x54, 0, 0x50, 0, 0x57, 0, 0x54, 0, 0x50, 0, 0x54, 0,
        0x45, 0, 0x49, 0, 0x50, 0, 0x49, 0, 0x55, 0, 0x50, 0, 0x49, 0, 0x50, 0,
        0x50, 0, 0x54, 0, 0x57, 0, 0x54, 0, 0x5B, 0, 0x57, 0, 0x54, 0, 0x57, 0,
        0x47, 0, 0x4B, 0, 0x52, 0, 0x4B, 0, 0x57, 0x56, 0x52, 0, 0x4B, 0, 0x48, 0
};
static const unsigned char titleBass[4] = {0x29, 0x25, 0x30, 0x27};
static const unsigned char victoryMelody[64] = {
        0x50, 0, 0x50, 0x50, 0x54, 0, 0x57, 0, 0x60, 0, 0, 0, 0x57, 0, 0x60, 0,
        0x55, 0, 0x55, 0x55, 0x59, 0, 0x60, 0, 0x65, 0, 0, 0, 0x60, 0, 0x59, 0,
        0x57, 0, 0x57, 0x57, 0x5B, 0, 0x62, 0, 0x67, 0, 0, 0, 0x62, 0, 0x5B, 0,
        0x60, 0, 0x57, 0, 0x54, 0, 0x57, 0, 0x60, 0, 0, 0, 0, 0, 0, 0
};
static const unsigned char victoryBass[4] = {0x30, 0x35, 0x37, 0x30};

static const unsigned char *melody;
static const unsigned char *bass;
static unsigned char playing = 0;
static unsigned char muted = 0;
static unsigned char step;
static unsigned char lastTick;


/*****************************************************************************/
/*                              Functions                                    */
/*****************************************************************************/


/**
 * Resets the sound chip.
 */
void initSound() {
    memset((void *) 0xD400, 0, 24);
    SID.v1.ad = 0x09;
    SID.v2.ad = 0x2C;
    SID.amp = muted ? 0 : 15;
}

/**
 * Plays a sound effect in the background.
 *
 * @param sound - Number of the sound effect.
 */
void playSound(unsigned char sound) {
    SID.v3.ctrl = 0;
    SID.v3.freq = effectFrequency[sound];
    SID.v3.ad = effectDecay[sound];
    SID.v3.sr = 0;
    SID.v3.ctrl = effectWave[sound] | 1;
}

/**
 * Starts a melody.
 *
 * @param number - Number of the melody.
 */
void startMusic(unsigned char number) {
    melody = number == MUSIC_TITLE ? titleMelody : victoryMelody;
    bass = number == MUSIC_TITLE ? titleBass : victoryBass;
    step = 0;
    lastTick = PEEK(0xA2);
    playing = 1;
}

/**
 * Stops the melody.
 */
void stopMusic() {
    playing = 0;
    SID.v1.ctrl = 0;
    SID.v2.ctrl = 0;
}

/**
 * Plays the next notes if it is time for them.
 */
void updateMusic() {
    unsigned char note;

    if (!playing || (unsigned char) (PEEK(0xA2) - lastTick) < 8) {
        return;
    }
    lastTick = PEEK(0xA2);

    note = melody[step];
    if (note) {
        SID.v1.ctrl = 0;
        SID.v1.freq = noteFrequency[note & 15] >> (6 - (note >> 4));
        SID.v1.ctrl = 0x11;
    }
    if ((step & 7) == 0) {
        note = bass[step >> 4];
        SID.v2.ctrl = 0;
        SID.v2.freq = noteFrequency[note & 15] >> (6 - (note >> 4));
        SID.v2.ctrl = 0x21;
    }
    step = (step + 1) & 63;
}

/**
 * Turns all sounds on or off.
 */
void toggleMute() {
    muted = !muted;
    SID.amp = muted ? 0 : 15;
}

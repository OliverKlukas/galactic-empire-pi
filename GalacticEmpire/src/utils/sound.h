#ifndef GALACTIC_EMPIRE_PI_SOUND_H
#define GALACTIC_EMPIRE_PI_SOUND_H

#define SOUND_KEY 0
#define SOUND_ERROR 1
#define SOUND_SHOT 2
#define SOUND_EXPLOSION 3
#define SOUND_ARRIVAL 4
#define SOUND_ALERT 5
#define SOUND_REVEAL 6

#define MUSIC_TITLE 0
#define MUSIC_VICTORY 1

/**
 * Resets the sound chip.
 */
void initSound();

/**
 * Plays a sound effect in the background.
 */
void playSound(unsigned char sound);

/**
 * Starts a melody.
 */
void startMusic(unsigned char melody);

/**
 * Stops the melody.
 */
void stopMusic();

/**
 * Plays the next notes if it is time for them.
 */
void updateMusic();

/**
 * Turns all sounds on or off.
 */
void toggleMute();

#endif

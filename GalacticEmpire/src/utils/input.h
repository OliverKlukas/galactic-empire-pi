#ifndef GALACTIC_EMPIRE_PI_INPUT_H
#define GALACTIC_EMPIRE_PI_INPUT_H

/**
 * Turns the input cursor on or off.
 */
void showCursor(unsigned char visible);

/**
 * Waits for a key, music continues to play.
 */
char getKey();

/**
 * Waits for a number of 1/60 seconds, returns 1 if it was skipped with a key.
 */
unsigned char pause(unsigned jiffies);

#endif

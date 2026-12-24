#ifndef GALACTIC_EMPIRE_PI_WARLORD_H
#define GALACTIC_EMPIRE_PI_WARLORD_H

extern unsigned char warlordsActive;
extern unsigned char formerOwner[];

/**
 * Sets the warlords up for a new game.
 */
void initWarlords(unsigned char active);

/**
 * Turns all warlords on or off.
 */
void toggleWarlords();

/**
 * Checks if there are warlords that still wait for a world.
 */
unsigned char warlordsAsleep();

/**
 * Lets the warlords appear when their time has come.
 */
void wakeWarlords();

/**
 * Sends the fleets of all warlords.
 */
void playWarlords();

#endif

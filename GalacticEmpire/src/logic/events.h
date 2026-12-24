#ifndef GALACTIC_EMPIRE_PI_EVENTS_H
#define GALACTIC_EMPIRE_PI_EVENTS_H

/**
 * Lets a random event happen every few years.
 */
void triggerEvent();

/**
 * Lets an arriving fleet meet a supernova in rare cases.
 */
unsigned passSupernova(unsigned char player, unsigned char dest, unsigned ships);

#endif

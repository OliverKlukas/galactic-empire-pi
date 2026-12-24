#ifndef GALACTIC_EMPIRE_PI_QUESTIONS_H
#define GALACTIC_EMPIRE_PI_QUESTIONS_H

/**
 * Asks for a number.
 */
unsigned askNumber(char *question, unsigned min, unsigned max, void (*help)());

/**
 * Asks a yes or no question.
 */
unsigned char askYesNo(char *question);

/**
 * Retrieves the name of a player.
 */
void getPlayerName(unsigned player, char *name);

#endif

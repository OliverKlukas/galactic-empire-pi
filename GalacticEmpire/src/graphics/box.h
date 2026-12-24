#ifndef GALACTIC_EMPIRE_PI_GAMEINTERACTIONS_H
#define GALACTIC_EMPIRE_PI_GAMEINTERACTIONS_H

/**
 *  Deletes current text in input field.
 */
void clearTextIOField();

/**
 * Shows up to three lines of text.
 */
void showText(char *line1, char *line2, char *line3);

/**
 * Shows a message for some seconds with a sound.
 */
void showMessage(char *line1, char *line2, char *line3, unsigned char sound);

/**
 * Shows a message about a world.
 */
void showWorldMessage(char *line1, unsigned char index, char *line2, unsigned char sound);

/**
 *  Converts planet letter 'a', 'b' etc to index in galaxy struct 0 1 2.
 */
int convertPlanetLetterToNumberIndex(char planetLetter);

/**
 * Retrieves the next order of a player.
 */
int *retrieveInputs(unsigned char player);

/**
 * Displays reinforcements arriving at planets.
 */
void displayReinforcements(unsigned char player, unsigned char index, unsigned nShips);

/**
 * Simulates attack on a planet and updates the galaxy.
 */
void simulateFight(unsigned char index, unsigned char attacker, unsigned numShips);

/**
 * Asks for acceptance of map.
 */
unsigned char mapAcceptance();

#endif

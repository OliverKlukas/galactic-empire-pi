#ifndef GALACTIC_EMPIRE_PI_GRAPHICS_H
#define GALACTIC_EMPIRE_PI_GRAPHICS_H

// The screen and the characters are moved to unused memory at the end.
#define SCREEN ((unsigned char *) 0xCC00)
#define COLORS ((unsigned char *) 0xD800)
#define CHARSET ((unsigned char *) 0xE000)

// Own characters.
#define CHAR_SPECIAL 0x80
#define CHAR_SPACE 0x84
#define CHAR_STAR 0x85
#define CHAR_EXPLOSION 0x87
#define CHAR_BLOCK 0x88
#define CHAR_WORLD 0xB0

// Map settings.
#define MAP_SIZE 20

// Text field coordinates.
#define TEXT_X 1
#define TEXT_Y 21
#define TEXT_WIDTH 18

// Table coordinates.
#define TABLE_X 20
#define TABLE_Y 3
#define YEAR_X 21
#define YEAR_Y 24

// Globally used color Palettes.
extern const unsigned char startTextColor;
extern const unsigned char startBackgroundColor;
extern const unsigned char textColor;
extern const unsigned char backgroundColor;
extern const unsigned char titleColor;
extern const unsigned char playerColors[9];

/**
 * Switches to the own characters.
 */
void initCharset();

/**
 * Switches back to the characters of the C64.
 */
void resetCharset();

/**
 * Draws the characters of all worlds in the galaxy.
 */
void createWorldCharacters();

/**
 * Places a character directly on screen.
 */
void placeChar(unsigned char x, unsigned char y, unsigned char character, unsigned char color);

/**
 * Places colored number on screen.
 */
void placeColoredNumber(unsigned char x, unsigned char y, unsigned number, unsigned char color);

/**
 * Places text in large letters on screen.
 */
void placeLargeText(unsigned char x, unsigned char y, char *text, unsigned char color);

/**
 * Fills the whole screen with stars.
 */
void placeStars(unsigned char number, unsigned char color);

/**
 * Initializes the standard game graphics.
 */
void initGameGraphics();

#endif

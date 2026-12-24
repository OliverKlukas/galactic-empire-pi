#include <string.h>
#include <conio.h>
#include "graphics.h"
#include "../main.h"
#include "../logic/galaxy.h"
#include "map.h"


/*****************************************************************************/
/*                              Functions                                    */
/*****************************************************************************/


/**
 * Returns the owner of a world as far as the players know.
 *
 * @param index - Index of the world.
 * @return - Returns the owner, undiscovered warlords look neutral.
 */
unsigned char visibleOwner(unsigned char index) {
    unsigned char owner = galaxy[index].owner;
    return (IS_WARLORD(owner) && !galaxy[index].known) ? 0 : owner;
}

/**
 * Returns the letter of a world as screen code.
 *
 * @param index - Index of the world.
 * @return - Returns small letters for the first 20 worlds and capital letters for the others.
 */
unsigned char worldCharacter(unsigned char index) {
    return index < 20 ? index + 1 : index + 45;
}

/**
 * Updates the map with the current galaxy state.
 */
void updateMap() {
    unsigned char i;
    for (i = 0; i < numWorlds; i++) {
        placeChar(galaxy[i].x, galaxy[i].y, worldCharacter(i), playerColors[visibleOwner(i)]);
    }
}

/**
 * Shows a small example of each galaxy shape.
 *
 * <p>Every character shows 2x2 fields of the map. All worlds are used, as few of them hide the shape.
 */
void showShapes() {
    static char *names[4] = {"spiral", "clusters", "ring", "scattered"};
    unsigned char shape, i, x, y, left;
    unsigned char *target;
    unsigned selectedWorlds = numWorlds;

    numWorlds = MAX_WORLDS;
    for (shape = SHAPE_SPIRAL; shape <= SHAPE_SCATTERED; shape++) {
        left = shape * 10 - 10;
        cputcxy(left + 4, 3, '0' + shape);
        for (y = 5; y < 14; y++) {
            for (x = 0; x < 9; x++) {
                placeChar(left + x, y, CHAR_SPACE, COLOR_GRAY2);
            }
        }
        placeWorlds(shape);
        for (i = 0; i < numWorlds; i++) {
            x = galaxy[i].x - 1;
            y = galaxy[i].y - 1;
            target = SCREEN + (5 + y / 2) * 40 + left + x / 2;
            if (*target == CHAR_SPACE) {
                placeChar(left + x / 2, 5 + y / 2, CHAR_BLOCK, playerColors[shape]);
            }
            *target |= 8 >> ((y & 1) * 2 + (x & 1));
        }
        cputsxy(left, 15, names[shape - 1]);
    }
    numWorlds = selectedWorlds;
    cputsxy(0, 18, "5 surprise me with one of these");
}

/**
 * Clears the map completely of entries.
 */
void clearMap() {
    unsigned char i;
    unsigned offset = 41;

    for (i = 1; i < MAP_SIZE - 1; i++) {
        memset(SCREEN + offset, CHAR_SPACE, MAP_SIZE - 2);
        memset(COLORS + offset, COLOR_GRAY2, MAP_SIZE - 2);
        offset += 40;
    }
}

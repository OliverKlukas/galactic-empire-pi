#include <string.h>
#include <conio.h>
#include "graphics.h"
#include "map.h"
#include "../main.h"
#include "../logic/warlord.h"
#include "table.h"


/*****************************************************************************/
/*                              Functions                                    */
/*****************************************************************************/


// Worlds as they are currently shown.
static world shown[MAX_WORLDS];

/**
 *  Deletes current text in table.
 */
void clearTable() {
    unsigned char i;
    for (i = 0; i < 20; i++) {
        cclearxy(TABLE_X + 1, TABLE_Y + i, 8);
        cclearxy(TABLE_X + 11, TABLE_Y + i, 8);
    }
    memset(shown, 0xFF, sizeof(shown));
}

/**
 * Draws all worlds that changed since the last time.
 */
void updateTable() {
    unsigned char i, x, y, owner, color;
    world *current;

    for (i = 0; i < numWorlds; i++) {
        current = &galaxy[i];
        owner = visibleOwner(i);
        if (shown[i].owner == owner && shown[i].prod == current->prod && shown[i].ships == current->ships) {
            continue;
        }
        shown[i].owner = owner;
        shown[i].prod = current->prod;
        shown[i].ships = current->ships;

        // Differentiate between first and second column.
        x = i < 20 ? TABLE_X + 1 : TABLE_X + 11;
        y = TABLE_Y + (i < 20 ? i : i - 20);
        color = playerColors[owner];
        cclearxy(x, y, 8);
        placeChar(x, y, i < 20 ? i + 1 : i + 45, color);
        if (current->special) {
            placeChar(x + 1, y, CHAR_SPECIAL + current->special, color);
        }

        // Only show production and ships of players.
        if (IS_HUMAN(owner)) {
            placeColoredNumber(x + 3, y, current->prod, color);
            placeColoredNumber(x + 7, y, current->ships, color);
        }
    }
}

/**
 * Updates the current game year.
 */
void updateYear() {
    gotoxy(YEAR_X, YEAR_Y);
    cprintf("Year: %u/%u", year, totalYears);
    if (numWarlords > 0) {
        cputsxy(YEAR_X + 12, YEAR_Y, warlordsActive ? "F1:on " : "F1:off");
    }
}

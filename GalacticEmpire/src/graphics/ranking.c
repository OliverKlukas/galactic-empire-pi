#include <conio.h>
#include "graphics.h"
#include "../main.h"
#include "../utils/input.h"
#include "../utils/sound.h"
#include "ranking.h"


/*****************************************************************************/
/*                              Functions                                    */
/*****************************************************************************/

/**
 * Prints the final ranking screen.
 *
 * @param numEmpires - Number of players and warlords.
 * @param owners - Sorted list of owners.
 * @param galaxyProduction - Sorted list of production ownership.
 * @param numberShips - Sorted list of total number of ships.
 * @return - Returns 1 if another game should be played.
 */
unsigned char printCeremony(unsigned numEmpires, unsigned *owners, unsigned *galaxyProduction, unsigned *numberShips) {
    unsigned char i;
    char input;

    clrscr();
    placeStars(60, COLOR_GRAY3);
    placeLargeText(6, 1, "VICTORY", playerColors[owners[0]]);
    textcolor(playerColors[owners[0]]);
    gotoxy(9, 6);
    cprintf("%s rules the galaxy!", playerNames[owners[0]]);

    // Print first rows.
    textcolor(textColor);
    cputsxy(6, 9, "FINAL STANDINGS:");
    cputsxy(6, 11, "Place  Admiral  Prod  Ships");

    // Iterate over empires.
    for (i = 0; i < numEmpires; i++) {
        textcolor(playerColors[owners[i]]);
        gotoxy(6, 12 + i);
        cprintf("%u.     %s      %4u  %5u", i + 1, playerNames[owners[i]], galaxyProduction[i], numberShips[i]);
    }

    textcolor(textColor);
    cputsxy(4, 22, "The war is over, press f to finish");
    cputsxy(9, 23, "or n for a new game!");
    startMusic(MUSIC_VICTORY);
    do {
        input = getKey();
    } while (input != 'f' && input != 'n');
    stopMusic();
    return input == 'n';
}

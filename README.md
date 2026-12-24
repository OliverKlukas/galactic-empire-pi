# galactic-empire-pi
Reverse engineered implementation of Galactic Empire for C64. Implemented in C and cross-compiled via [CC65](https://cc65.github.io/) into 6502 Assembly compatible .c64 executables. Engineered to natively run on a VICE powered raspberry pi build into a rebuild of the original [Commodore 64](https://en.wikipedia.org/wiki/Commodore_64). Game idea credits belong to the [original](http://www.gamebase64.com/game.php?id=9564) C64 Galactic Empire version.

# product at a glance
![galactic_empire](https://user-images.githubusercontent.com/39443615/147767990-e4d528eb-bad2-4c0d-bbca-c972ca7e1685.gif)

![title](docs/title.png)
![galaxy shapes](docs/shapes.png)
![map](docs/map.png)
![battle](docs/battle.png)


# technical documentation
## project structure
```bash
.
├── GalacticEmpire
│   ├── GalacticEmpire.c64              # C64 executable
│   ├── Makefile
│   └── src                                     
│       ├── graphics                    
│       │   ├── box.c                     # player input box
│       │   ├── box.h     
│       │   ├── graphics.c                # global game
│       │   ├── graphics.h
│       │   ├── map.c                     # game map
│       │   ├── map.h
│       │   ├── questions.c               # initial setup question
│       │   ├── questions.h       
│       │   ├── ranking.c                 # award ceremony
│       │   ├── ranking.h
│       │   ├── startscreen.c             # start screen and rules
│       │   ├── startscreen.h
│       │   ├── table.c                   # game table
│       │   └── table.h
│       ├── logic
│       │   ├── events.c                  # random events
│       │   ├── events.h
│       │   ├── galaxy.c                  # map generation
│       │   ├── galaxy.h
│       │   ├── warlord.c                 # computer opponents
│       │   └── warlord.h
│       ├── main.c                      # main game logic
│       ├── main.h
│       └── utils
│           ├── array.c                   # special array operations
│           ├── array.h
│           ├── input.c                   # keyboard and pauses
│           ├── input.h
│           ├── queue.c                   # former mission table, unused
│           ├── queue.h
│           ├── sound.c                   # sound effects and music
│           └── sound.h
├── docs                            # screenshots
└── README.md
```

## requirements
- [VICE emulator (^3.5)](https://vice-emu.sourceforge.io/)
- [CC65 (V2.19)](https://www.cc65.org/)

## compile instructions
```bash
# Compile as .c64 file
cd GalacticEmpire
make
```

## run instructions
```bash
# macOS setup: brew install cc65 vice
# Compile and start the game in VICE
cd GalacticEmpire
make test

# Or start the executable directly, depending on the vice installation:
x64sc -autostart GalacticEmpire.c64
vice-jz.x64 GalacticEmpire.c64
x64dtv GalacticEmpire.c64
```


## useful links
- [CC65 main page](https://cc65.github.io/)
- [CC65 all header files references](https://www.cc65.org/doc/funcref.html#toc2)
- [Original C64 Galactic Empire](http://www.gamebase64.com/game.php?id=9564)

# game documentation
- Supports 1-5 individual players
- 10-99 years of game time
- 10-40 distinct worlds in the galaxy
- galaxy shapes: spiral, clusters, ring, scattered or a surprise
- special worlds: factory, fortress and wormhole
- 0-3 pirate warlords that expand and attack, F1 turns them on or off during a turn
- optional random events such as ion storms, plagues, rebellions, pirate raids and supernovas
- F3 turns the sound on or off, F5 explains the special worlds during a turn
- the rules are explained before every game
- utilize the enter key to navigate

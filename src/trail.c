#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern void initialise_monitor_handles(void);  // for semihosting
extern int asm_rand(int max);
extern char asm_to_upper(char c);

#define NAME_MAX_LEN 16

typedef enum {
    AREA_PORT_AU_PRINCE = 0,
    AREA_CAP_HAITIEN    = 1,
    AREA_CAYES          = 2,
    AREA_END            = 3
} Area;

typedef enum {
    DIFF_EASY = 0,
    DIFF_HARD = 1
} Difficulty;

typedef enum {
    ROLE_TRAVELER = 0,
    ROLE_HISTORIAN = 1,
    ROLE_GUIDE = 2
} Role;

typedef struct {
    int pearls;
    int hasBusPass;
    int hasRelic;
    Area currentArea;
    int gameOver;
    Difficulty difficulty;
    Role role;
    char name[NAME_MAX_LEN];
    unsigned char portEasyMask;   // Port-au-Prince, easy puzzles
    unsigned char portHardMask;   // Port-au-Prince, hard puzzles
    unsigned char capEasyMask;    // Cap-Haitien, easy puzzles
    unsigned char capHardMask;    // Cap-Haitien, hard puzzles
    unsigned char cayesEasyMask;  // Les Cayes, easy puzzles
    unsigned char cayesHardMask;  // Les Cayes, hard puzzles
} GameState;

void read_line(char *buf, int maxLen) {
    if (fgets(buf, maxLen, stdin) == NULL) {
        buf[0] = '\0';
        return;
    }
    size_t len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n')
        buf[len - 1] = '\0';
}

void ART_PrintTitle(void) {
    printf(
"**********************************************************************\n"
"                         ____        \n"
"                      .-'    `-.     \n"
"                    .'  _   _   `.   \n"
"                   /   (_) (_)    \\  \n"
"                  |  .------------. |  \n"
"                  | |   VOYAJ     | |  \n"
"                  | |  PEARLS OF  | |  \n"
"                  | |    HAITI    | |  \n"
"                  |  '------------' |  \n"
"                   \\     .----.     /  \n"
"                    `.  (      )  .'   \n"
"                      `-.____.-'       \n"
"**********************************************************************\n\n"
    );
}

void ART_PrintFireworksWin(void) {
    printf(
"                       .''.       *     .  *       .   '.\n"
"            *        *        .        *        .        *\n"
"                   .       .     *         .       .      *\n"
"              *             .        *         .         *\n"
"                         .         .   *         .   *\n"
"         *********************************************************\n"
"         *                                                       *\n"
"         *            *       .'' .   *      .    *              *\n"
"         *        .      *     :  :       *        .             *\n"
"         *    *        .        '..'   .       *       .         *\n"
"         *                                                       *\n"
"         *   *****     *     *     *     *     *     *     ***** *\n"
"         *                                                       *\n"
"         *                        H   H      AAA      III        *\n"
"         *                        H   H     A   A      I         *\n"
"         *                        HHHHH     AAAAA      I         *\n"
"         *                        H   H     A   A      I         *\n"
"         *                        H   H     A   A     III        *\n"
"         *                                                       *\n"
"         *                       H   A   I   T   I               *\n"
"         *                                                       *\n"
"         *********************************************************\n"
"\n"
"                   *       .       *       .      *        .\n"
"         .      *        .        *     .       .         *      .\n"
"                .   *        .         *      .        *         .\n"
"\n"
"   You completed your voyage through Haiti and gathered the pearls!\n"
"   Thank you for playing.\n\n"
    );
}

void ART_PrintLoseScreen(void) {
    printf(
"\n=================== GAME OVER ===================\n"
"You decided to end your journey early or ran out of chances.\n"
"Try again and see if you can complete the voyage!\n"
"=================================================\n\n"
    );
}

void ART_PrintMapBanner(void) {
    printf(
"                         ____        \n"
"                      .-'    `-.     \n"
"                    .'  _   _   `.   \n"
"                   /   (_) (_)    \\  \n"
"                  |  .------------. |  \n"
"                  | |    HAITI     | |  \n"
"                  | |    MAP       | |  \n"
"                  |  '------------' |  \n"
"                   \\     .----.     /  \n"
"                    `.  (      )  .'   \n"
"                      `-.____.-'       \n\n"
    );
}

// -------- game helpers --------

void clear_state(GameState *g) {
    g->pearls      = 0;
    g->hasBusPass  = 0;
    g->hasRelic    = 0;
    g->currentArea = AREA_PORT_AU_PRINCE;
    g->gameOver    = 0;
    g->difficulty  = DIFF_EASY;
    g->role        = ROLE_TRAVELER;

    // reset puzzle masks
    g->portEasyMask  = 0;
    g->portHardMask  = 0;
    g->capEasyMask   = 0;
    g->capHardMask   = 0;
    g->cayesEasyMask = 0;
    g->cayesHardMask = 0;

    for (int i = 0; i < NAME_MAX_LEN; ++i) g->name[i] = '\0';
}

void show_status(GameState *g) {
    printf("-----------------------------------\n");
    printf("Traveler: %s\n", g->name[0] ? g->name : "Unknown");
    printf("Pearls: %d\n", g->pearls);
    printf("Bus Pass: %s\n", g->hasBusPass ? "YES" : "NO");
    printf("Relic: %s\n", g->hasRelic ? "YES" : "NO");
    printf("-----------------------------------\n\n");
}

void show_map(GameState *g) {
    char here0 = ' ', here1 = ' ', here2 = ' ';

    if (g->currentArea == AREA_PORT_AU_PRINCE) here0 = 'X';
    else if (g->currentArea == AREA_CAP_HAITIEN) here1 = 'X';
    else if (g->currentArea == AREA_CAYES) here2 = 'X';

    ART_PrintMapBanner();
    printf("MAP (X = your current position)\n\n");
    printf(" [%c] Port-au-Prince (Capital City)\n",   here0);
    printf(" [%c] Cap-Haitien    (Historic North)\n", here1);
    printf(" [%c] Les Cayes      (Southern Coast)\n\n", here2);

    printf("Key items:\n");
    printf("  Bus Pass:     %s\n", g->hasBusPass ? "[YES]" : "[NO]");
    printf("  Mystic Relic: %s\n", g->hasRelic ? " [YES]" : " [NO]");
    printf("  Pearls:       %d\n\n", g->pearls);
}

void character_creation(GameState *g) {
    char line[64];

    printf("Enter your name (max 15 characters): ");
    read_line(line, sizeof(line));
    strncpy(g->name, line, NAME_MAX_LEN - 1);
    g->name[NAME_MAX_LEN - 1] = '\0';

    printf("\nChoose your role:\n");
    printf("  1) Traveler  (balanced)\n");
    printf("  2) Historian (start with 1 extra pearl)\n");
    printf("  3) Guide     (start with a bus pass)\n");
    printf("Enter choice: ");
    read_line(line, sizeof(line));
    char c = line[0];

    switch (c) {
    case '2':
        g->role = ROLE_HISTORIAN;
        g->pearls += 1;
        break;
    case '3':
        g->role = ROLE_GUIDE;
        g->hasBusPass = 1;
        break;
    default:
        g->role = ROLE_TRAVELER;
        break;
    }

    printf("\nChoose difficulty:\n");
    printf("  E) Easy  (simpler puzzles, more chances)\n");
    printf("  H) Hard  (harder puzzles, fewer chances)\n");
    printf("Enter E or H: ");
    read_line(line, sizeof(line));
    c = asm_to_upper(line[0]);
    g->difficulty = (c == 'H') ? DIFF_HARD : DIFF_EASY;

    printf("\nWelcome, %s! Your journey begins in Port-au-Prince.\n\n",
           g->name[0] ? g->name : "Traveler");
}

typedef struct {
    const char *text;   // full question + options
    char        correct;
    int         rewardCorrect;
    int         rewardWrong;
} MCQ;

int ask_mcq(GameState *g, const MCQ *set, unsigned char *mask, int count) {
    char line[64];

    // For 3 questions, "all used" mask is 0b111 = 7
    if (*mask == (1 << count) - 1) {
        printf("You have already answered all the puzzles in this area.\n\n");
        return -1;
    }

    // Build list of indices that are still unused
    int available[8];
    int n = 0;
    for (int i = 0; i < count; ++i) {
        if (!(*mask & (1 << i))) {
            available[n++] = i;
        }
    }

    int r   = asm_rand(n);
    int idx = available[r];
    const MCQ *q = &set[idx];

    printf("%s\n", q->text);
    printf("Your answer: ");
    read_line(line, sizeof(line));
    char ans = asm_to_upper(line[0]);

    if (ans == q->correct) {
        printf("\nCorrect! You gain %d pearls.\n\n", q->rewardCorrect);
        g->pearls += q->rewardCorrect;
        *mask |= (1 << idx);
        return 1;
    } else {
        printf("\nNot quite. You gain %d pearl(s) for trying.\n\n", q->rewardWrong);
        g->pearls += q->rewardWrong;
        *mask |= (1 << idx);
        return 0;
    }
}

//  city lore paragraphs

void lore_port_au_prince(void) {
    printf("Welcome to Port-au-Prince, the bustling capital of Haiti.\n");
    printf("Around the crowded bus station, colorful tap-tap buses race past vendors\n");
    printf("selling mangoes, fritay, and cool drinks. Travelers dream of heading north\n");
    printf("to Cap-Haitien or south to the quiet beaches of Les Cayes.\n");
    printf("In all this noise and color, a sharp traveler can earn pearls by paying attention.\n\n");
}

void lore_cap_haitien(void) {
    printf("Welcome to Cap-Haitien, the historic city of the north.\n");
    printf("Narrow streets and old houses lead toward the mountains, where the mighty\n");
    printf("Citadelle Laferriere watches over the land. Built by Henri Christophe, it\n");
    printf("became a symbol of Haiti's fight for freedom after independence in 1804.\n");
    printf("Here, history whispers from every stone for those who listen carefully.\n\n");
}

void lore_les_cayes(void) {
    printf("Welcome to Les Cayes, on Haiti's southern coast.\n");
    printf("Fishing boats leave at sunrise as palm trees bend over calm blue waves.\n");
    printf("On some days the sea is gentle and quiet; on others, dark clouds bring storms.\n");
    printf("Hidden coves and shining shells are said to hide precious pearls, guarded\n");
    printf("by a wise elder who knows when the sea will carry travelers safely.\n\n");
}

// -------- question banks --------

// Port-au-Prince puzzles (market)
const MCQ PORT_EASY[3] = {
    {
        "Vendor: \"From the story, which city is the capital of Haiti?\"\n"
        "  A) Cap-Haitien\n"
        "  B) Port-au-Prince\n"
        "  C) Les Cayes\n",
        'B', 2, 1
    },
    {
        "Vendor: \"Travelers in the story dream of going from Port-au-Prince to which places?\"\n"
        "  A) Cap-Haitien and Les Cayes\n"
        "  B) Miami and New York\n"
        "  C) Only Port-au-Prince\n",
        'A', 2, 1
    },
    {
        "Vendor: \"What colorful vehicles race past the vendors near the bus station?\"\n"
        "  A) Airplanes\n"
        "  B) Fishing boats\n"
        "  C) Tap-tap buses\n",
        'C', 2, 1
    }
};

const MCQ PORT_HARD[3] = {
    {
        "Vendor: \"In the story, what do the vendors around the station sell?\"\n"
        "  A) Mangoes, fritay, and drinks\n"
        "  B) Computers and phones\n"
        "  C) Only souvenirs\n",
        'A', 3, 0
    },
    {
        "Vendor: \"Port-au-Prince is described as...\"\n"
        "  A) A quiet mountain village\n"
        "  B) The bustling capital of Haiti\n"
        "  C) An empty desert\n",
        'B', 3, 0
    },
    {
        "Vendor: \"The story says a sharp traveler can earn pearls by...\"\n"
        "  A) Sleeping on the bus\n"
        "  B) Paying attention to the world around them\n"
        "  C) Throwing pearls into the sea\n",
        'B', 3, 0
    }
};

// Cap-Haitien puzzles (history)
const MCQ CAP_EASY[3] = {
    {
        "Historian: \"According to the story, where is Cap-Haitien located in Haiti?\"\n"
        "  A) In the north\n"
        "  B) In the south\n"
        "  C) On the moon\n",
        'A', 2, 1
    },
    {
        "Historian: \"What great fortress stands in the mountains near Cap-Haitien?\"\n"
        "  A) The Eiffel Tower\n"
        "  B) The Citadelle Laferriere\n"
        "  C) The Great Wall\n",
        'B', 2, 1
    },
    {
        "Historian: \"Who built the Citadelle mentioned in the story?\"\n"
        "  A) Henri Christophe\n"
        "  B) Toussaint Louverture\n"
        "  C) Christopher Columbus\n",
        'A', 2, 1
    }
};

const MCQ CAP_HARD[3] = {
    {
        "Historian: \"In what year did Haiti declare its independence, as the story says?\"\n"
        "  A) 1492\n"
        "  B) 1804\n"
        "  C) 1964\n",
        'B', 3, 1
    },
    {
        "Historian: \"The Citadelle became a symbol of Haiti's fight for...\"\n"
        "  A) Silence\n"
        "  B) Freedom\n"
        "  C) Darkness\n",
        'B', 3, 1
    },
    {
        "Historian: \"The streets of Cap-Haitien in the story are described as...\"\n"
        "  A) Wide and empty\n"
        "  B) Narrow and old\n"
        "  C) Covered in snow\n",
        'B', 3, 1
    }
};

// Les Cayes puzzles (final)
const MCQ CAYES_EASY[3] = {
    {
        "Elder: \"According to the story, where is Les Cayes located in Haiti?\"\n"
        "  A) On the northern border\n"
        "  B) On the southern coast\n"
        "  C) In the middle of the desert\n",
        'B', 2, 1
    },
    {
        "Elder: \"Who leaves the town at sunrise in small boats?\"\n"
        "  A) Fishermen\n"
        "  B) Astronauts\n"
        "  C) School teachers\n",
        'A', 2, 1
    },
    {
        "Elder: \"The story says that some days the sea is...\"\n"
        "  A) Made of ice\n"
        "  B) Gentle and calm\n"
        "  C) Filled with cars\n",
        'B', 2, 1
    }
};

const MCQ CAYES_HARD[3] = {
    {
        "Elder: \"What sometimes hides precious pearls near Les Cayes?\"\n"
        "  A) A hidden cove with shining shells\n"
        "  B) A busy highway\n"
        "  C) A tall office building\n",
        'A', 3, 1
    },
    {
        "Elder: \"Who in the story is said to know when the sea will carry travelers safely?\"\n"
        "  A) A taxi driver\n"
        "  B) A wise elder\n"
        "  C) A wandering cat\n",
        'B', 3, 1
    },
    {
        "Elder: \"Les Cayes is described with palm trees bending over...\"\n"
        "  A) Blue waves\n"
        "  B) Snowy hills\n"
        "  C) A frozen lake\n",
        'A', 3, 1
    }
};

// -------- puzzles --------

void puzzle_market(GameState *g) {
    if (g->difficulty == DIFF_EASY) {
        ask_mcq(g, PORT_EASY, &g->portEasyMask, 3);
    } else {
        ask_mcq(g, PORT_HARD, &g->portHardMask, 3);
    }
}

void puzzle_history(GameState *g) {
    printf("\nA historian asks:\n");
    if (g->difficulty == DIFF_EASY) {
        ask_mcq(g, CAP_EASY, &g->capEasyMask, 3);
    } else {
        ask_mcq(g, CAP_HARD, &g->capHardMask, 3);
    }
}

// Ask one Les Cayes question and return:
//  1 = correct, 0 = wrong, -1 = no questions left
int puzzle_cayes(GameState *g) {
    if (g->difficulty == DIFF_EASY) {
        return ask_mcq(g, CAYES_EASY, &g->cayesEasyMask, 3);
    } else {
        return ask_mcq(g, CAYES_HARD, &g->cayesHardMask, 3);
    }
}

void scene_port(GameState *g) {
    char line[64];

    printf("=== Port-au-Prince Bus Station ===\n");
    lore_port_au_prince();
    printf("You stand in a busy station full of sounds and smells.\n");
    show_status(g);

    printf("Actions:\n");
    printf("  1) Talk to bus driver\n");
    printf("  2) Explore market (puzzle)\n");
    if (g->hasBusPass)
        printf("  3) Travel to Cap-Haitien\n");
    printf("  M) Show map\n");
    printf("  Q) Quit game\n");
    printf("> ");

    read_line(line, sizeof(line));
    char c = asm_to_upper(line[0]);

    switch (c) {
    case '1':
        printf("\nDriver: \"Bonjou!\"\n");
        if (!g->hasBusPass) {
            printf("He likes your attitude and gives you a BUS PASS.\n\n");
            g->hasBusPass = 1;
        } else {
            printf("He wishes you a safe voyage.\n\n");
        }
        break;
    case '2':
        printf("\nYou head into the colorful market...\n\n");
        puzzle_market(g);
        printf("\n");
        break;
    case '3':
        if (g->hasBusPass) {
            printf("\nYou board the bus heading north to Cap-Haitien.\n\n");
            g->currentArea = AREA_CAP_HAITIEN;
        } else {
            printf("\nYou need a bus pass first!\n\n");
        }
        break;
    case 'M':
        show_map(g);
        break;
    case 'Q':
        g->gameOver = 1;
        g->currentArea = AREA_END;
        break;
    default:
        printf("\nInvalid choice.\n\n");
        break;
    }
}

void scene_cap(GameState *g) {
    char line[64];

    printf("=== Cap-Haitien ===\n");
    lore_cap_haitien();
    printf("You arrive in the historic city of Cap-Haitien.\n");
    show_status(g);

    printf("Actions:\n");
    printf("  1) Talk to local historian (puzzle)\n");
    printf("  2) Travel south to Les Cayes\n");
    printf("  M) Show map\n");
    printf("  Q) Quit game\n");
    printf("> ");

    read_line(line, sizeof(line));
    char c = asm_to_upper(line[0]);

    switch (c) {
    case '1':
        puzzle_history(g);
        printf("\n");
        break;
    case '2':
        printf("\nYou take a long ride along the coast toward Les Cayes...\n\n");
        g->currentArea = AREA_CAYES;
        break;
    case 'M':
        show_map(g);
        break;
    case 'Q':
        g->gameOver = 1;
        g->currentArea = AREA_END;
        break;
    default:
        printf("\nInvalid choice.\n\n");
        break;
    }
}

void scene_cayes(GameState *g) {
    printf("=== Les Cayes ===\n");
    lore_les_cayes();
    printf("You arrive at the beautiful southern coast of Haiti.\n");
    printf("Fishermen, beaches, and warm breezes greet you.\n");
    show_status(g);

    int correctCount = 0;

    // Up to 3 questions for this final level
    for (int i = 0; i < 3; ++i) {
        int result = puzzle_cayes(g);
        if (result == -1) {
            // no more questions left
            break;
        } else if (result == 1) {
            correctCount++;
        }
    }

    if (correctCount > 0) {
        printf("The elder smiles: \"You have learned from the sea and its people.\"\n");
        printf("He rewards you with the mystic relic and a chest of pearls!\n");
        g->hasRelic = 1;
        g->pearls  += 2;  // small bonus
    } else {
        printf("The elder sighs: \"Perhaps next time you will listen more closely.\"\n");
    }

    g->gameOver    = 1;
    g->currentArea = AREA_END;
}

// -------- main menu & loop --------

int main_menu(GameState *g) {
    char line[64];

    while (1) {
        printf("============= MAIN MENU =============\n");
        printf("  1) Start Game\n");
        printf("  2) Instructions\n");
        printf("  3) Quit\n");
        printf("=====================================\n");
        printf("Enter choice: ");
        read_line(line, sizeof(line));
        char c = line[0];

        if (c == '1') {
            clear_state(g);
            character_creation(g);
            return 1;
        } else if (c == '2') {
            printf(
"\nInstructions:\n"
"- This is a short text-based RPG about traveling through Haiti.\n"
"- Type numbers or letters shown in the menu and press Enter.\n"
"- You can open the map by typing 'M' when available.\n"
"- Complete the puzzles in each city to reach Les Cayes and win.\n\n"
            );
        } else if (c == '3') {
            printf("\nGoodbye!\n");
            return 0;
        } else {
            printf("\nInvalid menu choice.\n\n");
        }
    }
}


int main(void) {
    GameState game;

    initialise_monitor_handles();

    clear_state(&game);
    ART_PrintTitle();

    if (!main_menu(&game)) {
        // Player chose Quit from main menu
        while (1);
    }

    while (!game.gameOver) {
        switch (game.currentArea) {
        case AREA_PORT_AU_PRINCE:
            scene_port(&game);
            break;
        case AREA_CAP_HAITIEN:
            scene_cap(&game);
            break;
        case AREA_CAYES:
            scene_cayes(&game);
            break;
        default:
            game.gameOver = 1;
            break;
        }
    }

    if (game.hasRelic) {
        ART_PrintFireworksWin();
    } else {
        ART_PrintLoseScreen();
    }

       while (1);
}

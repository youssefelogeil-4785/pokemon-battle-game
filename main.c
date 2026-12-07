#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "structs.h"
#include <time.h>

// Number of attacking types in types.txt. The None type is added separately.
#define ATTACKING_TYPE_COUNT 18

// Loads types.txt into the types array.
// The file has 18 blocks. Each block starts with an attacking type name,
// followed by 18 lines with a defending type name and a multiplier.
void initializeTypes(Type types[]) {
    FILE *file = fopen("types.txt", "r");
    if (file == NULL) {
        printf("Error: could not open types.txt\n");
        exit(EXIT_FAILURE);
    }

    for (int typeIndex = 0; typeIndex < ATTACKING_TYPE_COUNT; typeIndex++) {
        // Read the attacking type name, such as "Normal".
        // %19s reads at most 19 characters, leaving room for the end-of-string character.
        if (fscanf(file, "%19s", types[typeIndex].name) != 1) {
            printf("Error: could not read an attacking type name from types.txt\n");
            fclose(file);
            exit(EXIT_FAILURE);
        }

        // Read the 18 defending types and their multipliers, such as "Fire 0.5".
        for (int effectIndex = 0; effectIndex < ATTACKING_TYPE_COUNT; effectIndex++) {
            TypeEffect *effect = &types[typeIndex].effects[effectIndex];
            strcpy(effect->atkName, types[typeIndex].name);
            if (fscanf(file, "%19s %lf", effect->defName, &effect->multiplier) != 2) {
                printf("Error: could not read a type effect from types.txt\n");
                fclose(file);
                exit(EXIT_FAILURE);
            }
        }

        // Add the None defender, which has multiplier 1.0 against every attacking type.
        TypeEffect *noneEffect = &types[typeIndex].effects[ATTACKING_TYPE_COUNT];
        strcpy(noneEffect->atkName, types[typeIndex].name);
        strcpy(noneEffect->defName, "None");
        noneEffect->multiplier = 1.0;
    }

    fclose(file);
}

// Loads moves.txt into a Move array allocated with malloc.
// The file is read twice: first to count the lines, then to load the moves.
// The array size is set by the line count, so the number of moves is never fixed in code.
void initializeMoves(Move **moves, int *moveCount, const Type types[]) {
    FILE *file = fopen("moves.txt", "r");
    if (file == NULL) {
        printf("Error: could not open moves.txt\n");
        exit(EXIT_FAILURE);
    }

    // First pass: count the lines in the file.
    char lineBuffer[256];
    *moveCount = 0;
    while (fgets(lineBuffer, sizeof(lineBuffer), file) != NULL) {
        (*moveCount)++;
    }

    // Go back to the start of the file for the second pass.
    rewind(file);

    // Allocate exactly one Move for each line.
    *moves = malloc((size_t)*moveCount * sizeof(Move));
    if (*moves == NULL) {
        printf("Error: could not allocate memory for moves\n");
        fclose(file);
        exit(EXIT_FAILURE);
    }

    // Second pass: read each line into one Move.
    for (int moveIndex = 0; moveIndex < *moveCount; moveIndex++) {
        Move *move = &(*moves)[moveIndex];
        char typeName[TYPE_NAME_LENGTH];
        char categoryName[TYPE_NAME_LENGTH];

        // Each line has four values: name, type, category, and power, such as "Pound Normal Physical 40.0".
        // %49s reads at most 49 characters, leaving room for the end-of-string character.
        if (fscanf(file, "%49s %19s %19s %lf", move->name, typeName, categoryName, &move->power) != 4) {
            printf("Error: could not read a move from moves.txt\n");
            fclose(file);
            exit(EXIT_FAILURE);
        }

        // Find the Type with this name and copy it into the move.
        int typeFound = 0;
        for (int typeIndex = 0; typeIndex < ATTACKING_TYPE_COUNT; typeIndex++) {
            if (strcmp(types[typeIndex].name, typeName) == 0) {
                move->type = types[typeIndex];
                typeFound = 1;
                break;
            }
        }
        if (!typeFound) {
            printf("Error: unknown move type in moves.txt: %s\n", typeName);
            fclose(file);
            exit(EXIT_FAILURE);
        }

        // Set the category and its range: Physical moves reach 2 cells, Special moves reach 4.
        if (strcmp(categoryName, "Physical") == 0) {
            move->category = PHYSICAL;
            move->range = 2;
        } else if (strcmp(categoryName, "Special") == 0) {
            move->category = SPECIAL;
            move->range = 4;
        } else {
            printf("Error: unknown move category in moves.txt: %s\n", categoryName);
            fclose(file);
            exit(EXIT_FAILURE);
        }
    }

    fclose(file);
}

// Loads pokemon.txt into a Pokemon array allocated with malloc.
// The file is read twice: first to count the lines, then to load the Pokemon.
// Each Pokemon also gets four different moves chosen at random from allMoves.
void initializePokemons(Pokemon **pokemons, int *pokemonCount, const Type types[], const Move allMoves[], int moveCount) {
    FILE *file = fopen("pokemon.txt", "r");
    if (file == NULL) {
        printf("Error: could not open pokemon.txt\n");
        exit(EXIT_FAILURE);
    }

    // A Pokemon needs four different moves, so there must be at least four moves to choose from.
    if (moveCount < MOVE_COUNT) {
        printf("Error: at least %d moves are needed\n", MOVE_COUNT);
        fclose(file);
        exit(EXIT_FAILURE);
    }

    // First pass: count the lines in the file.
    char lineBuffer[256];
    *pokemonCount = 0;
    while (fgets(lineBuffer, sizeof(lineBuffer), file) != NULL) {
        (*pokemonCount)++;
    }

    // Go back to the start of the file for the second pass.
    rewind(file);

    // Allocate exactly one Pokemon for each line.
    *pokemons = malloc((size_t)*pokemonCount * sizeof(Pokemon));
    if (*pokemons == NULL) {
        printf("Error: could not allocate memory for pokemons\n");
        fclose(file);
        exit(EXIT_FAILURE);
    }

    // Second pass: read each line into one Pokemon.
    for (int pokemonIndex = 0; pokemonIndex < *pokemonCount; pokemonIndex++) {
        Pokemon *pokemon = &(*pokemons)[pokemonIndex];
        char type1Name[TYPE_NAME_LENGTH];
        char type2Name[TYPE_NAME_LENGTH];

        // Each line has nine values: name, type 1, type 2, maxHP, attack, defense, spAtk, spDef, speed.
        // %49s and %19s keep each word inside its buffer. %d reads a whole number.
        if (fscanf(file, "%49s %19s %19s %d %d %d %d %d %d",
                   pokemon->name, type1Name, type2Name,
                   &pokemon->maxHP, &pokemon->attack, &pokemon->defense,
                   &pokemon->spAtk, &pokemon->spDef, &pokemon->speed) != 9) {
            printf("Error: could not read a Pokemon from pokemon.txt\n");
            fclose(file);
            exit(EXIT_FAILURE);
        }

        // A new Pokemon starts with full health.
        pokemon->currentHP = pokemon->maxHP;

        // Find the first type in the chart and copy it into the first type slot.
        int type1Found = 0;
        for (int typeIndex = 0; typeIndex < ATTACKING_TYPE_COUNT; typeIndex++) {
            if (strcmp(types[typeIndex].name, type1Name) == 0) {
                pokemon->types[0] = types[typeIndex];
                type1Found = 1;
                break;
            }
        }
        if (!type1Found) {
            printf("Error: unknown Pokemon type in pokemon.txt: %s\n", type1Name);
            fclose(file);
            exit(EXIT_FAILURE);
        }

        // A dash for type 2 means no second type. That slot gets the name None.
        // None has no chart of its own, because it is never used as an attacker.
        if (strcmp(type2Name, "-") == 0) {
            strcpy(pokemon->types[1].name, "None");
        } else {
            int type2Found = 0;
            for (int typeIndex = 0; typeIndex < ATTACKING_TYPE_COUNT; typeIndex++) {
                if (strcmp(types[typeIndex].name, type2Name) == 0) {
                    pokemon->types[1] = types[typeIndex];
                    type2Found = 1;
                    break;
                }
            }
            if (!type2Found) {
                printf("Error: unknown Pokemon type in pokemon.txt: %s\n", type2Name);
                fclose(file);
                exit(EXIT_FAILURE);
            }
        }

        // Choose four different moves at random.
        // rand() % moveCount gives a number from 0 to moveCount minus 1.
        // If a number was already picked for this Pokemon, pick again.
        int chosenMoveIndices[MOVE_COUNT];
        for (int moveSlot = 0; moveSlot < MOVE_COUNT; moveSlot++) {
            int candidateIndex;
            int isRepeat;
            do {
                candidateIndex = rand() % moveCount;
                isRepeat = 0;
                for (int earlierSlot = 0; earlierSlot < moveSlot; earlierSlot++) {
                    if (chosenMoveIndices[earlierSlot] == candidateIndex) {
                        isRepeat = 1;
                    }
                }
            } while (isRepeat);

            chosenMoveIndices[moveSlot] = candidateIndex;
            pokemon->moves[moveSlot] = allMoves[candidateIndex];
        }
    }

    fclose(file);
}

// Sets up the whole game: loads the three data files, then builds both players' teams.
void initialize(Type types[], Move **moves, int *moveCount,
                Pokemon **pokemons, int *pokemonCount,
                Player *player1, Player *player2) {
    // Load the type chart, the moves, and the Pokemon in that order.
    initializeTypes(types);
    initializeMoves(moves, moveCount, types);
    initializePokemons(pokemons, pokemonCount, types, *moves, *moveCount);

    // Both players are handled the same way, so they are stored in an array of pointers.
    Player *players[2];
    players[0] = player1;
    players[1] = player2;

    for (int playerIndex = 0; playerIndex < 2; playerIndex++) {
        Player *player = players[playerIndex];

        // Give each player a name: "Player 1" or "Player 2".
        strcpy(player->name, playerIndex == 0 ? "Player 1" : "Player 2");

        // Pick TEAM_SIZE different Pokemon at random.
        // A pick is rejected if its index was already used, or if its name matches a Pokemon already on this team.
        int chosenIndices[TEAM_SIZE];
        for (int teamSlot = 0; teamSlot < TEAM_SIZE; teamSlot++) {
            int candidateIndex;
            int isRepeat;
            do {
                candidateIndex = rand() % *pokemonCount;
                isRepeat = 0;
                for (int earlierSlot = 0; earlierSlot < teamSlot; earlierSlot++) {
                    if (strcmp((*pokemons)[chosenIndices[earlierSlot]].name,
                               (*pokemons)[candidateIndex].name) == 0) {
                        isRepeat = 1;
                    }
                }
            } while (isRepeat);

            chosenIndices[teamSlot] = candidateIndex;
            player->Pokemons[teamSlot] = (*pokemons)[candidateIndex];
        }

        // The spec sets the starting active index to 1.
        player->currentIndex = 1;
    }

    // Player 1 starts at column 0, row 4. Player 2 starts at column 9, row 4.
    player1->position.x = 0;
    player1->position.y = 4;
    player2->position.x = 9;
    player2->position.y = 4;
}

// Returns the Manhattan distance between two board cells.
// It is the difference in columns plus the difference in rows, with the signs removed.
int calculateDistance(Position first, Position second) {
    return abs(first.x - second.x) + abs(first.y - second.y);
}

// Draws the 10 by 10 board and prints each player's active Pokemon and the distance between them.
void printBoard(const Player *player1, const Player *player2) {
    char board[BOARD_SIZE][BOARD_SIZE];

    // Start with every cell empty.
    for (int row = 0; row < BOARD_SIZE; row++) {
        for (int column = 0; column < BOARD_SIZE; column++) {
            board[row][column] = '.';
        }
    }

    // Mark where each player stands. The row index comes first, then the column.
    board[player1->position.y][player1->position.x] = '1';
    board[player2->position.y][player2->position.x] = '2';

    // Print the column numbers across the top.
    printf("   ");
    for (int column = 0; column < BOARD_SIZE; column++) {
        printf("%d ", column);
    }
    printf("\n");

    // Print each row with its row number on the left.
    for (int row = 0; row < BOARD_SIZE; row++) {
        printf("%2d ", row);
        for (int column = 0; column < BOARD_SIZE; column++) {
            printf("%c ", board[row][column]);
        }
        printf("\n");
    }

    printf("\n");

    // The active Pokemon is the one at currentIndex in each player's team.
    const Pokemon *active1 = &player1->Pokemons[player1->currentIndex];
    const Pokemon *active2 = &player2->Pokemons[player2->currentIndex];

    // Print each active Pokemon's name, current HP, maximum HP, and position.
    printf("1: %s HP %d/%d (%d,%d)\n", active1->name, active1->currentHP, active1->maxHP,
           player1->position.x, player1->position.y);
    printf("2: %s HP %d/%d (%d,%d)\n", active2->name, active2->currentHP, active2->maxHP,
           player2->position.x, player2->position.y);

    // The distance between the two players' cells.
    printf("Distance: %d\n", calculateDistance(player1->position, player2->position));
}

// Works out the damage of one attack and subtracts it from the defender's HP.
// The attack misses if the defender is further away than the move's range.
// Returns the damage dealt, or 0 if the attack missed.
int applyDamage(const Pokemon *attacker, Pokemon *defender, const Move *move, int distance) {
    // An attack only hits if the defender is within the move's range.
    if (distance > move->range) {
        printf("%s is out of range! (distance %d, range %d)\n", move->name, distance, move->range);
        return 0;
    }

    // Physical moves use attack and defense. Special moves use spAtk and spDef.
    double attackStat;
    double defenseStat;
    if (move->category == PHYSICAL) {
        attackStat = attacker->attack;
        defenseStat = defender->defense;
    } else {
        attackStat = attacker->spAtk;
        defenseStat = defender->spDef;
    }

    // Find how strongly the move's type hits the defender's first type.
    double typeEffect1 = 1.0;
    for (int effectIndex = 0; effectIndex < TYPE_EFFECT_COUNT; effectIndex++) {
        if (strcmp(move->type.effects[effectIndex].defName, defender->types[0].name) == 0) {
            typeEffect1 = move->type.effects[effectIndex].multiplier;
            break;
        }
    }

    // Do the same for the defender's second type. A single-type Pokemon has None there, which gives 1.0.
    double typeEffect2 = 1.0;
    for (int effectIndex = 0; effectIndex < TYPE_EFFECT_COUNT; effectIndex++) {
        if (strcmp(move->type.effects[effectIndex].defName, defender->types[1].name) == 0) {
            typeEffect2 = move->type.effects[effectIndex].multiplier;
            break;
        }
    }

    // Same-type attack bonus: 1.5 if the move's type matches one of the attacker's types, otherwise 1.0.
    double sameTypeBonus = 1.0;
    if (strcmp(move->type.name, attacker->types[0].name) == 0 ||
        strcmp(move->type.name, attacker->types[1].name) == 0) {
        sameTypeBonus = 1.5;
    }

    // damage = power * attack / defense * typeEffect1 * typeEffect2 * sameTypeBonus
    // attackStat and defenseStat are doubles, so the division keeps its decimal part.
    double damageAsDecimal = move->power * (attackStat / defenseStat) * typeEffect1 * typeEffect2 * sameTypeBonus;
    int damage = (int)damageAsDecimal;

    // Subtract the damage. HP never goes below 0.
    defender->currentHP -= damage;
    if (defender->currentHP < 0) {
        defender->currentHP = 0;
    }

    printf("%s used %s for %d damage!\n", attacker->name, move->name, damage);
    return damage;
}

int main(void) {
    // Seed the random number generator with the current time, so each run picks different Pokemon.
    srand((unsigned int)time(NULL));

    Type types[ATTACKING_TYPE_COUNT];
    Move *moves = NULL;
    int moveCount = 0;
    Pokemon *pokemons = NULL;
    int pokemonCount = 0;
    Player player1;
    Player player2;

    initialize(types, &moves, &moveCount, &pokemons, &pokemonCount, &player1, &player2);

    // The game and memory cleanup are added in later steps.
    return 0;
}

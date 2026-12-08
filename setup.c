#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "pokemon.h"

int countLines(char fileName[]) {  // opens the file, counts its lines and closes it, or gives -1 if it can't open it
    FILE *file = fopen(fileName, "r");
    if (file == NULL) {
        printf("Error: could not open %s\n", fileName);
        return -1;
    }

    char line[256];
    int lineCount = 0;
    while (fgets(line, sizeof(line), file) != NULL) {  // every fgets call reads one line
        lineCount++;
    }
    fclose(file);
    return lineCount;
}

void findType(Type types[], char typeName[], Type *foundType) {  // copies the type with this name out of the type chart
    for (int typeIndex = 0; typeIndex < ATTACKING_TYPE_COUNT; typeIndex++) {
        if (strcmp(types[typeIndex].name, typeName) == 0) {
            *foundType = types[typeIndex];
            return;
        }
    }
}

int initializeTypes(Type types[]) {  // every type in types.txt is its name followed by 18 lines of "defender multiplier"
    FILE *file = fopen("types.txt", "r");
    if (file == NULL) {
        printf("Error: could not open types.txt\n");
        return 1;
    }

    for (int typeIndex = 0; typeIndex < ATTACKING_TYPE_COUNT; typeIndex++) {
        Type *type = &types[typeIndex];
        if (fscanf(file, "%19s", type->name) != 1) {
            printf("Error: could not read types.txt\n");
            fclose(file);
            return 1;
        }

        for (int effectIndex = 0; effectIndex < ATTACKING_TYPE_COUNT; effectIndex++) {
            TypeEffect *effect = &type->effects[effectIndex];
            strcpy(effect->atkName, type->name);
            if (fscanf(file, "%19s %lf", effect->defName, &effect->multiplier) != 2) {
                printf("Error: could not read types.txt\n");
                fclose(file);
                return 1;
            }
        }

        TypeEffect *noneEffect = &type->effects[ATTACKING_TYPE_COUNT];  // the last slot is None, which always does normal damage
        strcpy(noneEffect->atkName, type->name);
        strcpy(noneEffect->defName, "None");
        noneEffect->multiplier = 1.0;
    }

    fclose(file);
    return 0;
}

int initializeMoves(Move **moves, int *moveCount, Type types[]) {  // every line of moves.txt is one move
    *moveCount = countLines("moves.txt");
    if (*moveCount == -1) {
        return 1;
    }

    *moves = malloc(*moveCount * sizeof(Move));  // one Move for every line of the file
    if (*moves == NULL) {
        printf("Error: not enough memory for the moves\n");
        return 1;
    }

    FILE *file = fopen("moves.txt", "r");  // opened again so reading starts from the first line
    if (file == NULL) {
        printf("Error: could not open moves.txt\n");
        return 1;
    }

    for (int moveIndex = 0; moveIndex < *moveCount; moveIndex++) {
        Move *move = &(*moves)[moveIndex];
        char typeName[TYPE_NAME_LENGTH];
        char categoryName[TYPE_NAME_LENGTH];
        if (fscanf(file, "%49s %19s %19s %lf", move->name, typeName, categoryName, &move->power) != 4) {
            printf("Error: could not read moves.txt\n");
            fclose(file);
            return 1;
        }
        findType(types, typeName, &move->type);

        if (strcmp(categoryName, "Physical") == 0) {  // physical moves reach 2 cells and special moves reach 4
            move->category = PHYSICAL;
            move->range = 2;
        } else {
            move->category = SPECIAL;
            move->range = 4;
        }
    }

    fclose(file);
    return 0;
}

int initializePokemons(Pokemon **pokemons, int *pokemonCount, Type types[], Move allMoves[], int moveCount) {  // every line of pokemon.txt is one Pokemon
    *pokemonCount = countLines("pokemon.txt");
    if (*pokemonCount == -1) {
        return 1;
    }

    *pokemons = malloc(*pokemonCount * sizeof(Pokemon));  // one Pokemon for every line of the file
    if (*pokemons == NULL) {
        printf("Error: not enough memory for the Pokemon\n");
        return 1;
    }

    FILE *file = fopen("pokemon.txt", "r");  // opened again so reading starts from the first line
    if (file == NULL) {
        printf("Error: could not open pokemon.txt\n");
        return 1;
    }

    for (int pokemonIndex = 0; pokemonIndex < *pokemonCount; pokemonIndex++) {
        Pokemon *pokemon = &(*pokemons)[pokemonIndex];
        char firstTypeName[TYPE_NAME_LENGTH];
        char secondTypeName[TYPE_NAME_LENGTH];
        if (fscanf(file, "%49s %19s %19s %d %d %d %d %d %d", pokemon->name, firstTypeName, secondTypeName,
                   &pokemon->maxHP, &pokemon->attack, &pokemon->defense,
                   &pokemon->spAtk, &pokemon->spDef, &pokemon->speed) != 9) {
            printf("Error: could not read pokemon.txt\n");
            fclose(file);
            return 1;
        }
        pokemon->currentHP = pokemon->maxHP;

        findType(types, firstTypeName, &pokemon->types[0]);
        if (strcmp(secondTypeName, "-") == 0) {  // a dash means the Pokemon only has one type
            strcpy(pokemon->types[1].name, "None");
        } else {
            findType(types, secondTypeName, &pokemon->types[1]);
        }

        for (int moveSlot = 0; moveSlot < MOVE_COUNT; moveSlot++) {  // picks 4 random moves and tries again if a move is already taken
            int randomIndex;
            int alreadyTaken;
            do {
                randomIndex = rand() % moveCount;
                alreadyTaken = 0;
                for (int earlierSlot = 0; earlierSlot < moveSlot; earlierSlot++) {
                    if (strcmp(pokemon->moves[earlierSlot].name, allMoves[randomIndex].name) == 0) {
                        alreadyTaken = 1;
                    }
                }
            } while (alreadyTaken);
            pokemon->moves[moveSlot] = allMoves[randomIndex];
        }
    }

    fclose(file);
    return 0;
}

int initialize(Type types[], Move **moves, int *moveCount, Pokemon **pokemons, int *pokemonCount,
               Player *player1, Player *player2) {  // loads the files, then gives both players a team and a starting cell
    srand(time(NULL));

    if (initializeTypes(types) != 0 ||  // stops at the first file that fails, main frees anything already allocated
        initializeMoves(moves, moveCount, types) != 0 ||
        initializePokemons(pokemons, pokemonCount, types, *moves, *moveCount) != 0) {
        return 1;
    }

    Player *players[2] = {player1, player2};
    for (int playerIndex = 0; playerIndex < 2; playerIndex++) {
        Player *player = players[playerIndex];

        for (int teamSlot = 0; teamSlot < TEAM_SIZE; teamSlot++) {  // picks 6 random Pokemon, comparing names since pokemon.txt has a few twice
            int randomIndex;
            int alreadyTaken;
            do {
                randomIndex = rand() % *pokemonCount;
                alreadyTaken = 0;
                for (int earlierSlot = 0; earlierSlot < teamSlot; earlierSlot++) {
                    if (strcmp(player->Pokemons[earlierSlot].name, (*pokemons)[randomIndex].name) == 0) {
                        alreadyTaken = 1;
                    }
                }
            } while (alreadyTaken);
            player->Pokemons[teamSlot] = (*pokemons)[randomIndex];
        }
        player->currentIndex = 1;
    }

    strcpy(player1->name, "Player 1");
    strcpy(player2->name, "Player 2");
    player1->position.x = 0;
    player1->position.y = 4;
    player2->position.x = 9;
    player2->position.y = 4;
    return 0;
}

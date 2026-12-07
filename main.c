#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "structs.h"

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

int main(void) {
    // Nothing is called from main yet. Game setup is added in a later step.
    return 0;
}

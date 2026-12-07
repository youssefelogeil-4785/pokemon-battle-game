#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "structs.h"
#include "functions.h"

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

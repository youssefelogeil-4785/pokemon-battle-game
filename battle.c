#include <stdio.h>
#include <string.h>
#include "pokemon.h"

int calculateDistance(Position firstPosition, Position secondPosition) {  // Manhattan distance, the column gap plus the row gap
    int columnDifference = firstPosition.x - secondPosition.x;
    int rowDifference = firstPosition.y - secondPosition.y;
    if (columnDifference < 0) {
        columnDifference = -columnDifference;
    }
    if (rowDifference < 0) {
        rowDifference = -rowDifference;
    }
    return columnDifference + rowDifference;
}

void printBoard(Player *player1, Player *player2) {  // draws the board, then both active Pokemon and how far apart they are
    printf("\n   0 1 2 3 4 5 6 7 8 9\n");
    for (int row = 0; row < BOARD_SIZE; row++) {
        printf("%2d ", row);
        for (int column = 0; column < BOARD_SIZE; column++) {
            if (column == player1->position.x && row == player1->position.y) {
                printf("1 ");
            } else if (column == player2->position.x && row == player2->position.y) {
                printf("2 ");
            } else {
                printf(". ");
            }
        }
        printf("\n");
    }

    Pokemon *activePokemon1 = &player1->Pokemons[player1->currentIndex];
    Pokemon *activePokemon2 = &player2->Pokemons[player2->currentIndex];
    printf("\n1: %-12s HP %d/%d\t(%d,%d)\n", activePokemon1->name, activePokemon1->currentHP, activePokemon1->maxHP,
           player1->position.x, player1->position.y);
    printf("2: %-12s HP %d/%d\t(%d,%d)\n", activePokemon2->name, activePokemon2->currentHP, activePokemon2->maxHP,
           player2->position.x, player2->position.y);
    printf("Distance: %d\n", calculateDistance(player1->position, player2->position));
}

int applyDamage(Pokemon *attacker, Pokemon *defender, Move *move, int distance) {  // hits the defender and gives back the damage, or -1 for a miss
    if (distance > move->range) {
        printf("%s is out of range! (distance %d, range %d)\n", move->name, distance, move->range);
        return -1;
    }

    double attackStat = attacker->attack;  // physical moves use attack and defense, special moves use spAtk and spDef
    double defenseStat = defender->defense;
    if (move->category == SPECIAL) {
        attackStat = attacker->spAtk;
        defenseStat = defender->spDef;
    }

    double typeEffects[2] = {1.0, 1.0};
    for (int defenderTypeIndex = 0; defenderTypeIndex < 2; defenderTypeIndex++) {  // looks up how well the move hits each of the defender's types
        for (int effectIndex = 0; effectIndex < TYPE_EFFECT_COUNT; effectIndex++) {
            TypeEffect *effect = &move->type.effects[effectIndex];
            if (strcmp(effect->defName, defender->types[defenderTypeIndex].name) == 0) {
                typeEffects[defenderTypeIndex] = effect->multiplier;
            }
        }
    }

    double sameTypeBonus = 1.0;  // the move gets 1.5x when it has the same type as the attacker
    if (strcmp(move->type.name, attacker->types[0].name) == 0 ||
        strcmp(move->type.name, attacker->types[1].name) == 0) {
        sameTypeBonus = 1.5;
    }

    int damage = move->power * (attackStat / defenseStat) * typeEffects[0] * typeEffects[1] * sameTypeBonus;
    defender->currentHP -= damage;
    if (defender->currentHP < 0) {
        defender->currentHP = 0;
    }
    return damage;
}

#include <stdio.h>
#include <string.h>


enum card_position {
    HAND_PREFLOP = 2,
    FLOP = 5,
    TURN = 6,
    RIVER = 7,
};


typedef struct { //[num] [? ? \0]
    char flop[3][3];
    char turn[3];
    char river[3];
    char hand[2][3];
} states;

#define START_STATE { \
    .flop  = { "??", "??", "??" }, \
    .turn  = "??", \
    .river = "??", \
    .hand  = { "??", "??" } \
}

int counter = 0;


int start(states *game, char *cards[], int pozition);
void add_card_to_state(states *game, char *cards[] , int position);
void print_state(states *game);

int main() {
    states game = START_STATE;
    start(&game, (char *[]){"Ah", "Kh"}, HAND_PREFLOP);
    start(&game, (char *[]){"Ah", "Kh", "2d", "3c", "4h"}, FLOP);
    start(&game, (char *[]){"Ah", "Kh", "2d", "3c", "4h", "5s"}, TURN);
    start(&game, (char *[]){"Ah", "Kh","2d", "3c", "4h", "5s", "6d"}, RIVER);
    
    
    return 0;
}


int start(states *game, char *cards[], int pozition) {
    add_card_to_state(game, cards, pozition);
    print_state(game);
};


void add_card_to_state(states *game, char *cards[] , int position) {
    for (int i = 0; i < position; i++) {
        if (i < 2) {
            // 0, 1 -> Hand
            strncpy(game->hand[i], cards[i], 2);
            game->hand[i][2] = '\0';
        } else if (i < 5) {
            // 2, 3, 4 -> Flop
            strncpy(game->flop[i - 2], cards[i], 2);
            game->flop[i - 2][2] = '\0';
        } else if (i == 5) {
            // 5 -> Turn
            strncpy(game->turn, cards[i], 2);
            game->turn[2] = '\0';
        } else if (i == 6) {
            // 6 -> River
            strncpy(game->river, cards[i], 2);
            game->river[2] = '\0';
        }
    }
}

void print_state(states *game){
    counter++;
    printf("\n\n\nRound: %d\n", counter);
    printf("Flop: %s %s %s\n", game->flop[0], game->flop[1], game->flop[2]);
    printf("Turn: %s\n", game->turn);
    printf("River: %s\n", game->river);
    printf("Hand: %s %s\n", game->hand[0], game->hand[1]);
}


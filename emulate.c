#include <stdio.h>

const char * point(const char *cards[], int position, int player_count, double TEMP_UP, double TEMP_DOWN);


int main(void) {


    double TEMP_UP = 0.02;
    double TEMP_DOWN = 0.05;
    int player_count = 4;

    const int stage_counts[4] = {2, 5, 6, 7}; // Stages: 2, 5, 6, 7 cards

    int position = stage_counts[0]; // Example: Pre-flop (2 cards)

    // cards
    const char *cards[2];
    cards[0] = "Ah"; // Ace of Hearts
    cards[1] = "Kd"; // King of Diamonds
    
    printf("Stage (%d cards): ", position);
    
    for (int j = 0; j < position; j++) {
        printf("%s ", cards[j]);
    }
    
    printf("\t");
    printf("%s", point(cards, position, player_count, TEMP_UP, TEMP_DOWN));


    return 0;
}

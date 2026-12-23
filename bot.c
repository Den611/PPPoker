#include <stdio.h>
#include <string.h>
#include <stdlib.h>

double monte_karlo(const char *cards[], int position, int player_count);

const char* point(const char *cards[], int position, int player_count, double TEMP_UP, double TEMP_DOWN) {

    double win_rate = monte_karlo(cards, position, player_count);

    // printf("Win probability: %.2f%%\n", win_rate * 100.0);
    if (win_rate < (1.0 / player_count) - TEMP_DOWN) {
        return "Fold\n";
    } else if (win_rate >= 0.9 - TEMP_DOWN) {
        return "ALL IN!!!!\n";
    } else if (win_rate > (1.0 / player_count) + TEMP_UP) {
        return "Raise\n";
    } else {
        return "Call\n";
    }
}

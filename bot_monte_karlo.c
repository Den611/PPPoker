#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>

enum Card_position {
    HAND_PREFLOP = 2,
    FLOP = 5,
    TURN = 6,
    RIVER = 7,
};

typedef struct {
    char flop[3][3];
    char turn[3];
    char river[3];
    char hand[2][3];
} States;

// Probabilities for the player with known cards, each in [0, 1].
typedef struct {
    double win;
    double tie;
    double loss;
    double total_for_win;  
} Odds;

#define FULL_DECK ((1ULL << 52) - 1)
#define SIMULATIONS 100000
#define PLAYER_COUNT 4  
#define MAX_PLAYERS ((52 - 5) / 2)
#define TEMP_DOWN 0.02
#define TEMP_UP 0.05
#define ITERATIONS 100


#define monte_karlo_STATE { \
    .flop  = { "??", "??", "??" }, \
    .turn  = "??", \
    .river = "??", \
    .hand  = { "??", "??" } \
}

static const char *DECK[52] = {
    "Ah", "Kh", "Qh", "Jh", "Th", "9h", "8h", "7h", "6h", "5h", "4h", "3h", "2h",
    "Ad", "Kd", "Qd", "Jd", "Td", "9d", "8d", "7d", "6d", "5d", "4d", "3d", "2d",
    "Ac", "Kc", "Qc", "Jc", "Tc", "9c", "8c", "7c", "6c", "5c", "4c", "3c", "2c",
    "As", "Ks", "Qs", "Js", "Ts", "9s", "8s", "7s", "6s", "5s", "4s", "3s", "2s"
};

int counter = 0;

void add_card_to_state(States *game, const char *cards[], int position);
void print_state(States *game);
int card_to_index(const char *card);
bool calculate_odds(const char *cards[], int position, int player_count, Odds *odds); // Было void
uint32_t evaluate_7cards(const int cards[7]);
double monte_karlo(const char *cards[], int position, int player_count);



// int main(void) {
//     srand((unsigned int)time(NULL));
// 
//     int deck_indices[52];
//     for (int c = 0; c < 52; c++) {
//         deck_indices[c] = c;
//     }
// 
//     const int stage_counts[4] = {HAND_PREFLOP, FLOP, TURN, RIVER}; // Stages: 2, 5, 6, 7 cards
// 
//     for (int i = 0; i < ITERATIONS; i++) {
//         printf("\n Iteration: %d \n", i + 1);
// 
//         int position = stage_counts[rand() % 4];
// 
//         // Shuffle cards
//         const char *cards[7];
//         for (int j = 0; j < position; j++) {
//             int r = j + rand() % (52 - j);
//             int temp = deck_indices[j];
//             deck_indices[j] = deck_indices[r];
//             deck_indices[r] = temp;
// 
//             cards[j] = DECK[deck_indices[j]];
//         }
// 
//         printf("Stage (%d cards): ", position);
//         for (int j = 0; j < position; j++) {
//             printf("%s ", cards[j]);
//         }
//         printf("\t");
// 
//         double win_rate = monte_karlo(cards, position, PLAYER_COUNT);
//         // printf("Win probability: %.2f%%\n", win_rate * 100.0);
// 
//         if (win_rate < (1.0/PLAYER_COUNT)-TEMP_DOWN) {
//             printf("Folt. %lf \n", win_rate);
//         } else if (win_rate >= 0.9-TEMP_DOWN) {
//             printf("ALL IN!!!!!!. %lf \n", win_rate);
//         } else if (win_rate > (1.0/PLAYER_COUNT)+TEMP_UP) {
//             printf("Raise. %lf \n", win_rate);
//         }else {
//             printf("Call. %lf \n", win_rate);
//         }
//     }
// 
//     return 0;
// }


double monte_karlo(const char *cards[], int position, int player_count) {
    Odds odds = {0};
    if (!calculate_odds(cards, position, PLAYER_COUNT, &odds)) {
        printf("ERROR!\n");
        return -1.0;
    }

    printf("Win: %.2f%% | Tie: %.2f%% | Loss: %.2f%%\n",
           odds.win * 100.0, odds.tie * 100.0, odds.loss * 100.0);

    odds.total_for_win = odds.win + odds.tie / player_count;

    return odds.total_for_win;
}


void add_card_to_state(States *game, const char *cards[], int position) {
    for (int i = 0; i < position; i++) {
        if (i < 2) {
            strncpy(game->hand[i], cards[i], 2);
            game->hand[i][2] = '\0';
        } else if (i < 5) {
            strncpy(game->flop[i - 2], cards[i], 2);
            game->flop[i - 2][2] = '\0';
        } else if (i == 5) {
            strncpy(game->turn, cards[i], 2);
            game->turn[2] = '\0';
        } else if (i == 6) {
            strncpy(game->river, cards[i], 2);
            game->river[2] = '\0';
        }
    }
}

int card_to_index(const char *card) {
    if (!card) return -1;
    for (int i = 0; i < 52; i++) {
        if (strcmp(card, DECK[i]) == 0) return i;
    }
    return -1;
}

void print_state(States *game) {
    counter++;
    printf("\n\n\nRound: %d\n", counter);
    printf("Hand : %s %s\n", game->hand[0], game->hand[1]);
    printf("Flop : %s %s %s\n", game->flop[0], game->flop[1], game->flop[2]);
    printf("Turn : %s\n", game->turn);
    printf("River: %s\n", game->river);
}

static int get_straight_high(uint16_t mask) {
    for (int high = 12; high >= 4; high--) {
        uint16_t pattern = 0x1F << (high - 4);
        if ((mask & pattern) == pattern) return high;
    }
    if ((mask & 0x100F) == 0x100F) return 3;
    return -1;
}

// find strong in int cards[7] and return score as uint32_t
uint32_t evaluate_7cards(const int cards[7]) {
    int rank_counts[13] = {0};
    int suit_counts[4] = {0};
    uint16_t suit_masks[4] = {0};
    uint16_t all_ranks_mask = 0;

    for (int i = 0; i < 7; i++) {
        int suit = cards[i] / 13;
        int rank = 12 - (cards[i] % 13);
        rank_counts[rank]++;
        suit_counts[suit]++;
        suit_masks[suit] |= (1U << rank);
        all_ranks_mask |= (1U << rank);
    }

    // check for flush and straight flush
    int flush_suit = -1;
    for (int s = 0; s < 4; s++) {
        if (suit_counts[s] >= 5) {
            flush_suit = s;
            break;
        }
    }

    if (flush_suit != -1) {
        int sf_high = get_straight_high(suit_masks[flush_suit]);
        if (sf_high != -1) {
            return (8U << 20) | (sf_high << 16); // Стрит-флеш
        }
    }

    // count pairs, trips, quads
    int quads = -1;
    int trips[2] = {-1, -1}, trip_cnt = 0;
    int pairs[3] = {-1, -1, -1}, pair_cnt = 0;

    for (int r = 12; r >= 0; r--) {
        if (rank_counts[r] == 4) {
            quads = r;
        } else if (rank_counts[r] == 3) {
            if (trip_cnt < 2) trips[trip_cnt++] = r;
        } else if (rank_counts[r] == 2) {
            if (pair_cnt < 3) pairs[pair_cnt++] = r;
        }
    }

    // four of a kind
    if (quads != -1) {
        int kicker = -1;
        for (int r = 12; r >= 0; r--) {
            if (r != quads && rank_counts[r] > 0) {
                kicker = r;
                break;
            }
        }
        return (7U << 20) | (quads << 16) | (kicker << 12);
    }

    // full house
    if (trip_cnt >= 2 || (trip_cnt == 1 && pair_cnt >= 1)) {
        int t = trips[0];
        int p = (trip_cnt >= 2) ? trips[1] : pairs[0];
        return (6U << 20) | (t << 16) | (p << 12);
    }

    // flush
    if (flush_suit != -1) {
        uint32_t score = (5U << 20);
        uint16_t m = suit_masks[flush_suit];
        int shift = 16;
        for (int r = 12; r >= 0 && shift >= 0; r--) {
            if (m & (1U << r)) {
                score |= (r << shift);
                shift -= 4;
            }
        }
        return score;
    }

    // straight
    int st_high = get_straight_high(all_ranks_mask);
    if (st_high != -1) {
        return (4U << 20) | (st_high << 16);
    }

    // three of a kind
    if (trip_cnt == 1) {
        uint32_t score = (3U << 20) | (trips[0] << 16);
        int shift = 12;
        for (int r = 12; r >= 0 && shift >= 8; r--) {
            if (r != trips[0] && rank_counts[r] > 0) {
                score |= (r << shift);
                shift -= 4;
            }
        }
        return score;
    }

    // two pairs
    if (pair_cnt >= 2) {
        int kicker = -1;
        for (int r = 12; r >= 0; r--) {
            if (r != pairs[0] && r != pairs[1] && rank_counts[r] > 0) {
                kicker = r;
                break;
            }
        }
        return (2U << 20) | (pairs[0] << 16) | (pairs[1] << 12) | (kicker << 8);
    }

    // one pair
    if (pair_cnt == 1) {
        uint32_t score = (1U << 20) | (pairs[0] << 16);
        int shift = 12;
        for (int r = 12; r >= 0 && shift >= 4; r--) {
            if (r != pairs[0] && rank_counts[r] > 0) {
                score |= (r << shift);
                shift -= 4;
            }
        }
        return score;
    }

    // high card
    uint32_t score = 0;
    int shift = 16;
    for (int r = 12; r >= 0 && shift >= 0; r--) {
        if (rank_counts[r] > 0) {
            score |= (r << shift);
            shift -= 4;
        }
    }
    return score;
}

static uint32_t evaluate_player(const int hand[2], const int board[5]) {
    int cards[7] = {hand[0], hand[1], board[0], board[1], board[2], board[3], board[4]};
    return evaluate_7cards(cards);
}

// cards monte_karlos with the player's hand, followed by any known community cards.
// On invalid input, return false and leave the caller's result unchanged.
bool calculate_odds(const char *cards[], int position, int player_count, Odds *odds) {
    if (!cards || !odds || player_count < 2 || player_count > MAX_PLAYERS) return false;
    if (position != HAND_PREFLOP && (position < FLOP || position > RIVER)) return false;

    uint64_t deck = FULL_DECK;
    int known_cards[7];
    for (int i = 0; i < position; i++) {
        int index = card_to_index(cards[i]);
        if (index < 0 || !(deck & (1ULL << index))) return false;
        known_cards[i] = index;
        deck &= ~(1ULL << index);
    }

    int remaining[52];
    int rem_count = 0;

    // initialize remaining cards
    for (int i = 0; i < 52; i++) {
        if (deck & (1ULL << i)) {
            remaining[rem_count++] = i;
        }
    }

    const int cards_needed = (7 - position) + 2 * (player_count - 1);
    int board[5];
    int wins = 0, ties = 0, losses = 0;
    for (int i = 2; i < position; i++) {
        board[i - 2] = known_cards[i];
    }

    for (int sim = 0; sim < SIMULATIONS; sim++) {
        // Shuffle remaining cards
        for (int i = 0; i < cards_needed; i++) {
            int j = i + rand() % (rem_count - i);
            int temp = remaining[i];
            remaining[i] = remaining[j];
            remaining[j] = temp;
        }

        int idx = 0;
        // Complete the shared board once, then deal two distinct cards per opponent.
        for (int b = position - 2; b < 5; b++) {
            board[b] = remaining[idx++];
        }

        uint32_t hero_score = evaluate_player(known_cards, board);
        uint32_t best_opponent = 0;
        for (int p = 1; p < player_count; p++) {
            uint32_t score = evaluate_player(&remaining[idx], board);
            idx += 2;
            if (score > best_opponent) best_opponent = score;
            if (best_opponent > hero_score) break;
        }

        if (hero_score > best_opponent) {
            wins++;
        } else if (hero_score == best_opponent) {
            ties++;
        } else {
            losses++;
        }
    }

    odds->win = wins / (double)SIMULATIONS;
    odds->tie = ties / (double)SIMULATIONS;
    odds->loss = losses / (double)SIMULATIONS;
    // printf("Win: %.4f, Tie: %.4f, Loss: %.4f\n", odds->win, odds->tie, odds->loss);
    return true;
}

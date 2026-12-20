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

#define FULL_DECK ((1ULL << 52) - 1)
#define SIMULATIONS 100000

#define START_STATE { \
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

void start(States *game, char *cards[], int position);
void add_card_to_state(States *game, char *cards[], int position);
void print_state(States *game);
int card_to_index(const char *card);
void calculate_odds(uint64_t base_deck, const int known_cards[], int position);
uint32_t evaluate_7cards(const int cards[7]);

int main(void) {
    srand((unsigned int)time(NULL));

    States game = START_STATE;
    start(&game, (char *[]){"Ah", "Kh"}, HAND_PREFLOP);
    start(&game, (char *[]){"Ah", "Kh", "2d", "3c", "4h"}, FLOP);
    start(&game, (char *[]){"Ah", "Kh", "2d", "3c", "4h", "5s"}, TURN);
    start(&game, (char *[]){"Ah", "Kh", "2d", "3c", "4h", "5s", "6d"}, RIVER);

    return 0;
}

void start(States *game, char *cards[], int position) {
    add_card_to_state(game, cards, position);
    print_state(game);

    uint64_t deck = FULL_DECK;
    int known_cards[7] = {-1, -1, -1, -1, -1, -1, -1};

    for (int i = 0; i < position; i++) {
        int index = card_to_index(cards[i]);
        known_cards[i] = index;
        if (index != -1) {
            deck &= ~(1ULL << index);
        }
    }

    calculate_odds(deck, known_cards, position);
}

void add_card_to_state(States *game, char *cards[], int position) {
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
    if (!card || card[0] == '?') return -1;

    int rank = -1;
    switch (card[0]) {
        case 'A': rank = 0;  break;
        case 'K': rank = 1;  break;
        case 'Q': rank = 2;  break;
        case 'J': rank = 3;  break;
        case 'T': rank = 4;  break;
        case '9': rank = 5;  break;
        case '8': rank = 6;  break;
        case '7': rank = 7;  break;
        case '6': rank = 8;  break;
        case '5': rank = 9;  break;
        case '4': rank = 10; break;
        case '3': rank = 11; break;
        case '2': rank = 12; break;
        default: return -1;
    }

    int suit = -1;
    switch (card[1]) {
        case 'h': suit = 0; break;
        case 'd': suit = 1; break;
        case 'c': suit = 2; break;
        case 's': suit = 3; break;
        default: return -1;
    }

    return suit * 13 + rank;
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

void calculate_odds(uint64_t base_deck, const int known_cards[], int position) {
    int remaining[52];
    int rem_count = 0;

    // initialize remaining cards
    for (int i = 0; i < 52; i++) {
        if (base_deck & (1ULL << i)) {
            remaining[rem_count++] = i;
        }
    }

    int cards_needed = (7 - position) + 2; // unknown cards for hero + 2 for opponent !!!!!!!!!!!!!!!!!!!!! 
    int wins = 0, ties = 0, losses = 0;

    int hero_7[7];
    int opp_7[7];

    for (int i = 0; i < position; i++) {
        hero_7[i] = known_cards[i];
        if (i >= 2) {
            opp_7[i] = known_cards[i]; // flop, turn, river are shared
        }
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
        // Deal unknown cards to hero
        for (int b = position; b < 7; b++) {
            int card = remaining[idx++];
            hero_7[b] = card;
            opp_7[b] = card;
        }

        // Deal two unknown cards to opponent
        opp_7[0] = remaining[idx++];
        opp_7[1] = remaining[idx++];

        uint32_t hero_score = evaluate_7cards(hero_7);
        uint32_t opp_score = evaluate_7cards(opp_7);

        if (hero_score > opp_score) {
            wins++;
        } else if (hero_score == opp_score) {
            ties++;
        } else {
            losses++;
        }
    }

    printf("Odds (%d sims): Win: %.2f%% | Tie: %.2f%% | Lose: %.2f%%\n", SIMULATIONS,
           (wins / (double)SIMULATIONS) * 100.0,
           (ties / (double)SIMULATIONS) * 100.0,
           (losses / (double)SIMULATIONS) * 100.0);

}

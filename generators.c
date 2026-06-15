/* generators.c — Générateurs de préambules de référence */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>

/* effectue la transformation du binaire au BPSK (Binary Phase-Shift Keying): 1 -> 1, 0 -> -1 */
int8_t bpsk_map(int bit) {
    if (bit == 1) {
        return +1;
    } else {
        return -1;
    }
}

/* génère une suite aléatoire en BPSK de longueur N et la stocke dans seq */
void generate_random_bpsk(int8_t *seq, int N) {
    for (int n = 0; n < N; n++) {
        int bit;
        if (rand() > RAND_MAX / 2) {
            bit = 1;
        } else {
            bit = 0;
        }
        seq[n] = bpsk_map(bit);
    }
}

/* génère les N premiers termes du LFSR de période 2^8 avec pour postion initiale 1 */
void generate_m_sequence(int8_t *seq, int N) {
    uint8_t lfsr = 1;
    for (int n = 0; n < N; n++) {
        int output_bit = lfsr & 1;
        int feedback = ((lfsr >> 0) ^ (lfsr >> 2) ^ (lfsr >> 3) ^ (lfsr >> 4)) & 1;
        lfsr = (lfsr >> 1) | (feedback << 7);
        seq[n] = bpsk_map(output_bit);
    }
}

/* affiche les N premiers termes de la sequence seq */
void print_sequence(const char *name, const int8_t *seq, int N) {
    printf("%s : ", name);
    for (int n = 0; n < N; n++) {
        printf("%+d ", seq[n]);
    }
    printf("\n");
}

int main(void) {
    srand((unsigned int)time(NULL));
    const int N = 32;
    int8_t seq[256];
    generate_random_bpsk(seq, N);
    print_sequence("Random (essai 1)", seq, N);
    generate_random_bpsk(seq, N);
    print_sequence("Random (essai 2)", seq, N);
    generate_m_sequence(seq, N);
    print_sequence("m-sequence (1)", seq, N);
    generate_m_sequence(seq, N);
    print_sequence("m-sequence (2)", seq, N);
    int8_t seq_full[255];
    generate_m_sequence(seq_full, 255);
    int count_plus = 0;
    int count_minus = 0;
    for (int i = 0; i < 255; i++) {
        if (seq_full[i] == +1) {
            count_plus = count_plus + 1;
        } else {
            count_minus = count_minus + 1;
        }
    }
    printf("\nTest d'equilibre sur N=255 : %d (+1) / %d (-1)\n",
           count_plus, count_minus);
    return 0;
}
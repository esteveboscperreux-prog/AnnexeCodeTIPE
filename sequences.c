/* sequences.c — Générateur générique de suites k-automatiques */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#define MAX_DIGITS 32

typedef struct {
    int base;
    int num_states;
    int initial_state;
    int *delta;   /* taille num_states * base, accès : delta[q * base + d] */
    int *tau;     /* taille num_states */
} dfao_t;

/* instancie un nouveau DFAO en base "base" et avec num_states états */
dfao_t *dfao_create(int base, int num_states) {
    dfao_t *a = malloc(sizeof(dfao_t));
    a->base = base;
    a->num_states = num_states;
    a->initial_state = 0;
    a->delta = malloc(sizeof(int) * num_states * base);
    a->tau = malloc(sizeof(int) * num_states);
    return a;
}

/* libère le DFAO */
void dfao_destroy(dfao_t *a) {
    if (a == NULL) {
        return;
    }
    free(a->delta);
    free(a->tau);
    free(a);
}

/* effectue la transformation du binaire au BPSK (Binary Phase-Shift Keying): 1 -> 1, 0 -> -1 */
int8_t bpsk_map(int bit) {
    if (bit == 1) {
        return +1;
    } else {
        return -1;
    }
}

/* construit l'automate de Thue-Morse : 2 états, le n-ième terme est la parité du nombre de 1 dans l'écriture binaire de n */
dfao_t *build_thue_morse(void) {
    dfao_t *a = dfao_create(2, 2);
    a->initial_state = 0;
    a->delta[0 * a->base + 0] = 0;
    a->delta[0 * a->base + 1] = 1;
    a->delta[1 * a->base + 0] = 1;
    a->delta[1 * a->base + 1] = 0;
    a->tau[0] = 0;
    a->tau[1] = 1;
    return a;
}

/* construit l'automate de Rudin-Shapiro : 4 états = (dernier_bit, parité des "11") */
dfao_t *build_rudin_shapiro(void) {
    dfao_t *a = dfao_create(2, 4);
    a->initial_state = 0;

    a->delta[0 * 2 + 0] = 0;   
    a->delta[0 * 2 + 1] = 1;   
    a->delta[1 * 2 + 0] = 0;   
    a->delta[1 * 2 + 1] = 3;  
    a->delta[2 * 2 + 0] = 2;    
    a->delta[2 * 2 + 1] = 3;  
    a->delta[3 * 2 + 0] = 2;    
    a->delta[3 * 2 + 1] = 1;    

    a->tau[0] = 0;   
    a->tau[1] = 0;  
    a->tau[2] = 1; 
    a->tau[3] = 1;   

    return a;
}

/* Génération naïve : O(N log N). */
void generate_naive(const dfao_t *a, int8_t *seq, int N) {
    int digits[MAX_DIGITS];
    int temp_digits[MAX_DIGITS];

    for (int n = 0; n < N; n++) {
        int len = 0;
        int m = n;
        while (m > 0) {
            temp_digits[len] = m % a->base;
            len = len + 1;
            m = m / a->base;
        }

        for (int i = 0; i < len; i++) {
            digits[i] = temp_digits[len - 1 - i];
        }

        int state = a->initial_state;
        for (int i = 0; i < len; i++) {
            int d = digits[i];
            state = a->delta[state * a->base + d];
        }

        seq[n] = bpsk_map(a->tau[state]);
    }
}

/* Génération incrémentale MSD : O(N) amorti.
 * Réutilise la trajectoire d'états du préfixe inchangé. */
void generate_incremental(const dfao_t *a, int8_t *seq, int N) {
    int digits[MAX_DIGITS];
    int state_path[MAX_DIGITS + 1];
    int len = 0;

    state_path[0] = a->initial_state;
    seq[0] = bpsk_map(a->tau[state_path[0]]);

    for (int n = 1; n < N; n++) {
        int carry_pos = len - 1;

        while (carry_pos >= 0 && digits[carry_pos] == a->base - 1) {
            digits[carry_pos] = 0;
            carry_pos = carry_pos - 1;
        }

        int first_changed;

        if (carry_pos < 0) {
            for (int i = len; i > 0; i--) {
                digits[i] = digits[i - 1];
            }
            digits[0] = 1;
            len = len + 1;
            first_changed = 0;
        } else {
            digits[carry_pos] = digits[carry_pos] + 1;
            first_changed = carry_pos;
        }

        for (int i = first_changed; i < len; i++) {
            int q = state_path[i];
            int d = digits[i];
            state_path[i + 1] = a->delta[q * a->base + d];
        }

        seq[n] = bpsk_map(a->tau[state_path[len]]);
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

/* vérifie l'égalité des deux suites sur les N premiers termes*/
int sequences_equal(const int8_t *a, const int8_t *b, int N) {
    for (int n = 0; n < N; n++) {
        if (a[n] != b[n]) {
            return 0;
        }
    }
    return 1;
}

int main(void) {
    const int N = 16;
    int8_t seq_naive[64];
    int8_t seq_incr[64];

    dfao_t *tm = build_thue_morse();
    generate_naive(tm, seq_naive, N);
    print_sequence("Thue-Morse (naive)", seq_naive, N);
    generate_incremental(tm, seq_incr, N);
    print_sequence("Thue-Morse (incr)", seq_incr, N);
    printf("  -> coincidence : %s\n\n",
           sequences_equal(seq_naive, seq_incr, N) ? "OK" : "ECHEC");
    dfao_destroy(tm);

    dfao_t *rs = build_rudin_shapiro();
    generate_naive(rs, seq_naive, N);
    print_sequence("Rudin-Shapiro (naive)", seq_naive, N);
    generate_incremental(rs, seq_incr, N);
    print_sequence("Rudin-Shapiro (incr)", seq_incr, N);
    printf("  -> coincidence : %s\n",
           sequences_equal(seq_naive, seq_incr, N) ? "OK" : "ECHEC");
    dfao_destroy(rs);

    return 0;
}
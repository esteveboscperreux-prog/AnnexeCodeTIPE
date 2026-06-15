/* detector.c — Détecteur par corrélation glissante. */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>
#include <time.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* calcule la corrélation entre le signal et le préambule pour chaque indice de décalage possible et le stocke dans le tableau correlation*/
void slide_correlate(const double *signal, int signal_length,
                     const int8_t *preamble, int N,
                     double *correlation) {
    int num_shifts = signal_length - N + 1;

    for (int k = 0; k < num_shifts; k++) {
        double sum = 0.0;
        for (int i = 0; i < N; i++) {
            sum = sum + signal[k + i] * (double)preamble[i];
        }
        correlation[k] = sum;
    }
}

/* calcule l'indice qui maximise la corrélation dans le tableau correlation*/
int find_peak_position(const double *correlation, int length) {
    if (length <= 0) {
        return -1;
    }

    int peak_index = 0;
    double peak_value = correlation[0];

    for (int k = 1; k < length; k++) {
        if (correlation[k] > peak_value) {
            peak_value = correlation[k];
            peak_index = k;
        }
    }

    return peak_index;
}

/* Gaussienne minimale juste pour le test de ce module. */
double quick_gaussian(void) {
    double u1 = ((double)rand() + 1.0) / ((double)RAND_MAX + 1.0);
    double u2 = ((double)rand() + 1.0) / ((double)RAND_MAX + 1.0);
    return sqrt(-2.0 * log(u1)) * cos(2.0 * M_PI * u2);
}

int main(void) {
    srand((unsigned int)time(NULL));
    const int N = 16;
    int8_t preamble[16] = {
        -1, +1, +1, -1, +1, -1, -1, +1,
        +1, -1, -1, +1, -1, +1, +1, -1
    };
    const int L = 64;
    const int true_position = 20;
    double signal[64];
    int num_shifts = L - N + 1;
    double *correlation = malloc(num_shifts * sizeof(double));
    /* Test 1 : sans bruit. */
    printf("=== Test 1 : sans bruit ===\n");
    for (int i = 0; i < L; i++) signal[i] = 0.0;
    for (int i = 0; i < N; i++) signal[true_position + i] = (double)preamble[i];
    slide_correlate(signal, L, preamble, N, correlation);
    int detected = find_peak_position(correlation, num_shifts);
    printf("  Vraie : %d, detectee : %d, pic : %.2f, %s\n\n",
           true_position, detected, correlation[detected],
           detected == true_position ? "OK" : "ECHEC");
    /* Test 2 : bruit modere. */
    printf("=== Test 2 : bruit sigma = 0.5 ===\n");
    double sigma = 0.5;
    for (int i = 0; i < L; i++) signal[i] = sigma * quick_gaussian();
    for (int i = 0; i < N; i++) {
        signal[true_position + i] = (double)preamble[i] + sigma * quick_gaussian();
    }
    slide_correlate(signal, L, preamble, N, correlation);
    detected = find_peak_position(correlation, num_shifts);
    printf("  Vraie : %d, detectee : %d, pic : %.2f, %s\n\n",
           true_position, detected, correlation[detected],
           detected == true_position ? "OK" : "ECHEC");
    /* Test 3 : bruit fort. */
    printf("=== Test 3 : bruit sigma = 1.5 ===\n");
    sigma = 1.5;
    for (int i = 0; i < L; i++) signal[i] = sigma * quick_gaussian();
    for (int i = 0; i < N; i++) {
        signal[true_position + i] = (double)preamble[i] + sigma * quick_gaussian();
    }
    slide_correlate(signal, L, preamble, N, correlation);
    detected = find_peak_position(correlation, num_shifts);
    printf("  Vraie : %d, detectee : %d, pic : %.2f, %s\n",
           true_position, detected, correlation[detected],
           detected == true_position ? "OK" : "ECHEC");
    free(correlation);
    return 0;
}
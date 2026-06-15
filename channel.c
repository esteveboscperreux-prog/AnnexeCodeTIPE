/* channel.c — Canal AWGN pour la simulation de transmission. */

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>

/* calcule l'écart type à partir d'un signal to noise ratio en décibels */
double awgn_sigma_from_snr_db(double snr_db) {
    return pow(10.0, -snr_db / 20.0);
}

/* Box-Muller avec mémorisation de la valeur "spare". */
double gaussian_sample(void) {
    static int spare_available = 0;
    static double spare_value = 0.0;
    if (spare_available == 1) {
        spare_available = 0;
        return spare_value;
    }
    double u1 = ((double)rand() + 1.0) / ((double)RAND_MAX + 1.0);
    double u2 = ((double)rand() + 1.0) / ((double)RAND_MAX + 1.0);
    double r = sqrt(-2.0 * log(u1));
    double theta = 2.0 * M_PI * u2;
    double z1 = r * cos(theta);
    double z2 = r * sin(theta);
    spare_value = z2;
    spare_available = 1;
    return z1;
}

/* Ajoute un bruit blanc additif d'écart type sigma au signal "signal" */
void add_awgn_noise(double *signal, int length, double sigma) {
    for (int i = 0; i < length; i++) {
        double noise = sigma * gaussian_sample();
        signal[i] = signal[i] + noise;
    }
}

int main(void) {
    srand((unsigned int)time(NULL));
    printf("=== Test 1 : conversion SNR -> sigma ===\n");
    double snr_values[] = {-10.0, -5.0, 0.0, 5.0, 10.0};
    for (int i = 0; i < 5; i++) {
        double sigma = awgn_sigma_from_snr_db(snr_values[i]);
        printf("  SNR = %+5.1f dB  ->  sigma = %.4f\n",
               snr_values[i], sigma);
    }
    printf("\n");
    printf("=== Test 2 : moyenne et variance empiriques ===\n");
    const int M = 100000;
    double sum = 0.0;
    double sum_sq = 0.0;
    for (int i = 0; i < M; i++) {
        double z = gaussian_sample();
        sum = sum + z;
        sum_sq = sum_sq + z * z;
    }
    double mean = sum / M;
    double variance = sum_sq / M - mean * mean;
    printf("  Sur %d echantillons N(0,1) :\n", M);
    printf("    Moyenne  = %+.4f  (attendu : ~0)\n", mean);
    printf("    Variance = %.4f   (attendu : ~1)\n", variance);
    printf("\n");
    printf("=== Test 3 : bruit ajoute a un signal constant ===\n");
    const int N = 10000;
    double *signal = malloc(N * sizeof(double));
    if (signal == NULL) {
        fprintf(stderr, "Echec malloc\n");
        return EXIT_FAILURE;
    }
    for (int i = 0; i < N; i++) {
        signal[i] = 1.0;
    }
    double sigma_test = 0.5;
    add_awgn_noise(signal, N, sigma_test);
    double s_mean = 0.0;
    double s_sq = 0.0;
    for (int i = 0; i < N; i++) {
        s_mean = s_mean + signal[i];
        s_sq = s_sq + signal[i] * signal[i];
    }
    s_mean = s_mean / N;
    double s_var = s_sq / N - s_mean * s_mean;
    printf("  Signal +1, sigma = %.2f sur %d points :\n",
           sigma_test, N);
    printf("    Moyenne  = %.4f  (attendu : ~1)\n", s_mean);
    printf("    Variance = %.4f  (attendu : ~%.4f)\n",
           s_var, sigma_test * sigma_test);
    free(signal);
    return 0;
}
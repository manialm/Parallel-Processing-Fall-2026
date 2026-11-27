#include "log.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static inline uint64_t diff_ns(struct timespec start, struct timespec end) {
    return (uint64_t)(end.tv_sec - start.tv_sec) * 1000000000ULL +
           (uint64_t)(end.tv_nsec - start.tv_nsec);
}

// Volatile sink prevents the compiler from dead-code eliminating timed loops
static volatile uint64_t bench_sink = 0;

static double measure_shared_ns(int C, uint64_t iters) {
    shared_t S = {0};
    struct timespec t0, t1;

    clock_gettime(CLOCK_MONOTONIC, &t0);
    for (uint64_t i = 0; i < iters; i++) {
        // Use a cheap varying input so the compiler cannot hoist computations
        shared_work(&S, i * 0x9E3779B97F4A7C15ULL, C);
    }
    clock_gettime(CLOCK_MONOTONIC, &t1);

    bench_sink ^= S.total ^ S.max_score ^ S.hist[iters & (NBUCKETS - 1)];
    return (double)diff_ns(t0, t1) / (double)iters;
}

static double measure_private_ns(int W, uint64_t iters) {
    uint64_t acc = 0;
    struct timespec t0, t1;

    clock_gettime(CLOCK_MONOTONIC, &t0);
    for (uint64_t i = 0; i < iters; i++) {
        acc ^= private_work(i, W);
    }
    clock_gettime(CLOCK_MONOTONIC, &t1);

    bench_sink ^= acc;
    return (double)diff_ns(t0, t1) / (double)iters;
}

void run_calibration(int C) {
    const uint64_t CAL_ITERS = 2000000ULL;
    const double targets[] = {0.5, 0.1};
    const int num_targets = 2;

    // Warm-up CPU frequency / caches
    (void)measure_shared_ns(C, 100000ULL);
    (void)measure_private_ns(1, 100000ULL);

    // Step 1 & 2: Measure baseline t_C and a (W = 1)
    double t_C = measure_shared_ns(C, CAL_ITERS);
    double a   = measure_private_ns(1, CAL_ITERS);

    printf("Baseline single-iteration costs (C = %d):\n", C);
    printf("  t_C (shared_work(C))     = %.2f ns\n", t_C);
    printf("  a   (private_work(i, 1)) = %.2f ns\n\n", a);

    printf("%-10s %-8s %-8s %-12s %-12s %-12s %-12s %-16s\n",
           "F_target", "W", "C", "a (ns)", "t_W (ns)", "t_C (ns)", "F_measured", "Min_TOTAL_ITERS");
    printf("-------------------------------------------------------------------------------------------------\n");

    for (int idx = 0; idx < num_targets; idx++) {
        double F_target = targets[idx];

        // Step 3: Initial estimate W = T_C * (1 - F) / (F * a)
        int W = (int)llround((t_C * (1.0 - F_target)) / (F_target * a));
        if (W < 1) W = 1;

        double t_W = 0.0, t_C_ver = 0.0, F_meas = 0.0;

        // Step 4: Verify at exact (W, C) and adjust W if |F_meas - F_target| > 0.01
        for (int attempt = 0; attempt < 10; attempt++) {
            // Scale down iteration count slightly if W is large so calibration stays fast
            uint64_t ver_iters = (W > 50) ? (CAL_ITERS / 4) : CAL_ITERS;
            t_W     = measure_private_ns(W, ver_iters);
            t_C_ver = measure_shared_ns(C, ver_iters);
            F_meas  = t_C_ver / (t_W + t_C_ver);

            if (fabs(F_meas - F_target) <= 0.01) {
                break;
            }

            // Proportional adjustment based on measured private cost per W
            double desired_t_W = t_C_ver * (1.0 - F_target) / F_target;
            W = (int)llround((double)W * (desired_t_W / t_W));
            if (W < 1) W = 1;
        }

        // Calculate minimum TOTAL_ITERS so serial run takes >= 2.2 seconds (safe margin over 2.0s)
        double iter_ns = t_W + t_C_ver;
        uint64_t min_iters = (uint64_t)ceil(2.2e9 / iter_ns);
        // Round up to a clean multiple of 100,000
        min_iters = ((min_iters + 99999ULL) / 100000ULL) * 100000ULL;

        printf("%-10.2f %-8d %-8d %-12.2f %-12.2f %-12.2f %-12.4f %-16llu\n",
               F_target, W, C, a, t_W, t_C_ver, F_meas, (unsigned long long)min_iters);
    }
}

int main(void) {
    run_calibration(64);
    return 0;
}
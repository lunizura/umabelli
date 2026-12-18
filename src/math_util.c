#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif
#include "math_util.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static unsigned int g_rng_state = 0x5EED1234u;
static int g_mem_allocs = 0;
static int g_mem_frees = 0;

double uma_fabs(double x) {
    return (x < 0.0) ? -x : x;
}

double uma_clamp(double v, double lo, double hi) {
    if (v < lo) {
        return lo;
    }
    if (v > hi) {
        return hi;
    }
    return v;
}

double uma_sqrt(double x) {
    double g;
    int i;
    if (x != x || x <= 0.0) {
        return 0.0;
    }
    g = (x >= 1.0) ? x * 0.5 : 1.0;
    for (i = 0; i < 32; i++) {
        g = 0.5 * (g + x / g);
    }
    return g;
}

/* Range reduction into [sqrt(0.5), sqrt(2)] followed by an atanh series keeps ln accurate without -lm. */
double uma_ln(double x) {
    const double LN2 = 0.69314718055994530942;
    const double SQRT2 = 1.41421356237309504880;
    int k = 0;
    double y, y2, term, sum;
    int n;

    if (x != x || x <= 0.0) {
        return -1e30;
    }
    if (x - x != 0.0) {
        return 1e30;
    }
    while (x > SQRT2) {
        x *= 0.5;
        k++;
    }
    while (x < SQRT2 * 0.5) {
        x *= 2.0;
        k--;
    }

    y = (x - 1.0) / (x + 1.0);
    y2 = y * y;
    term = y;
    sum = 0.0;
    for (n = 1; n <= 23; n += 2) {
        sum += term / (double)n;
        term *= y2;
    }
    return 2.0 * sum + (double)k * LN2;
}

double uma_exp(double x) {
    const double LN2 = 0.69314718055994530942;
    int k;
    double r, term, sum, scale;
    int i;

    if (x != x) {
        return 0.0;
    }
    if (x > 700.0) {
        return 1e300;
    }
    if (x < -700.0) {
        return 0.0;
    }

    k = (int)(x / LN2 + (x >= 0.0 ? 0.5 : -0.5));
    r = x - (double)k * LN2;
    term = 1.0;
    sum = 1.0;
    for (i = 1; i <= 18; i++) {
        term *= r / (double)i;
        sum += term;
    }

    scale = 1.0;
    if (k > 0) {
        for (i = 0; i < k; i++) {
            scale *= 2.0;
        }
    } else if (k < 0) {
        for (i = 0; i < -k; i++) {
            scale *= 0.5;
        }
    }
    return sum * scale;
}

double uma_pow(double base, double exp_val) {
    if (base <= 0.0) {
        if (exp_val == 0.0) {
            return 1.0;
        }
        return 0.0;
    }
    return uma_exp(exp_val * uma_ln(base));
}

double uma_log10(double x) {
    const double INV_LN10 = 0.43429448190325182765;
    if (x != x || x <= 0.0) {
        return 0.0;
    }
    return uma_ln(x) * INV_LN10;
}

void uma_rng_seed(unsigned int seed) {
    g_rng_state = (seed == 0u) ? 0x5EED1234u : seed;
}

unsigned int uma_rand_u32(void) {
    unsigned int x = g_rng_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    g_rng_state = x;
    return x;
}

double uma_rand_double(void) {
    return (double)(uma_rand_u32() & 0x00FFFFFFu) / (double)0x01000000u;
}

double uma_rand_range(double lo, double hi) {
    return lo + (hi - lo) * uma_rand_double();
}

int uma_rand_int(int lo, int hi) {
    unsigned int span;
    if (hi <= lo) {
        return lo;
    }
    span = (unsigned int)(hi - lo + 1);
    return lo + (int)(uma_rand_u32() % span);
}

/* Yielding sleep on Windows avoids spinning a CPU core; clock() fallback keeps ISO C11 portability. */
void uma_sleep_ms(int ms) {
    if (ms <= 0) {
        return;
    }
#ifdef _WIN32
    Sleep((DWORD)ms);
#else
    {
        clock_t start = clock();
        double target = ((double)ms / 1000.0) * (double)CLOCKS_PER_SEC;
        while ((double)(clock() - start) < target) {
        }
    }
#endif
}

/* Allocation counter wrapper verifies balanced malloc/free pairs across modules. */
void *uma_malloc(size_t bytes) {
    void *p = malloc(bytes);
    if (p != NULL) {
        g_mem_allocs++;
    }
    return p;
}

void uma_free(void *ptr) {
    if (ptr != NULL) {
        g_mem_frees++;
        free(ptr);
    }
}

int uma_mem_live_count(void) {
    return g_mem_allocs - g_mem_frees;
}

int read_line(char *buf, int size) {
    int len;
    int ch;
    if (buf == NULL || size <= 1) {
        return 0;
    }
    if (fgets(buf, size, stdin) == NULL) {
        buf[0] = '\0';
        return 0;
    }
    len = (int)strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[len - 1] = '\0';
        len--;
        if (len > 0 && buf[len - 1] == '\r') {
            buf[len - 1] = '\0';
        }
    } else {
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
    }
    return 1;
}

int read_int_range(const char *prompt, int lo, int hi) {
    char buf[64];
    char *endp;
    long val;
    do {
        if (prompt != NULL) {
            printf("%s", prompt);
            fflush(stdout);
        }
        if (!read_line(buf, (int)sizeof(buf))) {
            return lo;
        }
        if (buf[0] == '\0') {
            printf("  [!] Empty input. Enter a number between %d and %d.\n", lo, hi);
            continue;
        }
        val = strtol(buf, &endp, 10);
        if (endp == buf) {
            printf("  [!] Invalid input. Enter an integer in [%d..%d].\n", lo, hi);
            continue;
        }
        while (*endp != '\0' && isspace((unsigned char)*endp)) {
            endp++;
        }
        if (*endp != '\0' || val < (long)lo || val > (long)hi) {
            printf("  [!] Invalid input. Enter an integer in [%d..%d].\n", lo, hi);
            continue;
        }
        return (int)val;
    } while (1);
}

void read_nonempty_string(const char *prompt, char *out, int size) {
    char buf[128];
    int i, j;
    if (out == NULL || size <= 1) {
        return;
    }
    do {
        if (prompt != NULL) {
            printf("%s", prompt);
            fflush(stdout);
        }
        if (!read_line(buf, (int)sizeof(buf))) {
            strncpy(out, "Default", (size_t)(size - 1));
            out[size - 1] = '\0';
            return;
        }
        i = 0;
        while (buf[i] != '\0' && isspace((unsigned char)buf[i])) {
            i++;
        }
        j = (int)strlen(buf) - 1;
        while (j >= i && isspace((unsigned char)buf[j])) {
            buf[j] = '\0';
            j--;
        }
        if (buf[i] == '\0') {
            printf("  [!] Input cannot be empty.\n");
            continue;
        }
        strncpy(out, buf + i, (size_t)(size - 1));
        out[size - 1] = '\0';
        return;
    } while (1);
}

int str_equals_ci(const char *a, const char *b) {
    int i = 0;
    if (a == NULL || b == NULL) {
        return 0;
    }
    while (a[i] != '\0' && b[i] != '\0') {
        if (tolower((unsigned char)a[i]) != tolower((unsigned char)b[i])) {
            return 0;
        }
        i++;
    }
    return a[i] == b[i];
}

int str_contains_ci(const char *haystack, const char *needle) {
    int hlen, nlen, i, j;
    if (haystack == NULL || needle == NULL) {
        return 0;
    }
    if (needle[0] == '\0') {
        return 1;
    }
    hlen = (int)strlen(haystack);
    nlen = (int)strlen(needle);
    if (nlen > hlen) {
        return 0;
    }
    for (i = 0; i <= hlen - nlen; i++) {
        int match = 1;
        for (j = 0; j < nlen; j++) {
            if (tolower((unsigned char)haystack[i + j]) != tolower((unsigned char)needle[j])) {
                match = 0;
                break;
            }
        }
        if (match) {
            return 1;
        }
    }
    return 0;
}

void press_enter_to_continue(void) {
    char tmp[16];
    printf("\n  Press [Enter] to continue...");
    fflush(stdout);
    read_line(tmp, (int)sizeof(tmp));
}

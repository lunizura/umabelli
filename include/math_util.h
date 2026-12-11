#ifndef UMABELLI_MATH_UTIL_H
#define UMABELLI_MATH_UTIL_H

#include <stddef.h>

double uma_fabs(double x);
double uma_clamp(double v, double lo, double hi);
double uma_sqrt(double x);
double uma_ln(double x);
double uma_exp(double x);
double uma_pow(double base, double exp_val);
double uma_log10(double x);

void uma_rng_seed(unsigned int seed);
unsigned int uma_rand_u32(void);
double uma_rand_double(void);
double uma_rand_range(double lo, double hi);
int uma_rand_int(int lo, int hi);

void uma_sleep_ms(int ms);

void *uma_malloc(size_t bytes);
void uma_free(void *ptr);
int uma_mem_live_count(void);

int read_line(char *buf, int size);
int read_int_range(const char *prompt, int lo, int hi);
void read_nonempty_string(const char *prompt, char *out, int size);
int str_equals_ci(const char *a, const char *b);
int str_contains_ci(const char *haystack, const char *needle);
void press_enter_to_continue(void);

#endif

#ifndef COMMON_H
#define COMMON_H

#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>

typedef struct {
    char *data;
    size_t len;
    size_t cap;
} JsonBuf;

void jb_init(JsonBuf *jb);
void jb_free(JsonBuf *jb);
void jb_append(JsonBuf *jb, const char *s);
void jb_append_char(JsonBuf *jb, char c);
void jb_appendf(JsonBuf *jb, const char *fmt, ...);
void jb_append_json_str(JsonBuf *jb, const char *s);
void jb_append_int_array(JsonBuf *jb, const int *arr, int n);

typedef struct {
    clock_t start_clk;
    long long start_ticks;
    long long freq_hz;
} DsaTimer;

void dsa_timer_start(DsaTimer *t);
double dsa_timer_elapsed_us(const DsaTimer *t, double *clock_ms_out);

const char *cli_get_arg(int argc, char **argv, const char *flag);
int cli_has_flag(int argc, char **argv, const char *flag);
char *read_stdin_all(void);

/* Simple key=value or line extraction helpers for structured payloads */
int parse_int_list(const char *str, int *out, int max_count);
int extract_kv_str(const char *payload, const char *key, char *out, size_t out_cap);
int extract_kv_int(const char *payload, const char *key, int default_val);
double extract_kv_double(const char *payload, const char *key, double default_val);

#endif /* COMMON_H */

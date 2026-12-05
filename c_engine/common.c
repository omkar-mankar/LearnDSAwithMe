#include "common.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

static void jb_ensure(JsonBuf *jb, size_t extra) {
    if (jb->len + extra + 1 <= jb->cap) return;
    size_t new_cap = jb->cap ? jb->cap : 4096;
    while (new_cap < jb->len + extra + 1) {
        new_cap *= 2;
    }
    char *next = (char *)realloc(jb->data, new_cap);
    if (!next) {
        fprintf(stderr, "Out of memory in JsonBuf\n");
        exit(1);
    }
    jb->data = next;
    jb->cap = new_cap;
}

void jb_init(JsonBuf *jb) {
    jb->cap = 8192;
    jb->len = 0;
    jb->data = (char *)malloc(jb->cap);
    if (!jb->data) {
        fprintf(stderr, "Out of memory initializing JsonBuf\n");
        exit(1);
    }
    jb->data[0] = '\0';
}

void jb_free(JsonBuf *jb) {
    free(jb->data);
    jb->data = NULL;
    jb->len = 0;
    jb->cap = 0;
}

void jb_append(JsonBuf *jb, const char *s) {
    if (!s) return;
    size_t slen = strlen(s);
    jb_ensure(jb, slen);
    memcpy(jb->data + jb->len, s, slen);
    jb->len += slen;
    jb->data[jb->len] = '\0';
}

void jb_append_char(JsonBuf *jb, char c) {
    jb_ensure(jb, 1);
    jb->data[jb->len++] = c;
    jb->data[jb->len] = '\0';
}

void jb_appendf(JsonBuf *jb, const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    va_list args_copy;
    va_copy(args_copy, args);
    int needed = vsnprintf(NULL, 0, fmt, args_copy);
    va_end(args_copy);
    if (needed < 0) {
        va_end(args);
        return;
    }
    jb_ensure(jb, (size_t)needed);
    vsnprintf(jb->data + jb->len, (size_t)needed + 1, fmt, args);
    jb->len += (size_t)needed;
    va_end(args);
}

void jb_append_json_str(JsonBuf *jb, const char *s) {
    jb_append_char(jb, '"');
    if (s) {
        for (const unsigned char *p = (const unsigned char *)s; *p; ++p) {
            switch (*p) {
                case '"':  jb_append(jb, "\\\""); break;
                case '\\': jb_append(jb, "\\\\"); break;
                case '\b': jb_append(jb, "\\b");  break;
                case '\f': jb_append(jb, "\\f");  break;
                case '\n': jb_append(jb, "\\n");  break;
                case '\r': jb_append(jb, "\\r");  break;
                case '\t': jb_append(jb, "\\t");  break;
                default:
                    if (*p < 0x20) {
                        jb_appendf(jb, "\\u%04x", (unsigned int)*p);
                    } else {
                        jb_append_char(jb, (char)*p);
                    }
                    break;
            }
        }
    }
    jb_append_char(jb, '"');
}

void jb_append_int_array(JsonBuf *jb, const int *arr, int n) {
    jb_append_char(jb, '[');
    for (int i = 0; i < n; ++i) {
        if (i > 0) jb_append_char(jb, ',');
        jb_appendf(jb, "%d", arr[i]);
    }
    jb_append_char(jb, ']');
}

void dsa_timer_start(DsaTimer *t) {
    t->start_clk = clock();
#ifdef _WIN32
    LARGE_INTEGER freq, cnt;
    if (QueryPerformanceFrequency(&freq) && QueryPerformanceCounter(&cnt)) {
        t->freq_hz = freq.QuadPart;
        t->start_ticks = cnt.QuadPart;
    } else {
        t->freq_hz = 0;
        t->start_ticks = 0;
    }
#else
    t->freq_hz = 0;
    t->start_ticks = 0;
#endif
}

double dsa_timer_elapsed_us(const DsaTimer *t, double *clock_ms_out) {
    clock_t end_clk = clock();
    double clk_ms = ((double)(end_clk - t->start_clk) * 1000.0) / (double)CLOCKS_PER_SEC;
    if (clock_ms_out) {
        *clock_ms_out = clk_ms;
    }
#ifdef _WIN32
    if (t->freq_hz > 0) {
        LARGE_INTEGER cnt;
        QueryPerformanceCounter(&cnt);
        double us = ((double)(cnt.QuadPart - t->start_ticks) * 1000000.0) / (double)t->freq_hz;
        return us < 0.0 ? 0.0 : us;
    }
#endif
    return clk_ms * 1000.0;
}

const char *cli_get_arg(int argc, char **argv, const char *flag) {
    for (int i = 1; i + 1 < argc; ++i) {
        if (strcmp(argv[i], flag) == 0) {
            return argv[i + 1];
        }
    }
    return NULL;
}

int cli_has_flag(int argc, char **argv, const char *flag) {
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], flag) == 0) {
            return 1;
        }
    }
    return 0;
}

char *read_stdin_all(void) {
    size_t cap = 4096;
    size_t len = 0;
    char *buf = (char *)malloc(cap);
    if (!buf) return NULL;
    size_t n;
    while ((n = fread(buf + len, 1, cap - len - 1, stdin)) > 0) {
        len += n;
        if (cap - len - 1 == 0) {
            cap *= 2;
            char *next = (char *)realloc(buf, cap);
            if (!next) {
                free(buf);
                return NULL;
            }
            buf = next;
        }
    }
    buf[len] = '\0';
    return buf;
}

int parse_int_list(const char *str, int *out, int max_count) {
    if (!str || !*str) return 0;
    int count = 0;
    const char *p = str;
    while (*p && count < max_count) {
        while (*p && !isdigit((unsigned char)*p) && *p != '-' && *p != '+') {
            ++p;
        }
        if (!*p) break;
        char *endp = NULL;
        long v = strtol(p, &endp, 10);
        if (endp == p) {
            ++p;
            continue;
        }
        out[count++] = (int)v;
        p = endp;
    }
    return count;
}

int extract_kv_str(const char *payload, const char *key, char *out, size_t out_cap) {
    if (!payload || !key || !out || out_cap == 0) return 0;
    size_t klen = strlen(key);
    const char *p = payload;
    while (*p) {
        const char *line_end = strchr(p, '\n');
        size_t line_len = line_end ? (size_t)(line_end - p) : strlen(p);
        while (line_len > 0 && (p[line_len - 1] == '\r' || p[line_len - 1] == ' ')) {
            --line_len;
        }
        if (line_len > klen + 1 && strncmp(p, key, klen) == 0 && p[klen] == '=') {
            size_t val_len = line_len - (klen + 1);
            if (val_len >= out_cap) val_len = out_cap - 1;
            memcpy(out, p + klen + 1, val_len);
            out[val_len] = '\0';
            return 1;
        }
        if (!line_end) break;
        p = line_end + 1;
    }
    return 0;
}

int extract_kv_int(const char *payload, const char *key, int default_val) {
    char buf[64];
    if (!extract_kv_str(payload, key, buf, sizeof(buf))) return default_val;
    return atoi(buf);
}

double extract_kv_double(const char *payload, const char *key, double default_val) {
    char buf[64];
    if (!extract_kv_str(payload, key, buf, sizeof(buf))) return default_val;
    return atof(buf);
}

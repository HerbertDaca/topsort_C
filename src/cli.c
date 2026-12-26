#include "topsort.h"
#include <ctype.h>
#include <errno.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void skip_space(const char **p) {
    while (isspace((unsigned char)**p)) ++*p;
}

static int parse_number(const char **p, size_t *out) {
    skip_space(p);
    if (!isdigit((unsigned char)**p)) return 0;
    errno = 0;
    char *end;
    uintmax_t value = strtoumax(*p, &end, 10);
    if (errno == ERANGE || value > SIZE_MAX) return 0;
    *out = (size_t)value;
    *p = end;
    return 1;
}

/* Lines contain two vertex IDs, or are blank / comments. */
static int load_edges(FILE *f, Graph *g) {
    char line[4096];
    size_t line_no = 0;
    for (;;) {
        int ch;
        size_t used = 0;
        while ((ch = fgetc(f)) != EOF && ch != '\n') {
            if (ch == 0 || used == sizeof(line) - 1) {
                fprintf(stderr, "Line %zu: NUL or line too long\n", line_no + 1);
                return 0;
            }
            line[used++] = (char)ch;
        }
        if (ch == EOF && used == 0) break;
        line[used] = '\0';
        ++line_no;
        const char *p = line;
        skip_space(&p);
        if (!*p || *p == '#') continue;
        size_t from, to;
        if (!parse_number(&p, &from) || !isspace((unsigned char)*p)
            || !parse_number(&p, &to)) {
            fprintf(stderr, "Line %zu: expected two nonnegative vertex IDs\n", line_no);
            return 0;
        }
        skip_space(&p);
        if (*p && *p != '#') {
            fprintf(stderr, "Line %zu: unexpected trailing data\n", line_no);
            return 0;
        }
        TopSortStatus status = graph_add_edge(g, from, to);
        if (status != TOPSORT_OK) {
            fprintf(stderr, "Line %zu: %s\n", line_no,
                    status == TOPSORT_INVALID ? "vertex out of range" : "allocation failed");
            return 0;
        }
    }
    if (ferror(f)) { perror("read"); return 0; }
    return 1;
}

int main(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s VERTEX_COUNT EDGE_FILE\n", argv[0]);
        return 2;
    }
    const char *p = argv[1];
    size_t vertices;
    if (!parse_number(&p, &vertices) || *p) {
        fprintf(stderr, "Invalid vertex count\n");
        return 2;
    }
    FILE *f = fopen(argv[2], "r");
    if (!f) { perror(argv[2]); return 2; }
    Graph *g = graph_create(vertices);
    if (!g) { fclose(f); fprintf(stderr, "Allocation failed\n"); return 2; }
    int ok = load_edges(f, g);
    fclose(f);
    if (!ok) { graph_destroy(g); return 2; }

    size_t *order = NULL, length = 0;
    TopSortStatus status = graph_toposort(g, &order, &length, NULL);
    graph_destroy(g);
    if (status == TOPSORT_CYCLE) {
        fprintf(stderr, "Graph contains a directed cycle; no topological order exists.\n");
        return 1;
    }
    if (status != TOPSORT_OK) {
        fprintf(stderr, "Sort failed\n");
        return 2;
    }
    for (size_t i = 0; i < length; ++i) printf("%s%zu", i ? " " : "", order[i]);
    putchar('\n');
    free(order);
    return 0;
}

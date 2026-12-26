#include "topsort.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define NONE SIZE_MAX

/* Adjacency lists: links are array indices, not raw pointers, so realloc is safe. */
struct Edge { size_t to, next; };
struct Graph {
    size_t n, m, capacity;
    size_t *head, *indegree;
    struct Edge *edges;
};

static int fits(size_t count, size_t size) {
    return count <= SIZE_MAX / size;
}

Graph *graph_create(size_t n) {
    if (!fits(n, sizeof(size_t))) return NULL;
    Graph *g = calloc(1, sizeof(*g));
    if (!g) return NULL;
    g->n = n;
    if (n) {
        g->head = malloc(n * sizeof(*g->head));
        g->indegree = calloc(n, sizeof(*g->indegree));
        if (!g->head || !g->indegree) {
            graph_destroy(g);
            return NULL;
        }
        for (size_t i = 0; i < n; ++i) g->head[i] = NONE;
    }
    return g;
}

void graph_destroy(Graph *g) {
    if (!g) return;
    free(g->head);
    free(g->indegree);
    free(g->edges);
    free(g);
}

size_t graph_vertex_count(const Graph *g) { return g ? g->n : 0; }
size_t graph_edge_count(const Graph *g) { return g ? g->m : 0; }

TopSortStatus graph_add_edge(Graph *g, size_t from, size_t to) {
    if (!g || from >= g->n || to >= g->n) return TOPSORT_INVALID;
    if (g->m == g->capacity) {
        const size_t max = SIZE_MAX / sizeof(*g->edges);
        if (g->capacity == max) return TOPSORT_NOMEM;
        size_t cap = g->capacity ? (g->capacity > max / 2 ? max : g->capacity * 2) : 16;
        if (cap > max) cap = max;
        struct Edge *new_edges = realloc(g->edges, cap * sizeof(*g->edges));
        if (!new_edges) return TOPSORT_NOMEM;
        g->edges = new_edges;
        g->capacity = cap;
    }
    g->edges[g->m] = (struct Edge){to, g->head[from]};
    g->head[from] = g->m++;
    ++g->indegree[to];
    return TOPSORT_OK;
}

TopSortStatus graph_toposort(const Graph *g, size_t **order, size_t *length,
                             TopSortStats *stats) {
    if (stats) *stats = (TopSortStats){0, 0};
    if (order) *order = NULL;
    if (length) *length = 0;
    if (!g || !order || !length) return TOPSORT_INVALID;
    if (!g->n) return TOPSORT_OK;

    size_t *degree = malloc(g->n * sizeof(*degree));
    size_t *queue = malloc(g->n * sizeof(*queue));
    if (!degree || !queue) {
        free(degree);
        free(queue);
        return TOPSORT_NOMEM;
    }
    memcpy(degree, g->indegree, g->n * sizeof(*degree));

    /* FIFO array: each vertex is enqueued at most once.
       The queue itself becomes the result, in processing order. */
    size_t front = 0, back = 0;
    for (size_t v = 0; v < g->n; ++v)
        if (!degree[v]) queue[back++] = v;

    while (front < back) {
        const size_t v = queue[front++];
        if (stats) ++stats->vertices_processed;
        for (size_t e = g->head[v]; e != NONE; e = g->edges[e].next) {
            const size_t u = g->edges[e].to;
            if (stats) ++stats->edges_visited;
            if (--degree[u] == 0) queue[back++] = u;
        }
    }
    free(degree);
    if (front != g->n) {
        free(queue);
        return TOPSORT_CYCLE;
    }
    *order = queue;
    *length = front;
    return TOPSORT_OK;
}

int graph_order_valid(const Graph *g, const size_t *order, size_t length) {
    if (!g || length != g->n || (length && !order)) return 0;
    if (!length) return 1;
    size_t *pos = malloc(length * sizeof(*pos));
    if (!pos) return -1;
    for (size_t i = 0; i < length; ++i) pos[i] = NONE;
    for (size_t i = 0; i < length; ++i) {
        const size_t v = order[i];
        if (v >= length || pos[v] != NONE) { free(pos); return 0; }
        pos[v] = i;
    }
    for (size_t v = 0; v < length; ++v)
        for (size_t e = g->head[v]; e != NONE; e = g->edges[e].next)
            if (pos[v] >= pos[g->edges[e].to]) { free(pos); return 0; }
    free(pos);
    return 1;
}

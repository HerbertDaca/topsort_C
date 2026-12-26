#ifndef TOPSORT_H
#define TOPSORT_H
#include <stddef.h>

typedef struct Graph Graph;
typedef enum { TOPSORT_OK, TOPSORT_CYCLE, TOPSORT_INVALID, TOPSORT_NOMEM } TopSortStatus;

typedef struct {
    size_t vertices_processed;
    size_t edges_visited;
} TopSortStats;

/* Vertices are integers 0..n-1. Empty graphs and parallel edges are allowed. */
Graph *graph_create(size_t n);
void graph_destroy(Graph *graph);
TopSortStatus graph_add_edge(Graph *graph, size_t from, size_t to);
size_t graph_vertex_count(const Graph *graph);
size_t graph_edge_count(const Graph *graph);

/* Caller owns *order on success and must free it. Empty success returns NULL.
   On cycle/failure *order is NULL and *length is 0. Graph remains unchanged.
   Optional stats count processed vertices and adjacency entries visited. */
TopSortStatus graph_toposort(const Graph *graph, size_t **order, size_t *length,
                             TopSortStats *stats);
/* Checks that order is a full permutation respecting every edge.
   Returns 1 for valid, 0 for invalid, -1 if allocation fails. */
int graph_order_valid(const Graph *graph, const size_t *order, size_t length);
#endif

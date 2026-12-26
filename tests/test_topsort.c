#include "topsort.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static unsigned passed;
#define TEST(name) do { name(); ++passed; puts("PASS: " #name); } while (0)
static Graph *new_graph(size_t n) {
    Graph *g = graph_create(n); assert(g); return g;
}
static void edge(Graph *g, size_t u, size_t v) {
    assert(graph_add_edge(g, u, v) == TOPSORT_OK);
}
static size_t *sort_ok(Graph *g) {
    size_t *order = NULL, len = 0;
    TopSortStats s;
    assert(graph_toposort(g, &order, &len, &s) == TOPSORT_OK);
    assert(len == graph_vertex_count(g));
    assert(graph_order_valid(g, order, len) == 1);
    assert(s.vertices_processed == len);
    assert(s.edges_visited == graph_edge_count(g));
    return order;
}
static void cycle(Graph *g) {
    size_t *order = NULL, len = 0;
    TopSortStats s;
    assert(graph_toposort(g, &order, &len, &s) == TOPSORT_CYCLE);
    assert(!order && len == 0);
    assert(s.vertices_processed < graph_vertex_count(g));
}

static void empty(void) {
    Graph *g = new_graph(0); assert(sort_ok(g) == NULL); graph_destroy(g);
}
static void isolates(void) {
    Graph *g = new_graph(10); size_t *o = sort_ok(g);
    for (size_t i = 0; i < 10; ++i) assert(o[i] == i);
    free(o); graph_destroy(g);
}
static void chain(void) {
    Graph *g = new_graph(4);
    edge(g, 3, 0); edge(g, 0, 2); edge(g, 2, 1);
    size_t *o = sort_ok(g);
    assert(o[0]==3 && o[1]==0 && o[2]==2 && o[3]==1);
    free(o); graph_destroy(g);
}
static void diamond(void) {
    Graph *g = new_graph(4);
    edge(g, 0, 1); edge(g, 0, 2); edge(g, 1, 3); edge(g, 2, 3);
    size_t *o = sort_ok(g); assert(o[0]==0 && o[3]==3);
    free(o); graph_destroy(g);
}
static void disconnected(void) {
    Graph *g = new_graph(8);
    edge(g, 0, 1); edge(g, 5, 6); edge(g, 6, 3);
    free(sort_ok(g)); graph_destroy(g);
}
static void duplicate_edges(void) {
    Graph *g = new_graph(3);
    edge(g, 0, 1); edge(g, 0, 1); edge(g, 1, 2);
    size_t *o = sort_ok(g); assert(o[0]==0 && o[1]==1 && o[2]==2);
    free(o); graph_destroy(g);
}
static void self_loop(void) {
    Graph *g = new_graph(1); edge(g, 0, 0); cycle(g); graph_destroy(g);
}
static void directed_cycle(void) {
    Graph *g = new_graph(3); edge(g, 0, 1); edge(g, 1, 2); edge(g, 2, 0);
    cycle(g); graph_destroy(g);
}
static void disconnected_cycle(void) {
    Graph *g = new_graph(5); edge(g, 0, 1); edge(g, 3, 4); edge(g, 4, 3);
    cycle(g); graph_destroy(g);
}
static void repeat_nonmutating(void) {
    Graph *g = new_graph(5); edge(g, 2, 0); edge(g, 4, 2); edge(g, 1, 0);
    size_t *a = sort_ok(g), *b = sort_ok(g);
    for (size_t i=0;i<5;++i) assert(a[i]==b[i]);
    assert(graph_edge_count(g)==3); free(a); free(b); graph_destroy(g);
}
static void invalid_endpoints(void) {
    Graph *g = new_graph(2);
    assert(graph_add_edge(g, 2, 0)==TOPSORT_INVALID);
    assert(graph_add_edge(g, 0, SIZE_MAX)==TOPSORT_INVALID);
    assert(graph_edge_count(g)==0);
    free(sort_ok(g)); graph_destroy(g);
}
static void invalid_order(void) {
    Graph *g = new_graph(3); edge(g, 0, 1);
    const size_t duplicate[]={0,0,2}, reversed[]={1,0,2}, bad[]={0,1,3}, good[]={2,0,1};
    assert(!graph_order_valid(g, duplicate, 3)); assert(!graph_order_valid(g, reversed, 3));
    assert(!graph_order_valid(g, bad, 3)); assert(!graph_order_valid(g, good, 2));
    assert(!graph_order_valid(g, NULL, 3)); assert(graph_order_valid(g, good, 3)==1);
    graph_destroy(g);
}
static void invalid_api(void) {
    size_t *o=NULL, len=23;
    assert(graph_toposort(NULL, &o, &len, NULL)==TOPSORT_INVALID && len==0 && !o);
    Graph *g=new_graph(2);
    assert(graph_toposort(g, NULL, &len, NULL)==TOPSORT_INVALID);
    assert(graph_toposort(g, &o, NULL, NULL)==TOPSORT_INVALID);
    assert(graph_add_edge(NULL,0,1)==TOPSORT_INVALID);
    graph_destroy(g); graph_destroy(NULL);
}
static void allocation_overflow(void) {
    assert(graph_create(SIZE_MAX)==NULL);
}
static void growth(void) {
    Graph *g=new_graph(5000);
    for (size_t i=0;i<4999;++i) edge(g,i,i+1);
    for (size_t i=0;i<4993;++i) edge(g,i,i+7);
    size_t *o=sort_ok(g);
    for (size_t i=0;i<5000;++i) assert(o[i]==i);
    free(o);graph_destroy(g);
}
static uint32_t rng=UINT32_C(2026);
static uint32_t next_random(void) { rng=1664525u*rng+1013904223u; return rng; }
static void randomized_dags(void) {
    for (size_t run=0;run<100;++run) {
        size_t n=2+next_random()%49;
        size_t perm[50], positions[50], from[150], to[150];
        for (size_t i=0;i<n;++i) perm[i]=i;
        for (size_t i=n-1;i>0;--i) {
            size_t j=next_random()%(i+1),tmp=perm[i];perm[i]=perm[j];perm[j]=tmp;
        }
        Graph *g=new_graph(n);
        for (size_t i=0;i<150;++i) {
            size_t a=next_random()%(n-1), b=a+1+next_random()%(n-a-1);
            from[i]=perm[a]; to[i]=perm[b]; edge(g,from[i],to[i]);
        }
        size_t *o=sort_ok(g);
        for (size_t i=0;i<n;++i) positions[o[i]]=i;
        for (size_t i=0;i<150;++i) assert(positions[from[i]]<positions[to[i]]);
        free(o);graph_destroy(g);
    }
}
int main(void) {
    TEST(empty);TEST(isolates);TEST(chain);TEST(diamond);TEST(disconnected);
    TEST(duplicate_edges);TEST(self_loop);TEST(directed_cycle);TEST(disconnected_cycle);
    TEST(repeat_nonmutating);TEST(invalid_endpoints);TEST(invalid_order);
    TEST(invalid_api);TEST(allocation_overflow);TEST(growth);TEST(randomized_dags);
    printf("%u C regression tests passed (including 100 generated DAGs).\n",passed);
    return 0;
}

/* GNU linker allocation interposition checks failure paths and live allocations
   in the graph implementation. This complements, not replaces, LeakSanitizer. */
#include "topsort.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

void *__real_malloc(size_t);
void *__real_calloc(size_t,size_t);
void *__real_realloc(void *,size_t);
void __real_free(void *);

static size_t live, calls, fail_at;
static int should_fail(void) { return ++calls == fail_at; }
void *__wrap_malloc(size_t n) {
    if (should_fail()) return NULL;
    void *p=__real_malloc(n); if (p) ++live; return p;
}
void *__wrap_calloc(size_t a,size_t b) {
    if (should_fail()) return NULL;
    void *p=__real_calloc(a,b); if(p) ++live; return p;
}
void *__wrap_realloc(void *old,size_t n) {
    if (should_fail()) return NULL;
    int was_null=old==NULL;
    void *p=__real_realloc(old,n);
    if(p && was_null) ++live;
    return p;
}
void __wrap_free(void *p) {
    if(p) { assert(live>0); --live; }
    __real_free(p);
}
static void reset(size_t fail) { assert(live==0); calls=0;fail_at=fail; }
static Graph *example(void) {
    Graph *g=graph_create(20);
    assert(g);
    for(size_t i=0;i<16;++i) assert(graph_add_edge(g,i,i+1)==TOPSORT_OK);
    return g;
}
int main(void) {
    /* Fail each of graph_create's three allocation calls. */
    for(size_t i=1;i<=3;++i) {
        reset(i);assert(!graph_create(10));assert(live==0);
    }
    puts("PASS: creation failure cleanup (3 allocation sites)");
    reset(0);
    Graph *g=graph_create(3);assert(g);
    const size_t initial=live;
    fail_at=calls+1;
    assert(graph_add_edge(g,0,1)==TOPSORT_NOMEM);
    assert(graph_edge_count(g)==0 && live==initial);
    graph_destroy(g);assert(live==0);
    puts("PASS: first edge allocation failure");
    reset(0);
    g=example();
    fail_at=calls+1;
    assert(graph_add_edge(g,16,17)==TOPSORT_NOMEM);
    assert(graph_edge_count(g)==16);
    fail_at=0;
    assert(graph_add_edge(g,16,17)==TOPSORT_OK);
    size_t *o=NULL,len=0;
    assert(graph_toposort(g,&o,&len,NULL)==TOPSORT_OK);
    assert(graph_order_valid(g,o,len)==1);
    free(o);graph_destroy(g);assert(live==0);
    puts("PASS: realloc failure preserves graph");
    for(size_t i=1;i<=2;++i) {
        reset(0);g=example();const size_t before=live;
        fail_at=calls+i;o=NULL;len=0;
        assert(graph_toposort(g,&o,&len,NULL)==TOPSORT_NOMEM);
        assert(!o && len==0 && live==before);
        graph_destroy(g);assert(live==0);
    }
    puts("PASS: sort failure cleanup (2 allocation sites)");
    reset(0);g=example();o=NULL;len=0;
    assert(graph_toposort(g,&o,&len,NULL)==TOPSORT_OK);
    fail_at=calls+1;
    assert(graph_order_valid(g,o,len)==-1);
    free(o);graph_destroy(g);assert(live==0);
    puts("PASS: verifier allocation failure");
    puts("5 allocation-focused regression tests passed (8 failure injections).");
    return 0;
}

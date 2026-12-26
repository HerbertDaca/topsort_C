#define _POSIX_C_SOURCE 200809L
#include "topsort.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static double now_ns(void) {
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC, &t)) { perror("clock_gettime"); exit(2); }
    return (double)t.tv_sec*1e9 + (double)t.tv_nsec;
}
static void add(Graph *g, size_t u, size_t v) {
    if (graph_add_edge(g,u,v)!=TOPSORT_OK) { fprintf(stderr,"edge failed\n"); exit(2); }
}
static Graph *make_dag(size_t n, int fanout) {
    Graph *g=graph_create(n);
    if (!g) { fprintf(stderr,"allocation failed\n"); exit(2); }
    for (size_t i=0;i<n;++i) {
        if (i+1<n) add(g,i,i+1);
        if (fanout && i+2<n) add(g,i,i+2);
        if (fanout && i+7<n) add(g,i,i+7);
    }
    return g;
}
static void run(const char *family, size_t n, int fanout) {
    Graph *g=make_dag(n,fanout);
    const size_t edges=graph_edge_count(g);
    /* One warm-up followed by nine measurements. Build, validation and
       free(order) are outside timing; work buffer allocation is inside. */
    for (size_t trial=0;trial<=9;++trial) {
        TopSortStats stats;
        size_t *order=NULL,len=0;
        double t0=now_ns();
        TopSortStatus status=graph_toposort(g,&order,&len,&stats);
        double t1=now_ns();
        if (status!=TOPSORT_OK || graph_order_valid(g,order,len)!=1 ||
            stats.vertices_processed!=n || stats.edges_visited!=edges) {
            fprintf(stderr,"benchmark validation failed\n");exit(2);
        }
        if (trial) printf("%s,%zu,%zu,%zu,%.0f,%zu,%zu\n",family,n,edges,trial,t1-t0,
                          stats.vertices_processed,stats.edges_visited);
        free(order);
    }
    graph_destroy(g);
}
int main(void) {
    const size_t sizes[]={1000,10000,50000,100000,250000,500000,1000000};
    puts("family,vertices,edges,trial,elapsed_ns,vertices_processed,edges_visited");
    for(size_t i=0;i<sizeof(sizes)/sizeof(sizes[0]);++i) {
        run("chain",sizes[i],0);
        run("fanout",sizes[i],1);
    }
    return 0;
}

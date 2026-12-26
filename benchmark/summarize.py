"""Compute median, min/max and actual operation counts from raw measurements."""
import csv
import pathlib
import statistics
from collections import defaultdict

root=pathlib.Path("results")
groups=defaultdict(list)
with (root/"benchmark_runs.csv").open() as f:
    for row in csv.DictReader(f):
        groups[row["family"],int(row["vertices"]),int(row["edges"])].append(row)
with (root/"benchmark_summary.csv").open("w",newline="") as f:
    fields=["family","vertices","edges","runs","median_ms","min_ms","max_ms","vertices_processed","edges_visited","ns_per_vertex_plus_edge"]
    w=csv.DictWriter(f,fieldnames=fields);w.writeheader()
    for (family,v,e), rows in sorted(groups.items()):
        assert len(rows)==9 and all(int(r["vertices_processed"])==v and int(r["edges_visited"])==e for r in rows)
        ns=[int(r["elapsed_ns"]) for r in rows]
        m=statistics.median(ns)
        w.writerow(dict(family=family,vertices=v,edges=e,runs=len(ns),median_ms=m/1e6,
                        min_ms=min(ns)/1e6,max_ms=max(ns)/1e6,vertices_processed=v,edges_visited=e,
                        ns_per_vertex_plus_edge=m/(v+e)))

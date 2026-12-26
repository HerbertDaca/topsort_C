import csv
import pathlib
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.ticker import FuncFormatter

with pathlib.Path("results/benchmark_summary.csv").open() as f:
    rows=list(csv.DictReader(f))
fig,ax=plt.subplots(1,2,figsize=(12,5.9),dpi=170)
fig.patch.set_facecolor("#f8fafc")
colors={"chain":"#496b9a","fanout":"#0b837a"}
for family,color in colors.items():
    data=sorted((r for r in rows if r["family"]==family),key=lambda r:int(r["vertices"]))
    x=[int(r["vertices"]) for r in data]
    y=[float(r["median_ms"]) for r in data]
    ax[0].plot(x,y,"o-",lw=2.3,color=color,label=family.title())
    ax[0].fill_between(x,[float(r["min_ms"]) for r in data],[float(r["max_ms"]) for r in data],color=color,alpha=.12)
    work=[int(r["vertices_processed"])+int(r["edges_visited"]) for r in data]
    ax[1].plot(x,work,"o-",lw=2.3,color=color,label=family.title())
for a in ax:
    a.set_xscale("log");a.set_yscale("log")
    a.grid(True,which="major",alpha=.22)
    a.spines[["top","right"]].set_visible(False)
    a.set_xlabel("Vertices (V, log scale)")
    a.xaxis.set_major_formatter(FuncFormatter(lambda x,_: f"{x/1e6:g}M" if x>=1e6 else f"{x/1e3:g}k" if x>=1e3 else f"{x:g}"))
ax[0].set_title("Measured sort time",loc="left",fontweight="bold")
ax[0].set_ylabel("Median milliseconds (log scale)")
ax[0].legend(frameon=False,loc="upper left")
ax[1].set_title("Instrumented work",loc="left",fontweight="bold")
ax[1].set_ylabel("Processed vertices + visited edges (log scale)")
ax[1].legend(frameon=False,loc="upper left")
fig.suptitle("Kahn's algorithm: scaling with graph size",x=.08,y=.96,ha="left",fontsize=19,fontweight="bold")
fig.text(.08,.89,"9 timed sorts per configuration • shaded range: min–max • generation and validation excluded",fontsize=10,color="#475569")
fig.tight_layout(rect=(.03,.04,.99,.86),w_pad=3)
fig.savefig("results/scalability.png",bbox_inches="tight")

import json, pathlib, platform, subprocess, os
cpu="unknown"
try:
    cpu=next(x.split(":",1)[1].strip() for x in pathlib.Path("/proc/cpuinfo").read_text().splitlines() if x.startswith("model name"))
except (OSError, StopIteration): pass
cc=os.environ.get("CC","cc")
manifest=dict(platform=platform.platform(),cpu=cpu,compiler=subprocess.check_output([cc,"--version"],text=True).splitlines()[0],
              flags=os.environ.get("CFLAGS","-std=c11 -O2 -Wall -Wextra -Wpedantic -Werror"),
              graph_families={"chain":"i -> i+1","fanout":"i -> i+1, i+2, i+7 when within range"},
              clock="CLOCK_MONOTONIC",warmups_per_configuration=1,measured_runs_per_configuration=9,
              measured="graph_toposort including scratch allocations and indegree copy, excluding graph generation, validation and output deallocation")
pathlib.Path("results/manifest.json").write_text(json.dumps(manifest,indent=2)+"\n")

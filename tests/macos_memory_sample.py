"""Development-only RSS/CPU snapshots; requires an isolated macOS desktop session.
Not a peak-allocation or energy benchmark. Overwrites the system clipboard.
"""
import json
import subprocess
import sys
import time

app, helper = sys.argv[1:]
process = subprocess.Popen([app])
samples = []

def sample(label):
    if process.poll() is not None:
        raise RuntimeError("ClipIt exited during sampling")
    value = subprocess.check_output(
        ["ps", "-p", str(process.pid), "-o", "rss=,time="], text=True
    ).strip()
    rss, cpu_time = value.split(maxsplit=1)
    samples.append({"phase": label, "rss_kib": int(rss), "cpu_time": cpu_time})

try:
    time.sleep(3)
    sample("startup")
    time.sleep(10)
    sample("idle_10s")
    for iteration in range(40):
        subprocess.run([helper, "image" if iteration % 2 else "text"], check=True)
        time.sleep(0.35)
        if iteration % 10 == 9:
            sample(f"after_{iteration + 1}_copies")
    time.sleep(3)
    sample("settled")
finally:
    process.terminate()
    process.wait(timeout=5)
    print(json.dumps(samples, indent=2))

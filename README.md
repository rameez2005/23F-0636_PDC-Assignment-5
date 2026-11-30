# PDC-A5-F23-0636

Parallel performance analysis of a **Monte-Carlo estimation of pi** (**Workload: Option 3**).
A serial version (T_S) is compared with a parallel version built on Python `multiprocessing` (T_P)
for p = 1, 2, 4, 8 workers and n = 10^6, 10^7, 10^8 samples. Each run is repeated 5 times, and the median is used.
From the timings, the project computes speedup, efficiency, cost, total overhead, and serial fraction, and plots them.

## Machine specs
- CPU: AMD Ryzen 5 7500F
- Cores / threads:  6-Core Processor / 12 threads
- RAM: 16 GB DDR5
- OS: Windows 11

## Install and run
```
pip install -r requirements.txt && jupyter nbconvert --to notebook --execute --inplace src/main.ipynb
```
This runs `src/main.ipynb` (timings -> `results/raw_timings.csv`), which then runs `src/metrics.ipynb`
(-> `results/metrics.csv`) and `src/plot.ipynb` (-> `figures/`).

## Results
<paste the table printed by metrics.ipynb here>

```
n  p  T_S  T_P  S  E  C  T_o  f
...
```

## Figures
![Dashboard](figures/dashboard.png)
![Execution time](figures/time_vs_p.png)
![Speedup](figures/speedup_vs_p.png)
![Efficiency](figures/efficiency_vs_p.png)
![Total overhead](figures/overhead_vs_p.png)

## Analysis
<write at least 250 words using PDC terminology about your own results: sources of overhead (process start-up,
task scheduling, inter-process communication), how efficiency changes with p and n, scalability limits, and what the
speedup curve says about the parallel fraction of the program (Amdahl's law, serial fraction f).>

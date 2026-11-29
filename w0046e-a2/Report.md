# The Report

## System info:
| Item | Value |
|------|---|
| CPU  | AMD Ryzen 9 7900X (12 cores / 24 threads) |
| RAM  | 128Gb |
| OS   | Windows |


## Benchmark settings
I will run the program with 3 different setting of scale to observe a broader spectrum of behaviour changes
|  Name  | Arguments |
|--------|---|
| Small  | w-50  h-25  r-4  s-36|
| Medium | w-150 h-75  r-8  s-64|
| Big    | w-400 h-200 r-12 s-64|
* running the "cookie settings" makes my computer cry and im not going to use it


## Baseline experiment 
This is the result of running the project on its initial state before any optimization happens.
Future experiment logs will be compared with this one
The tests are all ran on the release version
| Setup  | Time (s)|  Rays  | MRays/s | Checksum    |
|--------|---------|--------|---------|-------------|
| Small  | 0.087 s |  8554  |  0.098  | 2062.178731 |
| Medium | 4.729 s | 163417 |  0.035  | 17611.124653|
| Big    | 50.060 s|1743587 |  0.035  |125258.458325|

* Setup - what parameters are chosen from the benchmark
* Time - time needed to render one frame
* Rays - The nr of rays created 
* MRays - Milion of rays traced per second
* Checksum - the sum of the rgd value of all the pixels 


## Analysis
Static analysis
Profiling
CPU time
Cache and threads
Memory leaks
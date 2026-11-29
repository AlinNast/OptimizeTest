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

### Static Analysis
#### Method
- **Tool:** MSVC compiler warnings at level 4 (`/W4`) and MSVC Code Analysis (`/analyze`), Visual Studio 2022, MSVC 19.38.


```
cmake -S . -B build/analysis "-DCMAKE_POLICY_VERSION_MINIMUM=3.5" -DENABLE_ANALYSIS=ON
cmake --build build/analysis --config Release --target test --clean-first | Tee-Object -FilePath analysis\w4-analyze.txt
```

- **Evidence:** `analysis/w4-analyze.txt` (full build log) and `analysis/warnings-unique.txt` (deduplicated warnings).

#### Results
The build succeeded with **0 errors**, **98 warning lines**, out if which **45 distinct warnings** 

| Code | Raw count in log | Distinct warnings |
|---|---|---|
| C4244 | 67 | 24 |
| C4305 | 12 | 5 |
| C4456 | 6 | 6 |
| C6246 | 6 | 6 |
| C4018 | 3 | 3 |
| C4100 | 4 | 1 |
| **Total** | **98** | **45** |


### Profiling

```
cmake -S . -B build/profile "-DCMAKE_POLICY_VERSION_MINIMUM=3.5" -DENABLE_PROFILING=ON
cmake --build build/profile --config Release --target test
.\build\profile\test.exe -w 150 -h 75 -r 8 -s 64
```

#### CPU time profile

#### Method
- **Tool:** Visual Studio 2022 Performance Profiler, **CPU Usage** (sampling profiler), version `<VS version>`.


##### Top functions (sorted by self CPU)

| Rank | Function | Total CPU | Self CPU |
|---|---|---|---|
| 1 | `Raytracer::Raycast` | 99.04 % | **74.81 %** |
| 2 | `vec3::UpdateIsNormalizedVariable` | 6.19 % | 6.19 % |
| 3 | `[External Call] vcruntime140.dll!0x...e4b0` | 6.19 % | 6.19 % |
| 4 | `[External Call] vcruntime140.dll!0x...e4b3` | 3.37 % | 3.37 % |
| 5 | `Sphere::Intersect` | 7.78 % | 1.72 % |
// i dont know what 3 and 4 are, but thats the result

##### Hot path (critical code path)

| Function | Total CPU | Self CPU |
|---|---|---|
| `main` | 99.88 % | 0 % |
| `Raytracer::Raytrace` | 99.88 % | 0.02 % |
| `Raytracer::TracePath` (first bounce) | 99.55 % | 0.02 % |
| `Raytracer::Raycast` (first bounce) | 54.75 % | **41.90 %** |
| `Raytracer::TracePath` (recursion, later bounces) | 44.35 % | 0 % |

inside the raycast function istelf, one line stands out as being used ~47% of time:
```std::vector<Object*>::iterator it = std::find_if(uniqueObjects.begin(), uniqueObjects.end(),```
my asumtion is that since it iterates over an array of pointers, it means it might do massive jumps in memory, thus wasting a lot of time

Cache and threads
Memory leaks


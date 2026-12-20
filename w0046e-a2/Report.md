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

### Cache and thread utilization

#### Cache hit/miss rate (Valgrind cachegrind)

**Method**
- **Tool:** Valgrind cachegrind (`--cache-sim=yes`), run inside WSL2 (Ubuntu) on Windows.


**How to read cachegrind output**

| Term | Meaning |
|---|---|
| `I refs` | Instructions executed (instruction fetches) |
| `D refs` | Data accesses, split into reads (`rd`) and writes (`wr`) |
| `I1` / `D1` | The L1 cache, split into an instruction half and a data half |
| `LL` (last level) | Cachegrind models two levels: L1 and the last-level cache. On this CPU the last level is the L3; the L2 is not modelled separately |
| `LL refs` | Accesses that missed in L1 and reached the last-level cache (I1 misses + D1 misses) |
| `LL misses` | Accesses the last-level cache could not serve; these go to RAM |
| `LLi` / `LLd` | Last-level misses caused by instruction fetches / by data accesses |

**Results**

| Metric | Small | Medium |
|---|---|---|
| Instructions executed (I refs) | 1,258,542,411 | 69,599,683,885 |
| Data accesses (D refs) | 453,030,017 | 25,117,648,927 |
| of which reads / writes | 297,473,570 / 155,556,447 | 16,570,320,319 / 8,547,328,608 |
| Share of writes | 34.3 % | 34.0 % |
| I1 misses | 18,257 | 329,624 |
| **I1 miss rate** | 0.0015 % | 0.0005 % |
| D1 misses | 25,135 | 633,780 |
| **D1 miss rate** | 0.0055 % | 0.0025 % |
| **D1 hit rate** | 99.9945 % | 99.9975 % |
| LL refs (L1 misses reaching L3) | 43,392 | 963,404 |
| LL misses (go to RAM) | 17,421 | 106,816 |
| LL misses as % of all memory accesses | 0.0010 % | 0.0001 % |
| LL misses as % of LL accesses | 40.2 % | 11.1 % |

Cachegrind prints all miss rates as `0.0%`; the percentages above are computed from the raw counts.

**Large setup:** not run under cachegrind. Cachegrind slows the program down by one to two orders of magnitude, and the baseline already takes about 50 s natively on the Large setup, so a cachegrind run was not practical. The Large setup is covered by the thread measurements below.

<details>
<summary>Raw cachegrind output</summary>

Small:
```
==821== I refs:        1,258,542,411
==821== I1  misses:           18,257
==821== LLi misses:            2,839
==821== I1  miss rate:          0.00%
==821== LLi miss rate:          0.00%
==821==
==821== D refs:          453,030,017  (297,473,570 rd   + 155,556,447 wr)
==821== D1  misses:           25,135  (     17,191 rd   +       7,944 wr)
==821== LLd misses:           14,582  (      8,024 rd   +       6,558 wr)
==821== D1  miss rate:           0.0% (        0.0%     +         0.0%  )
==821== LLd miss rate:           0.0% (        0.0%     +         0.0%  )
==821==
==821== LL refs:              43,392  (     35,448 rd   +       7,944 wr)
==821== LL misses:            17,421  (     10,863 rd   +       6,558 wr)
==821== LL miss rate:            0.0% (        0.0%     +         0.0%  )
```

Medium:
```
==896== I refs:        69,599,683,885
==896== I1  misses:           329,624
==896== LLi misses:             2,844
==896== I1  miss rate:           0.00%
==896== LLi miss rate:           0.00%
==896==
==896== D refs:        25,117,648,927  (16,570,320,319 rd   + 8,547,328,608 wr)
==896== D1  misses:           633,780  (       432,206 rd   +       201,574 wr)
==896== LLd misses:           103,972  (         8,031 rd   +        95,941 wr)
==896== D1  miss rate:            0.0% (           0.0%     +           0.0%  )
==896== LLd miss rate:            0.0% (           0.0%     +           0.0%  )
==896==
==896== LL refs:              963,404  (       761,830 rd   +       201,574 wr)
==896== LL misses:            106,816  (        10,875 rd   +        95,941 wr)
==896== LL miss rate:             0.0% (           0.0%     +           0.0%  )
```
</details>

#### Thread utilization

**Method:** the Release build of `test.exe` was run from PowerShell with `Start-Process -Wait -PassThru`. Utilization was computed from the process's total CPU time and wall-clock time:
- average busy threads = CPU time / wall time
- machine utilization = CPU time / (wall time x 24 logical processors), Ryzen 9 7900X

| Setup | CPU time | Wall time | Avg busy threads | Machine utilization |
|---|---|---|---|---|
| Small | 0.09 s | 0.09 s | 1.00 | 4.2 % |
| Medium | 4.75 s | 4.77 s | 1.00 | 4.1 % |
| Large | 50.48 s | 50.56 s | 1.00 | 4.2 % |



## Experiment log
#### Experiment 1:  Cleanup (memory leaks and warnings)
| | |
|---|---|
| **Compared against** | Initial baseline |
| **Build** | Release, MSVC 19.38 |
| **Code state** | Original code with memory leaks and compiler warnings fixed, no other change |

#### Premise (what I expect to happen)

*I expected the numbers to improve a little after fixing the memory leaks and warnings, it feels like common sense.*

#### What I changed

| Fix | File | Change |
|---|---|---|
| Leak: rays | `raytracer.cc` | `new Ray` in `TracePath` replaced by a local variable |
| Leak: scene | `raytracer.h`, `sphere.h` | destructors now delete the objects and materials they own |
| Leak: wrong delete | `object.h` | `delete name` → `delete[] name` |
| Warnings (45 → 0) | several files | unsigned loop counters, unused parameter name, renamed shadowing variables, explicit `float` casts |


#### What actually happened

*There is a small change but i would say it negligeble*


#### Results: initial test vs Experiment 1

**Correctness** (must stay identical, otherwise the behaviour changed)

| Setup | Rays (initial) | Rays (Exp. 1) | Checksum (initial) | Checksum (Exp. 1) | Identical |
|---|--:|--:|--:|--:|:-:|
| Small  | 8,554     | 8,554     | 2062.178731   | 2062.178731   | ✅ |
| Medium | 163,417   | 163,417   | 17611.124653  | 17611.124653  | ✅ |
| Big    | 1,743,587 | 1,743,587 | 125258.458325 | 125258.458325 | ✅ |

**Performance**

| Setup | Time initial (s) | Time Exp. 1 (s) | Change | MRays/s initial | MRays/s Exp. 1 |
|---|--:|--:|--:|--:|--:|
| Small  | 0.087  | 0.089  | +2.3 % | 0.098 | 0.096 |
| Medium | 4.729  | 4.689  | −0.8 % | 0.035 | 0.035 |
| Big    | 50.060 | 50.944 | +1.8 % | 0.035 | 0.034 |

*Change = (Exp. 1 − initial) / initial × 100. Negative means faster.*

#### 5. Conclusion

The memory leaks represent an issue on running multiple frames for a long time, but for a single frame it doesent seem to affect performance that much, and the thread of a data loss between a double and a float doesent stand at least in the scale that i made the experiment.




#### Experiment 2:  The first delete in the hottest function
| | |
|---|---|
| **Compared against** | Initial baseline |
| **Build** | Release, MSVC 19.38 |
| **Code state** | I went to the hottest function and try to delete whats bad |

#### Premise (what I expect to happen)

*I expected the numbers to inprove, but i have no reference oh how much that would improve
 It seems the code is checking if an object is added twice, maybe, i cna make sure tha tnothing is added twice instead*

#### What I changed

| Fix | File | Change |
|---|---|---|
| I removed the wole first loop in raycast | Raytracer.cc | uniqueObject is now replaced for world and a whole loop is out |

#### What actually happened

*Quite a significat improvement*


#### Results: initial test vs Experiment 2

**Correctness** (must stay identical, otherwise the behaviour changed)

| Setup | Rays (initial) | Rays (Exp. 2) | Checksum (initial) | Checksum (Exp. 2) | Identical |
|---|--:|--:|--:|--:|:-:|
| Small  | 8,554     | 8,554     | 2062.178731   | 2062.178731   | ✅ |
| Medium | 163,417   | 163,417   | 17611.124653  | 17611.124653  | ✅ |
| Big    | 1,743,587 | 1,743,587 | 125258.458325 | 125258.458325 | ✅ |

**Performance**

| Setup  | Time initial (s) | Time Exp. 2 (s) | Change    | Speedup | MRays/s initial | MRays/s Exp. 2 |
|--------|--:|--:|--:|--:|--:|--:|
| Small  | 0.087  | 0.017 | −80.5 % | 5.1× | 0.098 | 0.517 |
| Medium | 4.729  | 0.516 | −89.1 % | 9.2× | 0.035 | 0.317 |
| Big    | 50.060 | 5.497 | −89.0 % | 9.1× | 0.035 | 0.317 |

*Change = (Exp. 2 − initial) / initial × 100. Negative means faster.*

#### 5. Conclusion

i didnt know how much this would increase performance, but turn out its quite significant, removing a loopp in the hottest functin (taht did basically nothing) got a 80-90% increase in time, amazing. i knew loops are costly but this is a lot.



#### Experiment 3:  An iteration done with while intead of for
| | |
|---|---|
| **Compared against** | Experiment 2 |
| **Build** | Release, MSVC 19.38 |
| **Code state** | A while loop over an array taht deletes the first element  |

#### Premise (what I expect to happen)

*Since the first one was so significant, i dont think this one would be able to improve it so much, but it still saves some o^2 from the whole algoritm*

#### What I changed

| Fix | File | Change |
|---|---|---|
| The iteration that checks ray intersection is doing a while loop that deletes the first element, thats shifting every element every iteration, so a for loop replace that and it should improve performance|

#### What actually happened

*There is a small change but i would say it negligeble*


#### Results: Experiment 2 vs Experiment 3

**Correctness** (must stay identical, otherwise the behaviour changed)

| Setup | Rays (Exp. 2) | Rays (Exp. 3) | Checksum (Exp. 2) | Checksum (Exp. 3) | Identical |
|---|--:|--:|--:|--:|:-:|
| Small  | 8,554     | 8,554     | 2062.178731   | 2062.178731   | ✅ |
| Medium | 163,417   | 163,417   | 17611.124653  | 17611.124653  | ✅ |
| Big    | 1,743,587 | 1,743,587 | 125258.458325 | 125258.458325 | ✅ |

**Performance**

| Setup  | Time Exp. 2 (s) | Time Exp. 3 (s) | Change    | Speedup | MRays/s Exp. 2 | MRays/s Exp. 3 |
|--------|--:|--:|--:|--:|--:|--:|
| Small  | 0.017  | 0.015 | −11.8 % | 1.13× | 0.517 | 0.580 |
| Medium | 0.516  | 0.445 | −13.8 % | 1.16× | 0.317 | 0.368 |
| Big    | 5.497 | 4.739 | −13.8 % | 1.16× | 0.317 | 0.368 |


#### 5. Conclusion

a way smaller improvement, even though a lot operations were removed it will probably be like this, smaller and smaller improvent every time



#### Experiment 4:  The new hottest Function
| | |
|---|---|
| **Compared against** | Experiment 3 |
| **Build** | Release, MSVC 19.38 |
| **Code state** | Caching if the vector is normal or 0  |

#### Premise (what I expect to happen)

*calculating if the vector is 0 or normal on demand rather than caching, should reduce the cpu time, summed those functions use ~71% of self CPU time, i dont really know how much that would reduce the the frame time but ill see*

#### What I changed

| Fix | File | Change |
|---|---|---|
| Vec3.h | Instead of 
bool IsNormalized()
    {
        return this->isNormalized;
        return len(*this) == 1.0;
    } 
    
where is normalize is computed in the contrsuctor, now it does the comparison when the function is called only|

#### What actually happened

*Its an actual HUGE difference, and the imprevemtn is better thatn my prediction, i guess the bool flags were also ocupying memory in the cache*


#### Results: Experiment 3  vs Experiment 4

**Correctness** (must stay identical, otherwise the behaviour changed)

| Setup | Rays (Exp. 3) | Rays (Exp. 4) | Checksum (Exp. 3) | Checksum (Exp. 4) | Identical |
|---|--:|--:|--:|--:|:-:|
| Small  | 8,554     | 8,554     | 2062.178731   | 2062.178731   | ✅ |
| Medium | 163,417   | 163,417   | 17611.124653  | 17611.124653  | ✅ |
| Big    | 1,743,587 | 1,743,587 | 125258.458325 | 125258.458325 | ✅ |

**Performance**

| Setup  | Time Exp. 3 (s) | Time Exp. 4 (s) | Change    | Speedup | MRays/s Exp. 3 | MRays/s Exp. 4 |
|--------|--:|--:|--:|--:|--:|--:|
| Small  | 0.015  | 0.003 | −81.3 % | 5.3× | 0.580 | 3.096 |
| Medium | 0.445  | 0.076 | −82.9 % | 5.9× | 0.368 | 2.151 |
| Big    | 4.739 | 0.801 | −83.1 % | 5.9× | 0.368 | 2.177 |


#### 5. Conclusion

Turn out caching is a double edged sword, acording to the internet is a tool to precompute values in necesarry conditions, but if used badly its going to kill the project


#### Experiment 5:  Sphere intersection with no comments
| | |
|---|---|
| **Compared against** | Experiment 3 |
| **Build** | Release, MSVC 19.38 |
| **Code state** | sphere intersection is the new hottest function  |

#### Premise (what I expect to happen)

*The ray is copyed everytime intersection is called, this uses more cache memory, if i pass the reference instead, it should save memory for each time the function is called, acording to the profiler that is a lot of time, i cant predict how much time it will actually save on the experiment, probably not a lot on my 12 core CPU but lets run the test now*

#### What I changed

| Fix | File | Change |
|---|---|---|
|instead if copying the ray, send the reference and promise not to change it, this also comes with more moficication where this function is called| Sphere.h | a simple & on the Intersect(Ray ray, float maxDist) - Ray const& plus  virtual Optional<HitResult> Intersect(Ray ray, float /*maxDist*/) { return {}; }; became
    virtual Optional<HitResult> Intersect(Ray const& /*ray*/, float /*maxDist*/) { return {}; }; in object.h then vec3 PointAt(float t) becomes vec3 PointAt(float t) const, so c++ knows its read only|

#### What actually happened

*The improvement its neither dramatical or negligable, considering my CPU has a lot of cores, this might influence it, it would probably be more significant on a weaker machine*


#### Results: Experiment 4  vs Experiment 5

**Correctness** (must stay identical, otherwise the behaviour changed)

| Setup | Rays (Exp. 3) | Rays (Exp. 4) | Checksum (Exp. 3) | Checksum (Exp. 4) | Identical |
|---|--:|--:|--:|--:|:-:|
| Small  | 8,554     | 8,554     | 2062.178731   | 2062.178731   | ✅ |
| Medium | 163,417   | 163,417   | 17611.124653  | 17611.124653  | ✅ |
| Big    | 1,743,587 | 1,743,587 | 125258.458325 | 125258.458325 | ✅ |

**Performance**

| Setup  | Time Exp. 4 (s) | Time Exp. 5 (s) | Change    | Speedup | MRays/s Exp. 4 | MRays/s Exp. 5 |
|--------|--:|--:|--:|--:|--:|--:|
| Small  | 0.003  | 0.002 | −14.7 % | 1.17× | 3.096 | 3.631 |
| Medium | 0.076  | 0.064 | −15.8 % | 1.19× | 2.151 | 2.541 |
| Big    | 0.801 | 0.682 | −14.9 % | 1.17× | 2.177 |  2.557 |


#### 5. Conclusion

The speed is getting better and better, i should probably add some decimals the the future experiments, for this one i used the mrasy to calculate the sppedup cause 1.5x is not accurate. but codewise the lesson here is that, by default everything should be const and passed by ref, unless specifially needed to be othersie


#### Experiment 6:  Sphere intersection is called on a copy of the world
| | |
|---|---|
| **Compared against** | Experiment 5 |
| **Build** | Release, MSVC 19.38 |
| **Code state** | sphere intersection is still the hottest function and that seems ok, but the raycast in raytracer has the same thing, copies the whole array"world rather than a reference  |

#### Premise (what I expect to happen)

*if copying a ray was a 15% waste, copiyng the whole wolrd array should be proportional to the size of the aray, but the nrs can only get so small*

#### What I changed

| Fix | File | Change |
|---|---|---|
|Basically the same thing as in the Last experiment, but now its std::vector<Object*> const& world instead of just world | raytracer.cc | another simple const& added to the world in raytracer + the corresponding h file|

#### What actually happened

*The improvement its neither dramatical or negligable, considering my CPU has a lot of cores, this might influence it, it would probably be more significant on a weaker machine*


#### Results: Experiment 5  vs Experiment 6

**Correctness** (must stay identical, otherwise the behaviour changed)

| Setup | Rays (Exp. 5) | Rays (Exp. 6) | Checksum (Exp. 5) | Checksum (Exp. 6) | Identical |
|---|--:|--:|--:|--:|:-:|
| Small  | 8,554     | 8,554     | 2062.178731   | 2062.178731   | ✅ |
| Medium | 163,417   | 163,417   | 17611.124653  | 17611.124653  | ✅ |
| Big    | 1,743,587 | 1,743,587 | 125258.458325 | 125258.458325 | ✅ |

**Performance**

| Setup  | Time Exp. 4 (s) | Time Exp. 5 (s) | Change    | Speedup | MRays/s Exp. 4 | MRays/s Exp. 5 |
|--------|--:|--:|--:|--:|--:|--:|
| Small  | 0.002  | 0.002065 | −14.7 % | 1.17× | 3.631 | 4.14157 |
| Medium | 0.064  | 0.060586 | −15.8 % | 1.19× | 2.541 | 2.69729 |
| Big    | 0.682 | 0.642862 | −14.9 % | 1.17× | 2.557 |  2.71223 |


#### 5. Conclusion

there is still and improvement, and it proves the point from the previous experiment, make everything const by default, and only change it if needed, same with reference, reference by default unless needed otherwise. it makes me wornder why is c++ working like this and not the otherway, make the actual default const and ref and make me state only if i actually need it otherwise.



#### Experiment 7:  Making the ray a reference all the way
| | |
|---|---|
| **Compared against** | Experiment 6 |
| **Build** | Release, MSVC 19.38 |
| **Code state** | the ray was still copyied in `TracePath`, `Raycast`, `ScatterRay`, `BSDF` and `Skybox`  |

#### Premise (what I expect to happen)

*I expect an improvement to the scale of experiment 6, since im doing something similar*

#### What I changed

| Fix | File | Change |
|---|---|---|
|I followed the ray thought the calling chain and replaced the basic parameter with const&  | raytracer.h, object.h, sphere.h material.h and their ccs | i replaced ray with const& ray |

#### What actually happened

*The improvement is getting very small, and the variety between tests varries nearly as much as the difference,*


#### Results: Experiment 6 vs Experiment 7

**Correctness** (must stay identical, otherwise the behaviour changed)

| Setup | Rays (Exp. 6) | Rays (Exp. 7) | Checksum (Exp. 6) | Checksum (Exp. 7) | Identical |
|---|--:|--:|--:|--:|:-:|
| Small  | 8,554     | 8,554     | 2062.178731   | 2062.178731   | ✅ |
| Medium | 163,417   | 163,417   | 17611.124653  | 17611.124653  | ✅ |
| Big    | 1,743,587 | 1,743,587 | 125258.458325 | 125258.458325 | ✅ |

**Performance**

| Setup  | Time Exp. 6 (s) | Time Exp. 7 (s) | Change | Speedup | MRays/s Exp. 6 | MRays/s Exp. 7 |
|--------|--:|--:|--:|--:|--:|--:|
| Small  | 0.002065 | 0.001972 | −4.5 %  | 1.05×  | 4.142 | 4.33729 |
| Medium | 0.060586 | 0.058354 | −3.7 %   | 1.04×   | 2.69729 | 2.80043 |
| Big    | 0.642862 | 0.615697 | −4.2 %   | 1.04×   | 2.71223 | 2.83189 |


#### 5. Conclusion

The change still happens and likely on big screens with a lot of objects this has a huge relevance in endinge design



## Final comparison: initial code vs Experiment 7
**Correctness** (the program still produces exactly the same image)

| Setup | Rays (initial) | Rays (Exp. 7) | Checksum (initial) | Checksum (Exp. 7) | Identical |
|---|--:|--:|--:|--:|:-:|
| Small  | 8,554     | 8,554     | 2062.178731   | 2062.178731   | ✅ |
| Medium | 163,417   | 163,417   | 17611.124653  | 17611.124653  | ✅ |
| Big    | 1,743,587 | 1,743,587 | 125258.458325 | 125258.458325 | ✅ |

**Performance**

| Setup  | Time initial (s) | Time Exp. 7 (s) | Change | Speedup | MRays/s initial | MRays/s Exp. 7 |
|--------|--:|--:|--:|--:|--:|--:|
| Small  | 0.087  | 0.001972 | −97.7 % | 44.1× | 0.098 | 3.964 |
| Medium | 4.729  | 0.058354 | −98.8 % | 81.0× | 0.035 | 2.800 |
| Big    | 50.060 | 0.615697 | −98.8 % | 81.3× | 0.035 | 2.832 |

*Change = (new time − old time) / old time × 100
*Speedup = old time / new time

* bonus in notes.txt i kept something of a informal jurnal of the proecess


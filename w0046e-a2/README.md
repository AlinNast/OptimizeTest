# Assignment 2: Raytracer Profiling and Optimization

This assignment is about profiling and optimization.

## Build instructions

### Required packages

* cmake
* build-essential
* libgl-dev
* xorg-dev
* libglu1-mesa-dev
* gdb

If you need to install any of these, run `$ sudo apt install [package]` in your terminal.

### First time generation

1. To build the project, start up VS Code, press `ctrl+shift+P` and search for `Tasks: Run Task` - then press enter.
2. Select the `Generate project` task, and run it.

These steps only needs to be run *once* to initialize the project.

### Building the project

Press `ctrl+shift+B` to build, or just run the `Build project` task.

### Debugging the project

Press `F5`, or go to the `Run and Debug` tab, select the `Debug Project` option, and press the "play" button.

VSCode requires the C/C++ extension to be able to use the debugger.
// Check so far

# Assignment description

## Part 1 - The benchmark program

1. Write a test program that runs a single frame of the raytracer without a user interface and without OpenGL, and that will be used for benchmarking.
    - It has to take commandline arguments providing the image size (width and height) and rays per pixel, and optionally write the image to file when it is done. Use either `pgm` as a simple file format or `stb_image`. Keep the interactive version of the program as well, so that you can test it in real-time as well.
    - It has to take a commandline argument providing the amount of spheres to create randomly in the scene.
    - Implement a pseudorandom generator that can produce reproducible random numbers and use it throughout (e.g. xorshift).
    - Measure the time required to calculate the image (without saving) and the total amount of rays created during the process, and write the result to the console (total time and MRays/s).

## Part 2 - Analysis

2. Run various analysis tools on both your code and your program, and document your findings in a Markdown document.
    - Perform static code analysis on your benchmark program and document any errors or warnings, and fix any errors.
    - Perform profiling on your benchmark program and identify the critical code path (the functions consuming most time).
    - You do not have to use all tools, but at least two of them. You must check and report cache hit/miss rate and thread utilization in at least one tool.
3. Fix any memory leaks, warnings and errors.

> Document every step that you do, and remember to commit frequently. This will help you with your report.
>

## Part 3 - Optimization

4. Optimize the code by working on the following areas, and document the decisions in the same report:
    - Are we doing unnecessary work?
        - Can we remove steps, reduce function calls or rewrite code to make it faster?
    - Use a data oriented approach for storing geometry, rays, results etc.
    - Memory allocation
      - How is memory allocated, can you minimize the amount of allocations per ray and in total?
      - Implement your own memory allocator, e.g. a memory pool.
    - Memory access patterns
    - Cache hit/miss rate
    - CPU Utilization
    - Math
      - Is your arithmetic optimal, can it be improved by using e.g. SSE in the intersection tests?
5. Document the improvements by running the same profiling tools again and comparing the results **after every step/improvement made**.
    - Analyze and document why you think the performance was poor, and why the improvements worked. Do this for *every step you take*.
6. Optimize the program by using multi threading. You are not allowed to use the GPU for any calculations. Run the profilers and compare the results again, and document your findings. Document your initial thread utilization and any improvements you manage to make.
    - Make sure to recheck all the profiling steps in step 4 after implementing threading. Document your finding.

It is sometimes hard to say when you're "done" with optimization. Make sure that you've gone through all the steps, and that nothing is obviously problematic still.

> Note that you should *not* optimize using BVH or any other acceleration structure. You can do this on the side, but the submission should be without it.
> 

## Assessment

The assignment is graded U/G on the following:

* **The benchmark program** - it runs from the command line with the arguments described above, produces the same image as the interactive raytracer, and prints the timing as described.
* **The report** - this is the assessment object, not just a description of the work. For every optimization step it must show the measurement before and after, and explain why the code was slow and why the change helped.
* **Tool usage** - at least two analysis tools, cache hit/miss rate and thread utilization reported from at least one of them, and the critical code path identified.
* **Code quality** - no memory leaks, no warnings, no errors. The handed-in code should be data oriented.
* **Oral presentation** - you present and discuss your findings with the teacher in the lab.

The cookie bonus below is a bonus and is *not part of the grade*.

## Delivery

* Upload the changes, including your documentation of the improvements, to a Git repository.
* Post the link to the hand-in repository on Canvas, and make sure the teacher has access to it.

*PS. I will personally reward the fastest and most efficient implementation in terms of Mray/s with a **cookie** (milk not included). This will be tested running on my computer, at 1000x500, 20 rays per pixel, 5 bounces and 10000 spheres (random radius between 0.5 and 2.0) located in a bounding volume of (-50, 0, -100) to (50, 50, 20) with different materials, and the camera located at (0, 10, 0), looking down -z direction. You are only eligible to win if you hand in the code before the deadline and as long as the code builds and runs correctly, without artifacts, on my computer.*

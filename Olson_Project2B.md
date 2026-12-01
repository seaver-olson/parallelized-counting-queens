Author: Seaver Olson
Project 2B
Comp 364

Part 1: Using perf stat

1. As you add workers, does the total instruction count stay about the same? If it grows, where are
   the extra instructions coming from? (Hint: a thread or worker that is waiting isn’t always asleep.)
   I unfortunately am using WSL2 which does not report hardware performance counters. Running perf stat with the instructions:u event returned <not supported>. I would say when I add workers my total instruction count would most likely grow but too what extent I do not know. Adding workings means when they are not running a workload they are stalling depending on the workload distribution this can lead some workers to actively poll for work a lot.

2. How does “CPUs utilized” compare to the number of workers you asked for? Compare static and dynamic.
   I found during my benchmarks that the more workers I added, the greater the difference in CPU utilization between static and dynamic openMP. At a max of 24 workers, the CPU utilization on the static schedule was 74.2% (17.813 CPUs utilized) while the dynamic schedule reached 93.2% (22.378 CPUs utilized). This makes a lot of sense because I am benchmarking N-Queens which when distributed to workers can give some workers very intense workloads while some workers have very little work. With the dynamic scheduling, when the workers finish their task they get another task until their are none remaining. This allows the CPUs to not stall waiting for other CPUs to be done.

3. For MPI: do all workers execute about the same number of instructions? What does that tell you about your task breakdown? Make a bar chart of instructions per worker.
   I could not say because I do not have hardware perf counters.
4. N-Queens is a search full of branches. What’s your branch-miss rate?
   I was also unable to check branch misses due to WSL2. I over optimized my solve() with pruning conditionals which made my program slower, this would probably introduce a lot of branch-misses.
5. What’s your cache-miss rate? Use your perf data and the size of your board to explain whether the
   cache matters for this problem.
   Same with cache-miss rate, however my solve is interesting because it is using three 32-bit unsigned integer bitmasks rather than a two-dimensional array. For N = 18, these masks require only 12 bytes of logical search state. This would make the caching results pretty interesting because 12 bytes can be stored in system registers while a regular chess board would take a lot more space and typically would be offloaded from registers while other data is being used.

Part 2: Flame Graphs with perf record

1. What fraction of samples are from your own code, and what fraction are from the OpenMP runtime (functions starting with gomp_or GOMP_) or the MPI library? Report the proportional runtime.
   I profiled the serial implementation and my four-thread OpenMP dynamic implementation using perf record with the cpu-clock event. I originally made the OpenMP dynamic implementation with 24 workers, but I reduced it because the flame graph was very difficult to read. For the serial implementation, 99.99% of sampled CPU time was in the recursive solve() function, with only .01% attributed to the linux kernel. For the OpenMP dynamic implementation, 99.97% of samples were attributed to solve() while .03% was spent in the OpenMP runtime library. The linux kernel for this test only accounted for .01% of time. These results tell me that the recursive search dominates the CPU in both implementations. OpenMP runtime functions account for a small amount of the sampled CPU time even with the additional scheduling needed. This points to parallelization being very efficient for this program and does not cause much overhead.

2. Your search is recursive. Describe what the recursion looks like in the flame graph and why.
   In my graph, solve is stacked on top of itself, forming a vertical column with the solve() width growing smaller every call. This happens because each recursive call happens when a queen is placed meaning the num of columns is reduced. This then calls the same function but analysizes one less column each time.

3. Observer effect: time each recorded program with and without perf record. How much does
   recording slow it down? Do the same for perf stat. Which one would you trust for timing, and why?
   (timing in seconds)

   | Implementation Type   | no profiling | perf stat | perf stat overhead | perf record | perf record overhead |
   | --------------------- | ------------ | --------- | ------------------ | ----------- | -------------------- |
   | serial implementation | 128.935      | 128.768   | -.13% (what???)    | 140.077     | 8.64%                |
   | OpenMP dynamic        | 33.655       | 33.938    | .84%               | 39.301      | 16.78%               |

   I found it super interesting that my serial implementation ran faster when using perf stat than with no profiling. Im assuming this difference is noise since the OpenMP dynamic overhead for perf stat was trivial as well. I think the only conclusion I can draw from the perf stat overhead is that perf stat does not introduce substantial overhead.

The overhead from perf record is much more noticeable. This makes sense because perf record periodically samples the execution of the program while perf stat only collects overall stats.

I tried something that I found on Brendan Greggs website[https://brendangregg.com/perf.html]. I found his tutorials on perf and also saw online that he invented the flame graph. He states "The choice of 99 Hertz, instead of 100 Hertz, is to avoid accidentally sampling in lockstep with some periodic activity, which would produce skewed results.". I decided to use 99 Hz on the perf cmds to hopefully avoid the lockstep activity Greggs described. Before running my tests, I consulted Astra 6.2 and it recommended I use DWARF call graph collection. It's reasoning was that since my code was compiled using aggresive compiler optimizations, it may omit important frame pointers, making stack unwinding unreliable.

I would trust perf stat more when timing because it introduces almost no overhead.

Part 3: using /proc did not have the scripts needed to do part 3 tonight. I can do this later and turn it in with Project 3 if you would like
3a. OpenMP threads over time.
Modify the class threads script (03) to sample every 0.5 seconds and write CSV: time, thread ID, state, CPU
seconds, core. Run it against your static and dynamic versions with 4 or more threads. Plot CPU seconds
over time for each thread, one plot per version.
● If your static version has load imbalance, this is where you’ll see it. If you don’t see imbalance, explain why your work split doesn’t produce any.
● Do threads move between cores? Does that match cpu-migrations from Part 1? Try OMP_PROC_BIND=true and report what changes.

3b. Context switches.
Read voluntary_ctxt_switches and nonvoluntary_ctxt_switches from
/proc/PID/task/TID/status for each thread at the end of a run. (The numbers in /proc/PID/status are for
the main thread only.) Then run your OpenMP version with twice as many threads as you have cores.
What happens to each kind of context switch, and to the run time? Connect this to the different kinds of
context switches.

3c. MPI workers
Each MPI worker is its own process. While your MPI version runs, find the PIDs (pgrep -f
your_mpi_program) and sample each one’s stat and status every 0.5 seconds: state, CPU seconds, VmRSS,
context switches. When a worker finishes its tasks and waits for the others, what state is it in? Does that
agree with what perf indicated in Part 1?

3d. Memory
Use the class RSS script (04) on your serial version, your OpenMP version, and one MPI worker. N-Queens
needs very little memory for the board, so where does the RSS come from? Look at /proc/PID/maps to
find out (libraries, thread stacks, MPI shared memory). Compare the total RSS of one OpenMP process
with the total across all MPI workers at the same worker count.

Part 4: Connecting It Back to Part A
Pick at least two results from your Part A timings that surprised you or that you couldn’t fully explain
(plateau’d speedup, schedule performance,, MPI doing worse than expected, etc.). Use evidence from this
work to explain the anomaly.

Adding workers made dynamic OpenMP slower at times, for example N=12 with 12 workers it takes .572 ms while with 24 workers it takes 10.619. However at N= 16 increasing the number of workers from 12 to 24 improved performance showing that the workload to workers ratio matters. With smaller workloads I believe there is not enough computation to justify increasing worker counts. This data can be found in /benchmarking/perf/part1-n18/medians.csv

# Laboratory 6: latency investigation

The requirement is that control processing starts within 10 ms of the timer
expiry that creates each event. `ready_ms` is sampled in the expiry callback;
`start_ms` is sampled immediately after the control thread receives the event.
The difference is an approximation to expiry-to-control-start latency.

The timer runs every 250 ms after an initial 500 ms delay. It wakes both the
control and maintenance threads. The original priorities were control 7 and
maintenance 4. Zephyr schedules the lower numerical priority first, so
maintenance runs its 45 ms busy wait before control. The correction gives
control priority 3 while maintenance remains at 4. The workload and detector
otherwise stay the same.

## Evidence

- [Before latency output](evidence/latency-before.txt): control priority 7.
- [After latency output](evidence/latency-after.txt): control priority 3.
- [Kernel shell snapshot](evidence/kernel-shell-before.txt): priorities and
  states in the original run, obtained with `kernel thread list`.
- [Decoded scheduler events](evidence/scheduler-ctf.txt): excerpts of the
  previously captured `trace-lab6-before` and `trace-lab6-after` CTF streams,
  decoded using Babeltrace 2. Their timestamps are displayed in local time.

The original traces were captured before the rate-limited warning was added;
the latency logs were captured afterward with the same instrumentation in both
variants. In both datasets the first event is seq 0: the timer starts at 0.500 s
and repeats every 0.250 s. In the before trace, maintenance switches in at
0.500 s and control only switches in at 0.545 s. In the after trace, control
switches in at 0.500 s, before maintenance. The old captures contain scheduler
events rather than an application sequence marker; the timer schedule and
seq 0 log provide the correlation.

The new logs show 10 out of 10 events measured at 40 ms before the change,
and 10 out of 10 measured at 0 ms after it. Every detected miss increments
the counter. Warnings are limited to one per 1000 ms; the per-event INFO log
continues to report the running count. In the before capture, termination by
the external timeout produced the final simulator semaphore error; the events
above it were recorded before termination.

The 100 Hz kernel clock gives the detector 10 ms granularity in this setup.
Consequently 0 ms does not mean zero physical latency, and the strict 10 ms
guarantee cannot be proven around the boundary using this measurement alone.
Dropped queue events are not included in the miss counter. The shell snapshot
shows the state at one instant, not the scheduler history. The trace supplies
that history, although tracing and logging themselves can affect timing.

## Reproduce

With the Zephyr environment active, from the repository root:

```sh
west build -p always -b native_sim lab6 -d /tmp/l6-build-before -- -DEXTRA_CONF_FILE=before.conf
west build -p always -b native_sim lab6 -d /tmp/l6-build-after
/tmp/l6-build-before/zephyr/zephyr.exe --trace-file=/tmp/l6-before-channel0_0
/tmp/l6-build-after/zephyr/zephyr.exe --trace-file=/tmp/l6-after-channel0_0
```

Run each simulator separately and stop it with Ctrl+C. Both have identical
source and configuration except for `CONFIG_LAB6_CONTROL_PRIORITY`. To decode
each fresh stream, put it in a separate directory under the name `channel0_0`,
copy `subsys/tracing/ctf/tsdl/metadata` from the Zephyr version used to build
into that directory, then run `babeltrace2 <directory>`. For the shell, connect
to the pseudo-terminal printed at startup with `minicom -D /dev/pts/N`, press
Enter, and run `kernel thread list`.

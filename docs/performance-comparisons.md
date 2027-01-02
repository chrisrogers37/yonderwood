# Compare packaged performance

Choose two existing `report.json` files from `Tools/game`. Confirm both runs used the same physical machine, power mode and background load. The recorded host profile covers hardware and software versions. Two machines can share that profile.

From the source root, put the baseline first and choose a new output directory.

```sh
python3 -B Tools/performance_report.py baseline/report.json candidate/report.json \
  --out comparison
```

Open `comparison/comparison.md` for the summary. Keep both exports private because they reference local evidence. The command reads existing results offline and leaves the game and release state untouched.

`Tools/game` calculates `timings_seconds.verify` by summing individual check durations. Parallel checks can overlap, so this cumulative value can exceed elapsed verification time. Leave it out of delivery-time and queue-time estimates.

## Check comparability first

Check the host profile, scenario, seed and farm settings. A difference in any of these, apart from the settings’ build label, suppresses deltas across the report. A missing or failed check, a different route or a resolution change affects the corresponding measurements. A report can pass before installation, so the launch field may still be absent.

A changed test harness suppresses deltas by default. Add `--check-walks` to compare each check’s recorded script byte for byte. Keep the original report and its `<check>-<timestamp>/walk.txt` together at the recorded paths. Missing, relocated or different scripts suppress the corresponding deltas. When harnesses differ, matching walks allow descriptive changes only. Confirm runtime options and graphics settings separately.

In `comparison.json`, use each row’s dotted source path to look up the baseline and candidate values. The export includes the report paths and SHA-256 digests. Read the unit, status, delta (candidate minus baseline) and percent change together. An unknown measurement or an incomparable pair has no delta. Missing counters remain `null`.

## Interpret the measurements

- Follow the five route segments in order — outbound, inbound, doorway, table and response. For instance, `performance.frame_time_ms.doorway.p95_ms` describes the interval from the inbound marker through entry. Higher frame times in milliseconds mean slower frames.
- Check frame and hitch counts for coverage. The packaged run counts frames strictly over 50 ms as hitches. Each recorded checkpoint resets the frame interval. Never average phase percentiles. Window checkpoints omit frame counts, so changes there are descriptive only.
- The market watch has its own frame count. Its 30-second duration comes from the difference between two cumulative simulation timestamps. The final tick adds up to 0.08 seconds. Frame times use a separate wall clock.
- Peak physical memory in GiB is a process high-water mark. The route reports the largest peak across the five phases. A window resolution mismatch suppresses peak comparisons from that checkpoint onward, even if the resolutions match again.
- Installed launch time measures seconds from engine start to the scripted doorstep sample, including a 0.8-second wait in a fixed-step run. Cold-start and first-frame latency remain unknown.
- Add `--threshold-pct 10` to flag eligible timing or peak memory increases of **10% or more** as advisory regressions. Choose any positive percentage. Without a threshold, the report describes increases. A threshold never changes the exit code. Check repeated runs before attributing a change to a build.

For controlled fixtures, a phase can supply `samples_ms` with an explicit `performance.hitch_threshold_ms`. The tool retains the samples and follows `Rehearsal.cpp`. For N sorted values, p50 and p95 use zero-based indices `floor(N × 0.50)` and `floor(N × 0.95)`. The last value is the worst frame. Packaged reports normally contain summaries.

Exit code 0 means the comparison was written, including partial or mismatched results and advisory regressions. Exit code 2 indicates invalid input, invalid options or a file error, including reuse of an output directory.

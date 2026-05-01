# Backtester ingestion layer

```bash

# Run with the Flat Merger (Min-Heap)
./backtester /path/to/data/folder flat

# Run with the Hierarchy Merger (Binary Tree)
./backtester /path/to/data/folder tree

```

```bash
./backtester ../data tree
Found 26 files. Strategy: tree. Starting threads...
[Dispatcher] Started merging data...

HARD TASK BENCHMARK: HIERARCHY MERGER
Files merged:     26
Total messages:   15175617
Wall-clock time:  1033.91 seconds
Throughput:       14677 msg/sec
```

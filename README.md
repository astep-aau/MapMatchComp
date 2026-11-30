# MapMatchBench
MapMatchBench is an open-source C++ comparison framework made for a university project about map matching. It compares two map-matching algorithms across multiple trajectories in terms of accuracy, computational efficiency and noise robustness.

The algorithms are executed externally. The framework only evaluates their results.

# How to run
Compile the framework using:
```
g++ -std=c++23 MapMatchBench.cpp -o MapMatchBench
```

Run the included test using:
```
./MapMatchBench
```

# Software Requirements
C++23 is required, including standard library support for `std::expected` and `std::format`. GCC 13 or newer is recommended.

# Input Requirements
The `compare()` function takes six arguments:
- Two vectors containing baseline algorithm results.
- Ground truth (`unordered_map<int, vector<int>>`).
- Two vectors containing noisy algorithm results.
- Experiment conditions (`unordered_map<string, double>`).

Each `algorithm_result` must contain:
- Algorithm name and integer trajectory ID.
- Matched route (`vector<int>` containing ordered road segment IDs).
- Execution and preprocessing time in milliseconds.
- Number of input GPS observations.

All four result vectors must contain the same unique trajectory IDs and reference the same road network.

Experiment conditions must contain `noise` in metres and `interval` in seconds.

# Metrics
The framework calculates:
- **Route Accuracy:** Mean precision, recall, F1 score and F1 standard deviation using Longest Common Subsequence (LCS).
- **Computational Efficiency:** Mean and total execution time, total preprocessing time, throughput and speedup.
- **Noise Robustness:** Relative F1 degradation, noisy execution time, throughput and speedup.

Accuracy metrics are averaged across all trajectories. Throughput is calculated using the total observation count and execution time.

# Output
Results are printed directly to the terminal in four ASCII tables:
- Experiment Conditions
- Route Accuracy
- Computational Efficiency
- Noise Robustness

The function returns `std::expected<void, string>` for handling validation errors.

# MapMatchBench
MapMatchBench is an open-source comparison "framework" made for a university project about map matching (duh) in C++.

# How to run
It is compiled using the following command in terminal:
```
g++ -std=c++23 MapMatchBench.cpp -o MapMatchBench
```

It can then be run by doing
```
./MapMatchBench
```
In terminal.

# Software Requirements
C++23 is a hard requirement to run this framework.

This can be checked by running the following in terminal:
```
g++ --version
```
If the output says something along the lines of
```
g++ (GCC) 16.2.1 20260810
...
...
```
Then you have a compatible compiler and can run the framework. GCC 13 or newer is required.

# Input Requirements
The main function in this framework, the `compare()` function takes four results from two map matching algorithms.

Two with no noise and two with noise added.

These should come in the form of a struct, or an object if you are calling it from a Python script.

These structs/objects should provide the necessary information that the framework needs in order to do its calculations.

The required information is:
- Algorithm name and trajectory ID.
- Matched route (`vector<int>` containing road segment IDs).
- Execution time and preprocessing time.
- Number of GPS observations.

Additionally, `compare()` requires a ground truth route (`vector<int>`) and experiment conditions containing `noise` and `interval`.

# Metrics
The framework calculates the following metrics:

- **Route Accuracy:** Precision, recall and F1 score.
- **Computational Efficiency:** Execution time, preprocessing time, throughput and speedup.
- **Noise Robustness:** F1 accuracy degradation and execution time under noisy conditions.

# Output
Results are printed directly to the terminal in four ASCII tables:
- Experiment Conditions
- Route Accuracy
- Computational Efficiency
- Noise Robustness

The function returns `std::expected<void, string>`, allowing errors to be handled without exceptions.

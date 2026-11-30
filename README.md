# MapMatchBench
MapMatchBench is an open-source comparison framework written in C++ for a university project about map matching.

# Software Requirements
- A compiler supporting C++23.
- Python and pybind11 (for Python integration).

# How to Run

## C++
Compile and run using:
```bash
g++ -std=c++23 MapMatchBench.cpp -o MapMatchBench
./MapMatchBench
```

## Python
Install pybind11:
```bash
pip install pybind11
```

Compile the Python module:
```bash
g++ -O3 -Wall -shared -std=c++23 -fPIC \
    -DPYTHON_MODULE \
    $(python -m pybind11 --includes) \
    bindings.cpp MapMatchBench.cpp \
    -o mapmatchbench$(python -m sysconfig --extension-suffix)
```

Import the module:
```python
import mapmatchbench as mmb
```

# Python Bindings
MapMatchBench uses pybind11 to expose the `algorithm_result` struct and `compare()` function to Python.

Python lists and dictionaries are automatically converted into their corresponding C++ containers, allowing Python-based map matching algorithms to use the framework directly.

# Input Requirements
The `compare()` function takes four collections of algorithm results: two baseline and two noisy.

Each `algorithm_result` must contain:
- Algorithm name and trajectory ID.
- Matched route containing road segment IDs.
- Execution and preprocessing time.
- Number of GPS observations.

Additionally, `compare()` requires a ground truth route for each trajectory and experiment conditions containing `noise` and `interval`.

# Metrics
- **Route Accuracy:** Precision, recall and F1 score.
- **Computational Efficiency:** Execution time, preprocessing time, throughput and speedup.
- **Noise Robustness:** F1 accuracy degradation and execution time under noisy conditions.

# Output
Results are printed directly to the terminal in four ASCII tables.

Errors are handled through `std::expected` in C++ and `ValueError` exceptions in Python.

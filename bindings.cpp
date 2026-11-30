#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include "MapMatchBench.hpp"

namespace py = pybind11;

PYBIND11_MODULE(mapmatchbench, m) {

    py::class_<algorithm_result>(m, "algorithm_result")
        .def(py::init<>())
        .def_readwrite("algorithm_name", &algorithm_result::algorithm_name)
        .def_readwrite("trajectory_id", &algorithm_result::trajectory_id)
        .def_readwrite("matched_route", &algorithm_result::matched_route)
        .def_readwrite("execution_time", &algorithm_result::execution_time)
        .def_readwrite("preprocessing_time", &algorithm_result::preprocessing_time)
        .def_readwrite("precision", &algorithm_result::precision)
        .def_readwrite("recall", &algorithm_result::recall)
        .def_readwrite("f1", &algorithm_result::f1)
        .def_readwrite("observation_count", &algorithm_result::observation_count)
        .def_readwrite("throughput", &algorithm_result::throughput);

    m.def("compare", [](
        vector<algorithm_result>& result_1,
        vector<algorithm_result>& result_2,
        const unordered_map<int, vector<int>>& ground_truth,
        vector<algorithm_result>& result_1_noisy,
        vector<algorithm_result>& result_2_noisy,
        const unordered_map<string, double>& experiment_conditions
    ) {
        auto result = compare(
            result_1,
            result_2,
            ground_truth,
            result_1_noisy,
            result_2_noisy,
            experiment_conditions
        );

        if (!result.has_value()) {
            throw py::value_error(result.error());
        }
    });
}

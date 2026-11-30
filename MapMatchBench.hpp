
#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <expected>

using namespace std;

typedef struct algorithm_result {
    string algorithm_name;
    int trajectory_id;
    vector<int> matched_route;
    double execution_time;
    double preprocessing_time;
    double precision;
    double recall;
    double f1;
    int observation_count;
    double throughput;
} algorithm_result;

std::expected<void, string> compare(vector<algorithm_result>& result_1, vector<algorithm_result>& result_2, const unordered_map<int, vector<int>>& ground_truth,
                                    vector<algorithm_result>& result_1_noisy, vector<algorithm_result>& result_2_noisy, const unordered_map<string, double>& experiment_conditions
);

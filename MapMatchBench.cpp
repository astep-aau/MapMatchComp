#include <iostream>
#include <string>
#include <vector>
#include <unordered_map>
#include <cmath>
#include <expected>
#include <iomanip>
#include <format>
#include <numeric>
#include <algorithm>
#include <unordered_set>
#include <limits>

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

typedef struct aggregated_result {
    string algorithm_name;
    size_t trajectory_count = 0;
    size_t observation_count = 0;

    double precision = 0;
    double recall = 0;
    double execution_time = 0;
    double preprocessing_time = 0;
    double throughput = 0;
    double total_execution_time = 0;
    double f1 = 0;
    double f1_standard_deviation = 0;
} aggregated_result;

void print_separator(const vector<int>& widths);
void print_row(const vector<string>& values, const vector<int>& widths);
void print_title(const string& title, const vector<int>& widths);
std::expected<void, string> validate_results(const vector<algorithm_result>& results, const unordered_map<int, vector<int>>& ground_truth, const string& label);
void calculate_results(vector<algorithm_result>& results, const unordered_map<int, vector<int>>& ground_truth);
size_t longest_common_sequence(const vector<int>& predicted_route, const vector<int>& ground_truth);
aggregated_result aggregate_results(const vector<algorithm_result> results);
double calculate_accuracy_degradation(const aggregated_result& baseline, const aggregated_result& noisy);
std::expected<void, string> validate_trajectory_correspondance(const vector<algorithm_result>& reference, 
                                                               const vector<algorithm_result>& results);
std::expected<void, string> validate_experiment_conditions(const unordered_map<string, double>& experiment_conditions);

// The route variable should only be of type vector<int> if the road segment IDs are integers, otherswise change
// it to the appropriate type.
// Example: If the IDs are pointers, change it to: 'vector<double> route'.

// also note that it does not have to be 30 m noise. That is just a starting point.
// But change variable names accordingly.

std::expected<void, string> compare(vector<algorithm_result>& result_1, vector<algorithm_result>& result_2, const unordered_map<int, vector<int>>& ground_truth, 
                                    vector<algorithm_result>& result_1_noisy, vector<algorithm_result>& result_2_noisy,  const unordered_map<string, double>& experiment_conditions) { 
    // Validating values of passed variables
    if (auto validation = validate_results(result_1, ground_truth, "Algorithm 1"); !validation)
        return validation;

    if (auto validation = validate_results(result_2, ground_truth, "Algorithm 2"); !validation)
        return validation;

    if (auto validation = validate_results(result_1_noisy, ground_truth, "Algorithm 1 Noisy"); !validation)
        return validation;

    if (auto validation = validate_results(result_2_noisy, ground_truth, "Algorithm 2 Noisy"); !validation)
        return validation;

    if (auto validation = validate_trajectory_correspondance(result_1, result_2); !validation)
        return validation;

    if (auto validation = validate_trajectory_correspondance(result_1, result_1_noisy); !validation)
        return validation;

    if (auto validation = validate_trajectory_correspondance(result_1, result_2_noisy); !validation)
        return validation;

    if (auto validation = validate_experiment_conditions(experiment_conditions); !validation)
        return validation;

    if (ground_truth.empty())
        return std::unexpected("No ground truth provided.");

    for (const auto& [trajectory_id, route] : ground_truth) {
        if (route.empty())
            return std::unexpected("Empty ground truth for trajectory " + to_string(trajectory_id));

        
        for (size_t i = 0; i < route.size(); i++) {
            if (route[i] < 0)
                return std::unexpected("Negative road segment ID in ground truth for trajectory " + to_string(trajectory_id));
        }
    }
    
    if (result_1.front().algorithm_name != result_1_noisy.front().algorithm_name)
        return std::unexpected("Algorithm 1 baseline and noisy results do not match.");

    if (result_2.front().algorithm_name != result_2_noisy.front().algorithm_name)
        return std::unexpected("Algorithm 2 baseline and noisy results do not match.");

    // Following code will implement the calculation of different metrics of route accuracy, computational efficiency, robustness and will MAYBE
    // compare multiple trajectories.
   
    calculate_results(result_1, ground_truth);
    calculate_results(result_2, ground_truth);
    calculate_results(result_1_noisy, ground_truth);
    calculate_results(result_2_noisy, ground_truth);

    aggregated_result aggregated_1 = aggregate_results(result_1);
    aggregated_result aggregated_2 = aggregate_results(result_2);

    aggregated_result aggregated_1_noisy = aggregate_results(result_1_noisy);
    aggregated_result aggregated_2_noisy = aggregate_results(result_2_noisy);

    // Accuracy degradation
    double algorithm_1_accuracy_degradation = calculate_accuracy_degradation(aggregated_1, aggregated_1_noisy);
    double algorithm_2_accuracy_degradation = calculate_accuracy_degradation(aggregated_2, aggregated_2_noisy);

    // Speedup
    double speedup = aggregated_1.total_execution_time / aggregated_2.total_execution_time;

    double speedup_noisy = aggregated_1_noisy.total_execution_time / aggregated_2_noisy.total_execution_time;
 
    // Print of results and comparisons
    auto fmt4 = [](double value) -> string {
        return isfinite(value) ? std::format("{:.4f}", value) : "N/A";
    };

    auto fmt3 = [](double value) -> string {
        return isfinite(value) ? std::format("{:.3f}", value) : "N/A";
    };

    auto fmt2 = [](double value) -> string {
        return isfinite(value) ? std::format("{:.2f}", value) : "N/A";
    };

    auto print_table = [](
        const string& title,
        const vector<int>& widths,
        const vector<vector<string>>& rows
    ) {
        print_title(title, widths);

        for (const auto& row : rows) {
            print_row(row, widths);
            print_separator(widths);
        }

        cout << '\n';
    };

    cout << "\n";
    cout << string(112, '=') << '\n';
    cout << "                                        MAPMATCHBENCH - RESULTS\n";
    cout << string(112, '=') << "\n\n";

    // 1. Experiment conditions
    print_table("EXPERIMENT CONDITIONS", {30, 45}, {
        {"Number of Trajectories",
            to_string(aggregated_1.trajectory_count)},

        {"GPS Noise (m)",
            experiment_conditions.contains("noise")
                ? fmt2(experiment_conditions.at("noise")) : "N/A"},

        {"Sampling Interval (s)",
            experiment_conditions.contains("interval")
                ? fmt2(experiment_conditions.at("interval")) : "N/A"},

        {"Ground Truth Routes",
            to_string(ground_truth.size())}
    });

    // 2. Route accuracy
    print_table("ROUTE ACCURACY", {27, 17, 17, 17, 17}, {
        {"Metric",
            aggregated_1.algorithm_name,
            aggregated_2.algorithm_name,
            aggregated_1.algorithm_name + " Noisy",
            aggregated_2.algorithm_name + " Noisy"},

        {"Mean Precision",
            fmt4(aggregated_1.precision),
            fmt4(aggregated_2.precision),
            fmt4(aggregated_1_noisy.precision),
            fmt4(aggregated_2_noisy.precision)},

        {"Mean Recall",
            fmt4(aggregated_1.recall),
            fmt4(aggregated_2.recall),
            fmt4(aggregated_1_noisy.recall),
            fmt4(aggregated_2_noisy.recall)},

        {"Mean F1 Score",
            fmt4(aggregated_1.f1),
            fmt4(aggregated_2.f1),
            fmt4(aggregated_1_noisy.f1),
            fmt4(aggregated_2_noisy.f1)},

        {"F1 Standard Deviation",
            fmt4(aggregated_1.f1_standard_deviation),
            fmt4(aggregated_2.f1_standard_deviation),
            fmt4(aggregated_1_noisy.f1_standard_deviation),
            fmt4(aggregated_2_noisy.f1_standard_deviation)}
    });

    // 3. Computational efficiency
    print_table("COMPUTATIONAL EFFICIENCY", {30, 17, 17, 22}, {
        {"Metric",
            aggregated_1.algorithm_name,
            aggregated_2.algorithm_name,
            "Unit"},

        {"Mean Execution Time",
            fmt3(aggregated_1.execution_time),
            fmt3(aggregated_2.execution_time),
            "ms"},

        {"Total Execution Time",
            fmt3(aggregated_1.total_execution_time),
            fmt3(aggregated_2.total_execution_time),
            "ms"},

        {"Total Preprocessing Time",
            fmt3(aggregated_1.preprocessing_time),
            fmt3(aggregated_2.preprocessing_time),
            "ms"},

        {"Total GPS Observations",
            to_string(aggregated_1.observation_count),
            to_string(aggregated_2.observation_count),
            "observations"},

        {"Throughput",
            fmt3(aggregated_1.throughput),
            fmt3(aggregated_2.throughput),
            "observations/sec"},

        {"Speedup (Algo 1 / 2)",
            "",
            fmt3(speedup) + "x",
            "ratio"}
    });

    // 4. Noise robustness
    print_table("NOISE ROBUSTNESS", {30, 17, 17, 22}, {
        {"Metric",
            aggregated_1.algorithm_name,
            aggregated_2.algorithm_name,
            "Unit"},

        {"Mean Baseline F1",
            fmt4(aggregated_1.f1),
            fmt4(aggregated_2.f1),
            "score"},

        {"Mean Noisy F1",
            fmt4(aggregated_1_noisy.f1),
            fmt4(aggregated_2_noisy.f1),
            "score"},

        {"Accuracy Degradation",
            fmt2(algorithm_1_accuracy_degradation),
            fmt2(algorithm_2_accuracy_degradation),
            "%"},

        {"Mean Noisy Execution Time",
            fmt3(aggregated_1_noisy.execution_time),
            fmt3(aggregated_2_noisy.execution_time),
            "ms"},

        {"Total Noisy Execution Time",
            fmt3(aggregated_1_noisy.total_execution_time),
            fmt3(aggregated_2_noisy.total_execution_time),
            "ms"},

        {"Noisy Throughput",
            fmt3(aggregated_1_noisy.throughput),
            fmt3(aggregated_2_noisy.throughput),
            "observations/sec"},

        {"Noisy Speedup (Algo 1 / 2)",
            "",
            fmt3(speedup_noisy) + "x",
            "ratio"}
    });

    cout << string(112, '=') << '\n';

    // Successful run.
    return std::expected<void, string>{};
}

void print_separator(const vector<int>& widths) {
    cout << '+';
    for (int width : widths) {
        cout << string(width + 2, '-') << '+';
    }
    cout << '\n';
}

void print_row(const vector<string>& values, const vector<int>& widths) {
    cout << '|';

    for (size_t i = 0; i < widths.size(); ++i) {
        string value = i < values.size() ? values[i] : "";

        if (static_cast<int>(value.size()) > widths[i]) {
            value.resize(widths[i]);
        }

        cout << ' ' << left << setw(widths[i]) << value << " |";
    }

    cout << '\n';
}

void print_title(const string& title, const vector<int>& widths) {
    int total_width = accumulate(widths.begin(), widths.end(), 0)
                    + static_cast<int>(widths.size()) * 3 - 1;

    cout << '+' << string(total_width, '-') << "+\n";
    cout << "| " << left << setw(total_width - 2) << title << " |\n";
    cout << '+' << string(total_width, '-') << "+\n";
}

std::expected<void, string> validate_results(const vector<algorithm_result>& results, const unordered_map<int, vector<int>>& ground_truth, const string& label) {
    if (results.empty())
        return std::unexpected("No results given for " + label);

    const string& algorithm_name = results.front().algorithm_name;
    
    unordered_set<int> trajectory_ids;

    for (size_t i = 0; i < results.size(); i++) {
        const auto& result = results[i];

        if (result.algorithm_name.empty())
            return std::unexpected("Missing algorithm name at index" + to_string(i));

        if (!isfinite(result.execution_time) || result.execution_time <= 0)
            return std::unexpected("Invalid execution time for " + result.algorithm_name);

        if (!isfinite(result.preprocessing_time) || result.preprocessing_time < 0)
            return std::unexpected("No matched route given for " + result.algorithm_name);

        for (size_t j = 0; j < result.matched_route.size(); j++) {
            if (result.matched_route[j] < 0)
                return std::unexpected("Negative road segment ID at index " + to_string(j) + " for " + result.algorithm_name);
        }

        if (result.observation_count <= 0)
            return std::unexpected("Invalid observation count for " + result.algorithm_name);

        if (result.algorithm_name != algorithm_name)
            return std::unexpected("Inconsistent algorithm names in " + label);

        if (result.trajectory_id < 0)
            return std::unexpected("Invalid trajectory ID.");

        if (!ground_truth.contains(result.trajectory_id))
            return std::unexpected("Missing ground truth for trajectory " + to_string(result.trajectory_id));

        if (!trajectory_ids.insert(result.trajectory_id).second)
            return std::unexpected("Duplicate trajectory ID: " + to_string(result.trajectory_id));
    }

    return {};
}

void calculate_results(vector<algorithm_result>& results, const unordered_map<int, vector<int>>& ground_truth) {
    for (auto& result : results) {
        const auto& route = ground_truth.at(result.trajectory_id);
        double correctly_predicted_segments = longest_common_sequence(result.matched_route, route);
        
        // Precision
        result.precision = result.matched_route.empty() ? 0.0 : correctly_predicted_segments / result.matched_route.size();

        // Recall
        result.recall = correctly_predicted_segments / route.size();

        // F1
        if (result.precision + result.recall == 0)
            result.f1 = 0;
        else
            result.f1 = 2 * (result.precision * result.recall) / (result.precision + result.recall);

        // Throughput
        result.throughput = result.observation_count / (result.execution_time / 1000.0);
        }
}

size_t longest_common_sequence(const vector<int>& predicted_route, const vector<int>& ground_truth) {
    size_t n = predicted_route.size();
    size_t m = ground_truth.size();

    vector<vector<size_t>> dp(
        n + 1, vector<size_t>(m + 1, 0)
    );

    for (size_t i = 1; i <= n; i++) {
        for (size_t j = 1; j <= m; j++) {
            if (predicted_route[i - 1] == ground_truth[j - 1]) {
                dp[i][j] = dp[i - 1][j - 1] + 1;
            } else {
                dp[i][j] = max(dp[i - 1][j], dp[i][j - 1]);
            }
        }
    }

    return dp[n][m];
}

aggregated_result aggregate_results(const vector<algorithm_result>& results) {
    aggregated_result aggregated{};

    aggregated.algorithm_name = results.front().algorithm_name;
    aggregated.trajectory_count = results.size();


    for (auto& result : results) {
        aggregated.precision += result.precision;
        aggregated.recall += result.recall;
        aggregated.f1 += result.f1;
        aggregated.total_execution_time += result.execution_time;
        aggregated.preprocessing_time += result.preprocessing_time;
        aggregated.observation_count += result.observation_count;
    }

    aggregated.precision /= results.size();
    aggregated.recall /= results.size();
    aggregated.f1 /= results.size();
    aggregated.execution_time = aggregated.total_execution_time / results.size();

    aggregated.throughput = aggregated.observation_count / (aggregated.total_execution_time / 1000.0);

    double squared_difference_sum = 0;

    for (const auto& result : results) {
        double difference = result.f1 - aggregated.f1;

        squared_difference_sum += difference * difference;
    }

    if (results.size() > 1) {
        aggregated.f1_standard_deviation = sqrt(squared_difference_sum / (results.size() - 1));
    } else {
        aggregated.f1_standard_deviation = numeric_limits<double>::quiet_NaN();
    }

    return aggregated;
}

double calculate_accuracy_degradation(const aggregated_result& baseline, const aggregated_result& noisy) {
    if (baseline.f1 == 0)
        return numeric_limits<double>::quiet_NaN();

    return ((baseline.f1 - noisy.f1) / baseline.f1) * 100;
}

std::expected<void, string> validate_trajectory_correspondance(const vector<algorithm_result>& reference,
                                                               const vector<algorithm_result>& results) {
    if (reference.size() != results.size())
        return std::unexpected("Different numbers of trajectories.");

    unordered_set<int> trajectory_ids;

    for (const auto& result : reference){
        trajectory_ids.insert(result.trajectory_id);
    }

    for (const auto& result : results) {
        if (!trajectory_ids.contains(result.trajectory_id))
            return std::unexpected("Unexpected trajectory ID: " + to_string(result.trajectory_id));
    }

    return {};
}

std::expected<void, string> validate_experiment_conditions(const unordered_map<string, double>& experiment_conditions) {
    if (experiment_conditions.empty())
        return std::unexpected(
            "No experiment conditions provided.");

    if (!experiment_conditions.contains("noise"))
        return std::unexpected(
            "Missing GPS noise condition.");

    if (!experiment_conditions.contains("interval"))
        return std::unexpected(
            "Missing sampling interval condition.");

    for (const auto& [condition, value] : experiment_conditions) {
        if (condition.empty())
            return std::unexpected(
                "Missing experiment condition name.");

        if (!isfinite(value))
            return std::unexpected(
                "Invalid value for experiment condition: " +
                condition);
    }

    if (experiment_conditions.at("noise") < 0)
        return std::unexpected(
            "GPS noise cannot be negative.");

    if (experiment_conditions.at("interval") <= 0)
        return std::unexpected(
            "Sampling interval must be greater than zero.");

    return {};
}

// uncomment main for a test run but obviously not needed for final


int main() {
    unordered_map<int, vector<int>> ground_truth = {
        {1, {1, 2, 3, 4, 5, 6, 7, 8, 9, 10}},
        {2, {11, 12, 13, 14, 15, 16, 17, 18}},
        {3, {21, 22, 23, 24, 25, 26}}
    };

    // ST-Matching baseline results
    vector<algorithm_result> st_matching = {
        {
            .algorithm_name = "ST-Matching",
            .trajectory_id = 1,
            .matched_route = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10},
            .execution_time = 125.5,
            .preprocessing_time = 15.2,
            .observation_count = 100
        },
        {
            .algorithm_name = "ST-Matching",
            .trajectory_id = 2,
            .matched_route = {11, 12, 13, 15, 16, 17, 18},
            .execution_time = 98.4,
            .preprocessing_time = 0,
            .observation_count = 80
        },
        {
            .algorithm_name = "ST-Matching",
            .trajectory_id = 3,
            .matched_route = {21, 22, 23, 99, 25, 26},
            .execution_time = 75.2,
            .preprocessing_time = 0,
            .observation_count = 60
        }
    };

    // FMM baseline results
    vector<algorithm_result> fmm = {
        {
            .algorithm_name = "FMM",
            .trajectory_id = 1,
            .matched_route = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10},
            .execution_time = 42.3,
            .preprocessing_time = 5000.0,
            .observation_count = 100
        },
        {
            .algorithm_name = "FMM",
            .trajectory_id = 2,
            .matched_route = {11, 12, 13, 14, 15, 16, 17, 18},
            .execution_time = 35.1,
            .preprocessing_time = 0,
            .observation_count = 80
        },
        {
            .algorithm_name = "FMM",
            .trajectory_id = 3,
            .matched_route = {21, 22, 23, 25, 26},
            .execution_time = 28.7,
            .preprocessing_time = 0,
            .observation_count = 60
        }
    };

    // ST-Matching noisy results
    vector<algorithm_result> st_noisy = st_matching;

    st_noisy[0].matched_route = {1, 2, 99, 4, 5, 6, 8, 9, 10};
    st_noisy[0].execution_time = 142.6;

    st_noisy[1].matched_route = {11, 99, 13, 15, 17, 18};
    st_noisy[1].execution_time = 112.3;

    st_noisy[2].matched_route = {21, 22, 99, 25, 26};
    st_noisy[2].execution_time = 89.5;

    // FMM noisy results
    vector<algorithm_result> fmm_noisy = fmm;

    fmm_noisy[0].matched_route = {1, 2, 3, 4, 5, 6, 7, 8, 10};
    fmm_noisy[0].execution_time = 49.8;

    fmm_noisy[1].matched_route = {11, 12, 13, 99, 15, 16, 17, 18};
    fmm_noisy[1].execution_time = 40.2;

    fmm_noisy[2].matched_route = {21, 22, 23, 99, 26};
    fmm_noisy[2].execution_time = 32.1;

    // No additional preprocessing required
    for (auto& result : st_noisy)
        result.preprocessing_time = 0;

    for (auto& result : fmm_noisy)
        result.preprocessing_time = 0;

    // Test that trajectory ordering does not matter
    reverse(fmm_noisy.begin(), fmm_noisy.end());

    // Experiment conditions
    unordered_map<string, double> conditions = {
        {"noise", 30.0},
        {"interval", 5.0}
    };

    auto result = compare(
        st_matching,
        fmm,
        ground_truth,
        st_noisy,
        fmm_noisy,
        conditions
    );

    if (!result) {
        cerr << "Comparison failed: " << result.error() << '\n';
        return 1;
    }

    return 0;
} 

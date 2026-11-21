#include <iostream>
#include <string>
#include <vector>
#include <unordered_map>
#include <cmath>
#include <expected>
#include <iomanip>
#include <format>
#include <numeric>

using namespace std;

typedef struct algorithm_result {
    string algorithm_name;
    string trajectory_id;
    vector<int> matched_route;
    double execution_time;
    double preprocessing_time;
    double precision;
    double recall;
    double f1;
    int observation_count;
    double throughput;
} algorithm_result;

void print_separator(const vector<int>& widths);
void print_row(const vector<string>& values, const vector<int>& widths);
void print_title(const string& title, const vector<int>& widths);
std::expected<void, string> compare(algorithm_result result_1, algorithm_result result_2, vector<int> ground_truth, algorithm_result result_1_noisy, 
                                    algorithm_result result_2_noisy, unordered_map<string, double> experiment_conditions);

// The route variable should only be of type vector<int> if the road segment IDs are integers, otherswise change
// it to the appropriate type.
// Example: If the IDs are pointers, change it to: 'vector<double> route'.

// also note that it does not have to be 30 m noise. That is just a starting point.
// But change variable names accordingly.

std::expected<void, string> compare(algorithm_result result_1, algorithm_result result_2, vector<int> ground_truth, algorithm_result result_1_noisy, 
                                    algorithm_result result_2_noisy, unordered_map<string, double> experiment_conditions) { 
    // Validating values of passed variables
    if (result_1.algorithm_name.empty() || result_2.algorithm_name.empty() || result_1_noisy.algorithm_name.empty()
        || result_2_noisy.algorithm_name.empty())
        return std::unexpected("Error getting one or more names of the algorithms that are being compared.");

    if (!isfinite(result_1.execution_time) || !isfinite(result_2.execution_time) || !isfinite(result_1_noisy.execution_time)
        || !isfinite(result_2_noisy.execution_time))
        return std::unexpected("Passed execution times for the algorithms are not numbers or are infinite.");

    if (result_1.matched_route.empty() || result_2.matched_route.empty() || result_1_noisy.matched_route.empty()
        || result_2_noisy.matched_route.empty())
        return std::unexpected("No mathced routes given.");

    for (size_t i = 0; i < result_1.matched_route.size(); i++) {
        if (result_1.matched_route[i] < 0)
        return std::unexpected("Element at index " + to_string(i) + " is negative for " + result_1.algorithm_name + " results.");
    }

    for (size_t i = 0; i < result_2.matched_route.size(); i++) {
        if (result_2.matched_route[i] < 0)
            return std::unexpected("Element at index " + to_string(i) + " is negative for " + result_2.algorithm_name + " results.");
    }

    for (size_t i = 0; i < result_1_noisy.matched_route.size(); i++) {
        if (result_1_noisy.matched_route[i] < 0)
            return std::unexpected("Element at index " + to_string(i) + " is negative for " + result_1_noisy.algorithm_name + "results with noise");
    }

    for (size_t i = 0;  i < result_2_noisy.matched_route.size(); i++) {
        if (result_2_noisy.matched_route[i] < 0)
            return std::unexpected("Element at index " + to_string(i) + " is negative for " + result_2_noisy.algorithm_name + "results with noise");

    }

    // If route is of type vector<double>:
    
    // for (size_t i : route) {
    //     if (!isinfite(route[i]))
    //     return std::unexpected("Element at index " + to_string(i) + " is not a number or infinite");
    //}

    if (result_1.trajectory_id.empty() || result_2.trajectory_id.empty() || result_1_noisy.trajectory_id.empty() 
        || result_2_noisy.trajectory_id.empty()) 
        return std::unexpected("No trajectory IDs have been passed.");

    if (isnan(result_1.preprocessing_time) || isnan(result_2.preprocessing_time) || isnan(result_1.preprocessing_time) || isnan(result_2.preprocessing_time))
       return std::unexpected("Passed preprocessing time values are faulty (NaN)"); 

    if (experiment_conditions.empty())
        return std::unexpected("No experiment conditions have been given.");

    // following validations for experiment conditions can be changed and are just a guess at the conditions we would 
    // need for the tests/comparisons.
    if (experiment_conditions.find("noise") == experiment_conditions.end())
        return std::unexpected("No 'noise' experiment condition. This is needed");

    if (experiment_conditions.find("interval") == experiment_conditions.end())
        return std::unexpected("No 'inteval' experiment condition. This is needed");

    // Following code will implement the calculation of different metrics of route accuracy, computational efficiency, robustness and will MAYBE
    // compare multiple trajectories.
   
    // type double used to account for percentages that are not integers.
    double result_1_correctly_predicted_segments = 0;
    for (size_t i = 0; i < result_1.matched_route.size(); i++) {
        if (result_1.matched_route[i] == ground_truth[i])
            result_1_correctly_predicted_segments++;
    }

    // precision for result 1
    result_1.precision = result_1_correctly_predicted_segments / result_1.matched_route.size();
    
    double result_2_correctly_predicted_segments = 0;
    for (size_t i = 0; i < result_2.matched_route.size(); i++) {
        if (result_2.matched_route[i] == ground_truth[i]) 
            result_2_correctly_predicted_segments++;
    }

    // precision for result 2 
    result_2.precision = result_2_correctly_predicted_segments / result_2.matched_route.size();

    // precision for noisy results
    double result_1_noisy_correctly_predicted_segments = 0;
    for (size_t i = 0; i < result_1_noisy.matched_route.size(); i++) {
        if (result_1_noisy.matched_route[i] == ground_truth[i])
            result_1_noisy_correctly_predicted_segments++;
    }

    // precision for result 1 noisy
    result_1_noisy.precision = result_1_noisy_correctly_predicted_segments / result_1_noisy.matched_route.size();
    
    double result_2_noisy_correctly_predicted_segments = 0;
    for (size_t i = 0; i < result_2_noisy.matched_route.size(); i++) {
        if (result_2_noisy.matched_route[i] == ground_truth[i]) 
            result_2_noisy_correctly_predicted_segments++;
    }

    // precision for result 2 noisy
    result_2_noisy.precision = result_2_noisy_correctly_predicted_segments / result_2_noisy.matched_route.size();


    // Recall for all results
    result_1.recall = result_1_correctly_predicted_segments / ground_truth.size();
    result_2.recall = result_2_correctly_predicted_segments / ground_truth.size();
    result_1_noisy.recall = result_1_noisy_correctly_predicted_segments / ground_truth.size();
    result_2_noisy.recall = result_2_noisy_correctly_predicted_segments / ground_truth.size();


    // F1
    result_1.f1 = 2 * (result_1.precision * result_1.recall) / (result_1.precision + result_1.recall);
    result_2.f1 = 2 * (result_2.precision * result_2.recall) / (result_2.precision + result_2.recall);
    result_1_noisy.f1 = 2 * (result_1_noisy.precision * result_1_noisy.recall) / (result_1_noisy.precision + result_1_noisy.recall);
    result_2_noisy.f1 = 2 * (result_2_noisy.precision * result_2_noisy.recall) / (result_2_noisy.precision + result_2_noisy.recall);

    // Speedup
    double speedup = result_1.execution_time / result_2.execution_time; // Tells how many times faster or slower one algorithm is than the other.
    double speedup_noisy = result_1_noisy.execution_time / result_2_noisy.execution_time;

    // throughput
    result_1.throughput = result_1.observation_count / result_1.execution_time;
    result_2.throughput = result_2.observation_count / result_2.execution_time;
    result_1_noisy.throughput = result_1_noisy.observation_count / result_1_noisy.execution_time;
    result_2_noisy.throughput = result_2_noisy.observation_count / result_2_noisy.execution_time;


    // Accuracy degradation
    double algorithm_1_accuracy_degradation = ((result_1.f1 - result_1_noisy.f1) / result_1.f1) * 100;
    double algorithm_2_accuracy_degradation = ((result_2.f1 - result_2_noisy.f1) / result_2.f1) * 100;
 
    // Print of results and comparisons 
    auto fmt4 = [](double value) {
        return std::format("{:.4f}", value);
    };

    auto fmt3 = [](double value) {
        return std::format("{:.3f}", value);
    };

    auto fmt2 = [](double value) {
        return std::format("{:.2f}", value);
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
    cout << string(91, '=') << '\n';
    cout << "                             MAPMATCHBENCH - RESULTS\n";
    cout << string(91, '=') << "\n\n";

    // 1. Experiment conditions
    print_table("EXPERIMENT CONDITIONS", {28, 48}, {
        {"Trajectory ID", result_1.trajectory_id},
        {"GPS Noise", fmt2(experiment_conditions.at("noise"))},
        {"Sampling Interval", fmt2(experiment_conditions.at("interval"))},
        {"Ground Truth Segments", to_string(ground_truth.size())}
    });

    // 2. Route accuracy
    print_table("ROUTE ACCURACY", {22, 15, 15, 15, 15}, {
        {"Metric", result_1.algorithm_name, result_2.algorithm_name,
         "Algo 1 Noisy", "Algo 2 Noisy"},

        {"Precision", fmt4(result_1.precision), fmt4(result_2.precision),
        fmt4(result_1_noisy.precision), fmt4(result_2_noisy.precision)},

        {"Recall", fmt4(result_1.recall), fmt4(result_2.recall),
        fmt4(result_1_noisy.recall), fmt4(result_2_noisy.recall)},

        {"F1 Score", fmt4(result_1.f1), fmt4(result_2.f1),
        fmt4(result_1_noisy.f1), fmt4(result_2_noisy.f1)}
    });

    // 3. Computational efficiency
    print_table("COMPUTATIONAL EFFICIENCY", {27, 17, 17, 22}, {
        {"Metric", result_1.algorithm_name, result_2.algorithm_name, "Unit"},

        {"Execution Time", fmt3(result_1.execution_time),
     fmt3(result_2.execution_time), "ms"},

        {"Preprocessing Time", fmt3(result_1.preprocessing_time),
        fmt3(result_2.preprocessing_time), "ms"},

        {"Throughput", fmt3(result_1.throughput),
        fmt3(result_2.throughput), "observations/sec"},

        {"Speedup (Algo 1 / 2)", fmt3(speedup) + "x", "", "ratio"}
    });

    // 4. Noise robustness
    print_table("NOISE ROBUSTNESS", {27, 17, 17, 22}, {
        {"Metric", result_1.algorithm_name, result_2.algorithm_name, "Unit"},

        {"Baseline F1", fmt4(result_1.f1),
        fmt4(result_2.f1), "score"},

        {"Noisy F1", fmt4(result_1_noisy.f1),
        fmt4(result_2_noisy.f1), "score"},

        {"Accuracy Degradation", fmt2(algorithm_1_accuracy_degradation),
        fmt2(algorithm_2_accuracy_degradation), "%"},

        {"Noisy Execution Time", fmt3(result_1_noisy.execution_time),
        fmt3(result_2_noisy.execution_time), "ms"},

        {"Noisy Speedup (1 / 2)", fmt3(speedup_noisy) + "x", "", "ratio"}
    });

    cout << string(91, '=') << '\n';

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

/* 
int main() {
   vector<int> ground_truth = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};

    algorithm_result st_matching{};
    st_matching.algorithm_name = "ST-Matching";
    st_matching.trajectory_id = "trajectory_001";
    st_matching.matched_route = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
    st_matching.execution_time = 0.1255;
    st_matching.preprocessing_time = 0.0152;
    st_matching.observation_count = 10;

    algorithm_result fmm{};
    fmm.algorithm_name = "FMM";
    fmm.trajectory_id = "trajectory_001";
    fmm.matched_route = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
    fmm.execution_time = 0.0423;
    fmm.preprocessing_time = 0.0081;
    fmm.observation_count = 10;

    algorithm_result st_noisy = st_matching;
    st_noisy.matched_route = {1, 2, 3, 4, 5, 6, 7, 8, 8, 10};
    st_noisy.execution_time = 0.1426;

    algorithm_result fmm_noisy = fmm;
    fmm_noisy.matched_route = {1, 2, 3, 4, 5, 6, 7, 8, 9, 9};
    fmm_noisy.execution_time = 0.0498;

    unordered_map<string, double> conditions = {
        {"noise", 10.0},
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

*/

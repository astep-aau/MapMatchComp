#include <string>
#include <vector>
#include <unordered_map>
#include <expected>

using namespace std;

typedef struct algorithm_result algorithm_result;


std::expected<void, string> compare(vector<algorithm_result>& result_1, vector<algorithm_result>& result_2, unordered_map<int, vector<int>>& ground_truth, 
                                    vector<algorithm_result>& result_1_noisy, vector<algorithm_result>& result_2_noisy, unordered_map<string, double>& experiment_conditions); 



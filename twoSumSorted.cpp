#include <iostream>
#include <vector>
#include <optional>

using namespace std;

optional<pair<int, int>> twoSumSorted(const std::vector<int>& arr, int target)
{
    int left = 0, right = (int)arr.size() - 1;
    while (left < right)
    {
        int total = arr[left] + arr[right];

        if(total == target)
        {
            return pair{left, right};
        } 
        else if(left < target) 
        {
            left++;         // aumenta un paso del izq
        } 
        else 
        {
            right--;        // aumenta un paso del der
        }
    }
    return nullopt;
}
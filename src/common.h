#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <barrier>
#include <chrono>
#include <condition_variable>
#include <iomanip>
#include <iostream>
#include <limits>
#include <mutex>
#include <random>
#include <semaphore>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>
using namespace std;
using Clock = chrono::steady_clock;
struct Employee {
    string name, position;
    int age;
    long long salary;
};
struct Result {
    long long ageSum = 0, count = 0, maxSalary = -1;
};
int readInt(const string &prompt, int low, int high);
string readText(const string &prompt);
void race();
Result calculate(const vector<Employee> &a, const string &pos,
                 int workers);
void employees();
vector<int> safeSequence(const vector<vector<int>> &allocated,
                         const vector<vector<int>> &maximum,
                         vector<long long> available);
void banker();

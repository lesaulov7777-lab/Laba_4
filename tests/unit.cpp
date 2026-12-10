#define main lab4_program_main
#include "../src/main.cpp"
#undef main
#include <cassert>
#include <numeric>

// Сравнивает реальный результат с простым последовательным эталоном.
void testEmployees() {
    mt19937 gen(26);
    for (int trial = 0; trial < 120; ++trial) {
        vector<Employee> employees;
        int n = 1 + gen() % 80;
        for (int i = 0; i < n; ++i)
            employees.push_back({"name", gen() % 3 ? "engineer" : "doctor", int(gen() % 151), int(gen() % 10000)});
        Result expected;
        for (const auto& e : employees) if (e.position == "engineer") { expected.ageSum += e.age; ++expected.count; }
        if (expected.count) for (const auto& e : employees)
            if (e.position == "engineer" && llabs(e.age * expected.count - expected.ageSum) <= 2 * expected.count)
                expected.maxSalary = max(expected.maxSalary, e.salary);
        for (int workers : {1, 2, 4, 20}) {
            Result result = calculate(employees, "engineer", workers);
            assert(result.count == expected.count && result.ageSum == expected.ageSum && result.maxSalary == expected.maxSalary);
        }
    }
    vector<Employee> edge{{"a","x",18,100}, {"b","x",22,200}};
    assert(calculate(edge,"x",2).maxSalary == 200); // отклонение ровно два года включается
}
// Эталонно перебирает все возможные последовательности завершения процессов.
bool bruteSafe(const vector<vector<int>>& alloc, const vector<vector<int>>& maximum, vector<long long> available, vector<bool> finished, int done) {
    if (done == static_cast<int>(alloc.size())) return true;
    for (size_t i = 0; i < alloc.size(); ++i) if (!finished[i]) {
        bool possible = true;
        for (size_t j = 0; j < available.size(); ++j) if (maximum[i][j] - alloc[i][j] > available[j]) possible = false;
        if (possible) {
            auto next = available; for (size_t j = 0; j < next.size(); ++j) next[j] += alloc[i][j];
            auto nextFinished = finished; nextFinished[i] = true;
            if (bruteSafe(alloc, maximum, next, nextFinished, done + 1)) return true;
        }
    }
    return false;
}
// Проверяет алгоритм на многоресурсных примерах и случайных матрицах.
void testBanker() {
    vector<vector<int>> allocation{{0,1,0},{2,0,0},{3,0,2},{2,1,1},{0,0,2}};
    vector<vector<int>> maximum{{7,5,3},{3,2,2},{9,0,2},{2,2,2},{4,3,3}};
    vector<long long> available{3,3,2};
    auto order = safeSequence(allocation, maximum, available);
    assert(order.size() == allocation.size());
    for (int i : order) for (size_t j = 0; j < available.size(); ++j) {
        assert(maximum[i][j] - allocation[i][j] <= available[j]); available[j] += allocation[i][j];
    }
    mt19937 gen(4);
    for (int trial=0; trial<300; ++trial) {
        int n=1+gen()%6, m=1+gen()%3;
        vector<vector<int>> a(n,vector<int>(m)), x=a; vector<long long> v(m);
        for (auto& t:v) t=gen()%4;
        for (int i=0;i<n;++i) for(int j=0;j<m;++j) { a[i][j]=gen()%4; x[i][j]=a[i][j]+gen()%5; }
        bool reference=bruteSafe(a,x,v,vector<bool>(n,false),0);
        assert((safeSequence(a,x,v).size()==static_cast<size_t>(n))==reference);
    }
}
// Запускает проверки обработки работников и алгоритма банкира.
int main() { testEmployees(); testBanker(); cout << "Пройдены 120 наборов работников и 300 состояний алгоритма банкира.\n"; }

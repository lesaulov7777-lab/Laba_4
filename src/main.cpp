#include <algorithm>
#include <atomic>
#include <barrier>
#include <chrono>
#include <condition_variable>
#include <iomanip>
#include <iostream>
#include <limits>
#include <mutex>
#include <random>
#include <array>
#include <semaphore>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>
using namespace std;
using Clock = chrono::steady_clock;

// Считывает целое число: prompt — подсказка, low и high — допустимые границы.
// Повторяет ввод при ошибке; при завершении ввода выбрасывает исключение.
int readInt(const string& prompt, int low, int high) {
    for (;;) {
        cout << prompt << flush;
        string line; if (!getline(cin, line)) throw runtime_error("Ввод завершён");
        try { size_t pos; long long v = stoll(line, &pos); if (pos == line.size() && v >= low && v <= high) return static_cast<int>(v); } catch (const exception&) {}
        cout << "Ошибка: введите целое число от " << low << " до " << high << ".\n";
    }
}
// Считывает непустую строку целиком, включая пробелы; prompt содержит подсказку.
// При завершении ввода выбрасывает исключение.
string readText(const string& prompt) {
    for (;;) { cout << prompt << flush; string s; if (!getline(cin, s)) throw runtime_error("Ввод завершён"); if (!s.empty()) return s; cout << "Ошибка: строка не должна быть пустой.\n"; }
}
// Реализует блокировку с активным ожиданием.
class SpinLock { atomic_flag flag = ATOMIC_FLAG_INIT; public:
    // Захватывает флаг и активно ждёт, пока его не освободит другой поток.
    void lock() { while (flag.test_and_set(memory_order_acquire)) {} }
    // Освобождает флаг и делает изменения доступными следующему потоку.
    void unlock() { flag.clear(memory_order_release); }
};
// Реализует активное ожидание с добровольной передачей процессора.
class SpinWait { atomic_flag flag = ATOMIC_FLAG_INIT; public:
    // Ждёт освобождения флага, уступая процессор между попытками.
    void lock() { while (flag.test_and_set(memory_order_acquire)) this_thread::yield(); }
    // Освобождает флаг для другого ожидающего потока.
    void unlock() { flag.clear(memory_order_release); }
};
// Реализует монитор на основе мьютекса и условной переменной.
class Monitor { mutex m; condition_variable cv; bool busy = false; public:
    // Ожидает свободного монитора через условную переменную и занимает его.
    void lock() { unique_lock<mutex> l(m); cv.wait(l, [&]{ return !busy; }); busy = true; }
    // Освобождает монитор и уведомляет один из ожидающих потоков.
    void unlock() { { lock_guard<mutex> l(m); busy = false; } cv.notify_one(); }
};
// Запускает n потоков: каждый выполняет rounds увеличений под защитой lock.
// Проверяет итоговый счётчик и возвращает время в миллисекундах.
template<class Lock> double benchmark(Lock& lock, int n, int rounds) {
    long long value = 0; vector<thread> threads; auto start = Clock::now();
    for (int i = 0; i < n; ++i) threads.emplace_back([&]{ for (int j = 0; j < rounds; ++j) { lock.lock(); ++value; lock.unlock(); } });
    for (auto& t : threads) t.join();
    if (value != 1LL * n * rounds) throw runtime_error("Ошибка синхронизации счётчика");
    return chrono::duration<double, milli>(Clock::now() - start).count();
}
// Предоставляет семафору интерфейс lock/unlock.
class SemaphoreLock { binary_semaphore sem{1}; public:
    // Захватывает единственное разрешение двоичного семафора.
    void lock() { sem.acquire(); }
    // Возвращает разрешение и позволяет другому потоку продолжить работу.
    void unlock() { sem.release(); }
};
// Вызывает переданную функцию замера пять раз и возвращает медиану в миллисекундах.
template<class Measure> double medianTime(Measure measure) {
    array<double, 5> times{};
    for (auto& time : times) time = measure();
    sort(times.begin(), times.end());
    return times[times.size() / 2];
}
// Запрашивает число потоков и операций, показывает гонку ASCII-символов,
// затем сравнивает время работы примитивов синхронизации.
void race() {
    int n = readInt("Количество потоков (1–32): ", 1, 32);
    int rounds = readInt("Количество операций на поток (1–1000000): ", 1, 1000000);
    vector<char> symbols(n); mt19937 gen(random_device{}());
    uniform_int_distribution<int> dist(33, 126);
    for (auto& c : symbols) c = static_cast<char>(dist(gen));
    vector<int> delays(n); uniform_int_distribution<int> delay(5, 20);
    for (auto& d : delays) d = delay(gen);
    mutex out; barrier start(n); vector<thread> threads;
    cout << "Гонка: каждый символ проходит 10 шагов; порядок зависит от планировщика.\n";
    for (int i = 0; i < n; ++i) threads.emplace_back([&, i]{
        start.arrive_and_wait();
        for (int step = 1; step <= 10; ++step) {
            this_thread::sleep_for(chrono::milliseconds(delays[i]));
            lock_guard<mutex> l(out);
            cout << "Поток " << i + 1 << ": " << string(step - 1, '.') << symbols[i]
                 << string(10 - step, '.') << " " << step << "/10";
            if (step == 10) cout << " финиш";
            cout << '\n';
        }
    });
    for (auto& t : threads) t.join();
    mutex m; SemaphoreLock sem; SpinLock spin; SpinWait wait; Monitor monitor;
    cout << fixed << setprecision(3) << "Медиана 5 замеров защищённых операций, мс (включает создание потоков):\n";
    cout << "Mutex: " << medianTime([&]{return benchmark(m,n,rounds);})
         << "\nSemaphore: " << medianTime([&]{return benchmark(sem,n,rounds);})
         << "\nSpinLock: " << medianTime([&]{return benchmark(spin,n,rounds);})
         << "\nSpinWait: " << medianTime([&]{return benchmark(wait,n,rounds);})
         << "\nMonitor: " << medianTime([&]{return benchmark(monitor,n,rounds);}) << '\n';
    // Барьер синхронизирует этапы, поэтому его время нельзя сравнивать с блокировками.
    int phases = min(rounds, 10000);
    // Один замер заданного количества фаз барьера, включая создание потоков.
    auto barrierMeasure = [&] {
        barrier b(n); vector<thread> phaseThreads; auto begin = Clock::now();
        for (int i = 0; i < n; ++i) phaseThreads.emplace_back([&]{ for(int j=0;j<phases;++j) b.arrive_and_wait(); });
        for (auto& t : phaseThreads) t.join();
        return chrono::duration<double,milli>(Clock::now()-begin).count();
    };
    cout << "Barrier (" << phases << " фаз, медиана 5 замеров): " << medianTime(barrierMeasure) << " мс\n";
}
struct Employee { string name, position; int age; long long salary; };
struct Result { long long ageSum = 0, count = 0, maxSalary = -1; };
// Ищет сотрудников должности pos в массиве a, используя workers потоков.
// Возвращает сумму возрастов, число совпадений и максимальную подходящую зарплату.
Result calculate(const vector<Employee>& a, const string& pos, int workers) {
    workers = min<int>(workers, max<size_t>(1, a.size())); vector<Result> parts(workers); vector<thread> ts;
    // Выполняет fn для каждого диапазона и ожидает завершения всех потоков.
    auto execute = [&](auto fn) { if(workers == 1) { fn(0); return; } for(int i=0;i<workers;++i) ts.emplace_back(fn,i); for(auto& t:ts)t.join(); ts.clear(); };
    execute([&](int i){ for(size_t j=a.size()*i/workers;j<a.size()*(i+1)/workers;++j) if(a[j].position==pos) { parts[i].ageSum += a[j].age; ++parts[i].count; } });
    Result total; for(const auto& p:parts) { total.ageSum+=p.ageSum; total.count+=p.count; } if(!total.count) return total;
    // Сравнение в целых числах избегает ошибок округления на границе ±2 года.
    execute([&](int i){ for(size_t j=a.size()*i/workers;j<a.size()*(i+1)/workers;++j) if(a[j].position==pos && llabs(1LL*a[j].age*total.count-total.ageSum)<=2*total.count) parts[i].maxSalary=max(parts[i].maxSalary,a[j].salary); });
    for(const auto& p:parts) total.maxSalary=max(total.maxSalary,p.maxSalary); return total;
}
// Запрашивает данные работников и должность, сравнивает результаты и время
// последовательной и параллельной обработки, затем выводит ответ.
void employees() {
    int n=readInt("Количество работников (1–100000): ",1,100000); int workers=readInt("Количество потоков (1–64): ",1,64); vector<Employee> a; a.reserve(n);
    for(int i=0;i<n;++i) { cout << "Работник " << i+1 << ":\n"; auto name=readText("ФИО: "); auto pos=readText("Должность: "); int age=readInt("Возраст (0–150): ",0,150); int salary=readInt("Зарплата (0–1000000000): ",0,1000000000); a.push_back({name,pos,age,salary}); }
    auto pos=readText("Должность для поиска (точное совпадение): "); auto begin=Clock::now(); auto seq=calculate(a,pos,1); auto mid=Clock::now(); auto par=calculate(a,pos,workers); auto end=Clock::now();
    if(seq.ageSum!=par.ageSum || seq.count!=par.count || seq.maxSalary!=par.maxSalary) throw runtime_error("Результаты обработки не совпали");
    cout << fixed << setprecision(3) << "Последовательно: " << chrono::duration<double,micro>(mid-begin).count() << " мкс\nПараллельно: " << chrono::duration<double,micro>(end-mid).count() << " мкс\n";
    if(!par.count) cout << "Работники этой должности не найдены.\n"; else { cout << "Средний возраст: " << double(par.ageSum)/par.count << "\n"; if(par.maxSalary<0) cout << "Нет работников с отклонением возраста не более 2 лет.\n"; else cout << "Максимальная зарплата: " << par.maxSalary << '\n'; }
}
// По матрицам выделенных и максимальных ресурсов и вектору доступных ресурсов
// ищет порядок завершения процессов; неполный результат означает небезопасное состояние.
vector<int> safeSequence(const vector<vector<int>>& allocated, const vector<vector<int>>& maximum, vector<long long> available) {
    int n=static_cast<int>(allocated.size()), m=static_cast<int>(available.size()); vector<bool> finished(n,false); vector<int> order;
    while(true) { bool progress=false; for(int i=0;i<n;++i) { if(finished[i]) continue; bool can=true; for(int j=0;j<m;++j) if(maximum[i][j]-allocated[i][j]>available[j]) can=false; if(can) { for(int j=0;j<m;++j) available[j]+=allocated[i][j]; finished[i]=true; order.push_back(i); progress=true; } } if(!progress) break; }
    return order;
}
// Считывает состояние системы и выводит результат проверки безопасности.
// По желанию пользователя проверяет, можно ли безопасно удовлетворить запрос.
void banker() {
    int n=readInt("Количество процессов (1–50): ",1,50), m=readInt("Количество видов ресурсов (1–20): ",1,20); vector<long long> available(m); vector<vector<int>> alloc(n,vector<int>(m)), maxv(n,vector<int>(m));
    for(int j=0;j<m;++j) available[j]=readInt("Доступно единиц ресурса R"+to_string(j)+": ",0,1000000);
    for(int i=0;i<n;++i) for(int j=0;j<m;++j) { alloc[i][j]=readInt("Выделено P"+to_string(i)+" R"+to_string(j)+": ",0,1000000); maxv[i][j]=readInt("Максимум P"+to_string(i)+" R"+to_string(j)+": ",alloc[i][j],1000000); }
    // Выводит найденную безопасную последовательность и возвращает признак успеха.
    auto print=[&]{ auto seq=safeSequence(alloc,maxv,available); if(seq.size()!=static_cast<size_t>(n)) { cout << "Состояние небезопасное: безопасная последовательность не найдена.\n"; return false; } cout << "Безопасная последовательность:"; for(int i:seq) cout << " P" << i; cout << '\n'; return true; };
    print(); if(!readInt("Проверить запрос? (1 — да, 0 — нет): ",0,1)) return;
    int p=readInt("Номер процесса: ",0,n-1); vector<int> request(m); bool allowed=true;
    for(int j=0;j<m;++j) { request[j]=readInt("Запрос R"+to_string(j)+": ",0,1000000); if(request[j]>maxv[p][j]-alloc[p][j] || request[j]>available[j]) allowed=false; }
    if(!allowed) { cout << "Запрос отклонён: превышена потребность или доступный ресурс.\n"; return; }
    for(int j=0;j<m;++j) { available[j]-=request[j]; alloc[p][j]+=request[j]; }
    if(print()) cout << "Запрос можно удовлетворить.\n"; else cout << "Запрос отклонён: возникло бы небезопасное состояние.\n";
}
// Запускает меню заданий до выбора выхода и сообщает об ошибках выполнения.
int main() { try { for(;;) { cout << "\nЛР4 — многопоточность\n1 — гонка потоков и синхронизация\n2 — работники (вариант 26)\n3 — алгоритм банкира (вариант 1)\n0 — выход\n"; int choice=readInt("Ваш выбор: ",0,3); if(!choice) break; if(choice==1) race(); else if(choice==2) employees(); else banker(); } } catch(const exception& e) { cerr << "Ошибка: " << e.what() << '\n'; return 1; } return 0; }

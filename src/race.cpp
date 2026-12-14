#include "common.h"

// Реализует блокировку с активным ожиданием.
class SpinLock {
    atomic_flag flag = ATOMIC_FLAG_INIT;

  public:
    // Захватывает флаг и активно ждёт, пока его не освободит другой
    // поток.
    void lock() {
        while (flag.test_and_set(memory_order_acquire)) {
        }
    }
    // Освобождает флаг и делает изменения доступными следующему потоку.
    void unlock() {
        flag.clear(memory_order_release);
    }
};
// Реализует активное ожидание с добровольной передачей процессора.
class SpinWait {
    atomic_flag flag = ATOMIC_FLAG_INIT;

  public:
    // Ждёт освобождения флага, уступая процессор между попытками.
    void lock() {
        while (flag.test_and_set(memory_order_acquire))
            this_thread::yield();
    }
    // Освобождает флаг для другого ожидающего потока.
    void unlock() {
        flag.clear(memory_order_release);
    }
};
// Реализует монитор на основе мьютекса и условной переменной.
class Monitor {
    mutex m;
    condition_variable cv;
    bool busy = false;

  public:
    // Ожидает свободного монитора через условную переменную и занимает
    // его.
    void lock() {
        unique_lock<mutex> l(m);
        cv.wait(l, [&] { return !busy; });
        busy = true;
    }
    // Освобождает монитор и уведомляет один из ожидающих потоков.
    void unlock() {
        {
            lock_guard<mutex> l(m);
            busy = false;
        }
        cv.notify_one();
    }
};
// Запускает n потоков: каждый выполняет rounds увеличений под защитой
// lock. Проверяет итоговый счётчик и возвращает время в миллисекундах.
template <class Lock> double benchmark(Lock &lock, int n, int rounds) {
    long long value = 0;
    vector<thread> threads;
    auto start = Clock::now();
    for (int i = 0; i < n; ++i)
        threads.emplace_back([&] {
            for (int j = 0; j < rounds; ++j) {
                lock.lock();
                ++value;
                lock.unlock();
            }
        });
    for (auto &t : threads)
        t.join();
    if (value != 1LL * n * rounds)
        throw runtime_error("Ошибка синхронизации счётчика");
    return chrono::duration<double, milli>(Clock::now() - start)
        .count();
}
// Предоставляет семафору интерфейс lock/unlock.
class SemaphoreLock {
    binary_semaphore sem{1};

  public:
    // Захватывает единственное разрешение двоичного семафора.
    void lock() {
        sem.acquire();
    }
    // Возвращает разрешение и позволяет другому потоку продолжить
    // работу.
    void unlock() {
        sem.release();
    }
};
// Вызывает переданную функцию замера пять раз и возвращает медиану в
// миллисекундах.
template <class Measure> double medianTime(Measure measure) {
    array<double, 5> times{};
    for (auto &time : times)
        time = measure();
    sort(times.begin(), times.end());
    return times[times.size() / 2];
}
// Запрашивает число потоков и операций, показывает гонку
// ASCII-символов, затем сравнивает время работы примитивов
// синхронизации.
void race() {
    int n = readInt("Количество потоков (1–32): ", 1, 32);
    int rounds = readInt(
        "Количество операций на поток (1–1000000): ", 1, 1000000);
    vector<char> symbols(n);
    mt19937 gen(random_device{}());
    uniform_int_distribution<int> dist(33, 126);
    for (auto &c : symbols)
        c = static_cast<char>(dist(gen));
    vector<int> delays(n);
    uniform_int_distribution<int> delay(5, 20);
    for (auto &d : delays)
        d = delay(gen);
    mutex out;
    barrier start(n);
    vector<thread> threads;
    cout << "Гонка: каждый символ проходит 10 шагов; порядок зависит "
            "от планировщика.\n";
    for (int i = 0; i < n; ++i)
        threads.emplace_back([&, i] {
            start.arrive_and_wait();
            for (int step = 1; step <= 10; ++step) {
                this_thread::sleep_for(chrono::milliseconds(delays[i]));
                lock_guard<mutex> l(out);
                cout << "Поток " << i + 1 << ": "
                     << string(step - 1, '.') << symbols[i]
                     << string(10 - step, '.') << " " << step << "/10";
                if (step == 10)
                    cout << " финиш";
                cout << '\n';
            }
        });
    for (auto &t : threads)
        t.join();
    mutex m;
    SemaphoreLock sem;
    SpinLock spin;
    SpinWait wait;
    Monitor monitor;
    cout << fixed << setprecision(3)
         << "Медиана 5 замеров защищённых операций, мс (включает "
            "создание потоков):\n";
    cout << "Mutex: "
         << medianTime([&] { return benchmark(m, n, rounds); })
         << "\nSemaphore: "
         << medianTime([&] { return benchmark(sem, n, rounds); })
         << "\nSpinLock: "
         << medianTime([&] { return benchmark(spin, n, rounds); })
         << "\nSpinWait: "
         << medianTime([&] { return benchmark(wait, n, rounds); })
         << "\nMonitor: "
         << medianTime([&] { return benchmark(monitor, n, rounds); })
         << '\n';
    // Барьер синхронизирует этапы, поэтому его время нельзя сравнивать
    // с блокировками.
    int phases = min(rounds, 10000);
    // Один замер заданного количества фаз барьера, включая создание
    // потоков.
    auto barrierMeasure = [&] {
        barrier b(n);
        vector<thread> phaseThreads;
        auto begin = Clock::now();
        for (int i = 0; i < n; ++i)
            phaseThreads.emplace_back([&] {
                for (int j = 0; j < phases; ++j)
                    b.arrive_and_wait();
            });
        for (auto &t : phaseThreads)
            t.join();
        return chrono::duration<double, milli>(Clock::now() - begin)
            .count();
    };
    cout << "Barrier (" << phases
         << " фаз, медиана 5 замеров): " << medianTime(barrierMeasure)
         << " мс\n";
}

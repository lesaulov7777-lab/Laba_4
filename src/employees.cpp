#include "common.h"

// Ищет сотрудников должности pos в массиве a, используя workers
// потоков. Возвращает сумму возрастов, число совпадений и максимальную
// подходящую зарплату.
Result calculate(const vector<Employee> &a, const string &pos,
                 int workers) {
    workers = min<int>(workers, max<size_t>(1, a.size()));
    vector<Result> parts(workers);
    vector<thread> ts;
    // Выполняет fn для каждого диапазона и ожидает завершения всех
    // потоков.
    auto execute = [&](auto fn) {
        if (workers == 1) {
            fn(0);
            return;
        }
        for (int i = 0; i < workers; ++i)
            ts.emplace_back(fn, i);
        for (auto &t : ts)
            t.join();
        ts.clear();
    };
    execute([&](int i) {
        for (size_t j = a.size() * i / workers;
             j < a.size() * (i + 1) / workers; ++j)
            if (a[j].position == pos) {
                parts[i].ageSum += a[j].age;
                ++parts[i].count;
            }
    });
    Result total;
    for (const auto &p : parts) {
        total.ageSum += p.ageSum;
        total.count += p.count;
    }
    if (!total.count)
        return total;
    // Сравнение в целых числах избегает ошибок округления на границе ±2
    // года.
    execute([&](int i) {
        for (size_t j = a.size() * i / workers;
             j < a.size() * (i + 1) / workers; ++j)
            if (a[j].position == pos &&
                llabs(1LL * a[j].age * total.count - total.ageSum) <=
                    2 * total.count)
                parts[i].maxSalary =
                    max(parts[i].maxSalary, a[j].salary);
    });
    for (const auto &p : parts)
        total.maxSalary = max(total.maxSalary, p.maxSalary);
    return total;
}
// Запрашивает данные работников и должность, сравнивает результаты и
// время последовательной и параллельной обработки, затем выводит ответ.
void employees() {
    int n = readInt("Количество работников (1–100000): ", 1, 100000);
    int workers = readInt("Количество потоков (1–64): ", 1, 64);
    vector<Employee> a;
    a.reserve(n);
    for (int i = 0; i < n; ++i) {
        cout << "Работник " << i + 1 << ":\n";
        auto name = readText("ФИО: ");
        auto pos = readText("Должность: ");
        int age = readInt("Возраст (0–150): ", 0, 150);
        int salary =
            readInt("Зарплата (0–1000000000): ", 0, 1000000000);
        a.push_back({name, pos, age, salary});
    }
    auto pos = readText("Должность для поиска (точное совпадение): ");
    auto begin = Clock::now();
    auto seq = calculate(a, pos, 1);
    auto mid = Clock::now();
    auto par = calculate(a, pos, workers);
    auto end = Clock::now();
    if (seq.ageSum != par.ageSum || seq.count != par.count ||
        seq.maxSalary != par.maxSalary)
        throw runtime_error("Результаты обработки не совпали");
    cout << fixed << setprecision(3) << "Последовательно: "
         << chrono::duration<double, micro>(mid - begin).count()
         << " мкс\nПараллельно: "
         << chrono::duration<double, micro>(end - mid).count()
         << " мкс\n";
    if (!par.count)
        cout << "Работники этой должности не найдены.\n";
    else {
        cout << "Средний возраст: " << double(par.ageSum) / par.count
             << "\n";
        if (par.maxSalary < 0)
            cout << "Нет работников с отклонением возраста не более 2 "
                    "лет.\n";
        else
            cout << "Максимальная зарплата: " << par.maxSalary << '\n';
    }
}

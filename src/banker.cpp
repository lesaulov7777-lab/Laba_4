#include "common.h"

// По матрицам выделенных и максимальных ресурсов и вектору доступных
// ресурсов ищет порядок завершения процессов; неполный результат
// означает небезопасное состояние.
vector<int> safeSequence(const vector<vector<int>> &allocated,
                         const vector<vector<int>> &maximum,
                         vector<long long> available) {
    int n = static_cast<int>(allocated.size()),
        m = static_cast<int>(available.size());
    vector<bool> finished(n, false);
    vector<int> order;
    while (true) {
        bool progress = false;
        for (int i = 0; i < n; ++i) {
            if (finished[i])
                continue;
            bool can = true;
            for (int j = 0; j < m; ++j)
                if (maximum[i][j] - allocated[i][j] > available[j])
                    can = false;
            if (can) {
                for (int j = 0; j < m; ++j)
                    available[j] += allocated[i][j];
                finished[i] = true;
                order.push_back(i);
                progress = true;
            }
        }
        if (!progress)
            break;
    }
    return order;
}
// Считывает состояние системы и выводит результат проверки
// безопасности. По желанию пользователя проверяет, можно ли безопасно
// удовлетворить запрос.
void banker() {
    int n = readInt("Количество процессов (1–50): ", 1, 50),
        m = readInt("Количество видов ресурсов (1–20): ", 1, 20);
    vector<long long> available(m);
    vector<vector<int>> alloc(n, vector<int>(m)),
        maxv(n, vector<int>(m));
    for (int j = 0; j < m; ++j)
        available[j] =
            readInt("Доступно единиц ресурса R" + to_string(j) + ": ",
                    0, 1000000);
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < m; ++j) {
            alloc[i][j] = readInt("Выделено P" + to_string(i) + " R" +
                                      to_string(j) + ": ",
                                  0, 1000000);
            maxv[i][j] = readInt("Максимум P" + to_string(i) + " R" +
                                     to_string(j) + ": ",
                                 alloc[i][j], 1000000);
        }
    // Выводит найденную безопасную последовательность и возвращает
    // признак успеха.
    auto print = [&] {
        auto seq = safeSequence(alloc, maxv, available);
        if (seq.size() != static_cast<size_t>(n)) {
            cout << "Состояние небезопасное: безопасная "
                    "последовательность не найдена.\n";
            return false;
        }
        cout << "Безопасная последовательность:";
        for (int i : seq)
            cout << " P" << i;
        cout << '\n';
        return true;
    };
    print();
    if (!readInt("Проверить запрос? (1 — да, 0 — нет): ", 0, 1))
        return;
    int p = readInt("Номер процесса: ", 0, n - 1);
    vector<int> request(m);
    bool allowed = true;
    for (int j = 0; j < m; ++j) {
        request[j] =
            readInt("Запрос R" + to_string(j) + ": ", 0, 1000000);
        if (request[j] > maxv[p][j] - alloc[p][j] ||
            request[j] > available[j])
            allowed = false;
    }
    if (!allowed) {
        cout << "Запрос отклонён: превышена потребность или доступный "
                "ресурс.\n";
        return;
    }
    for (int j = 0; j < m; ++j) {
        available[j] -= request[j];
        alloc[p][j] += request[j];
    }
    if (print())
        cout << "Запрос можно удовлетворить.\n";
    else
        cout
            << "Запрос отклонён: возникло бы небезопасное состояние.\n";
}

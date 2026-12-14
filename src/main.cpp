#include "common.h"

// Запускает меню заданий до выбора выхода и сообщает об ошибках
// выполнения.
int main() {
    try {
        for (;;) {
            cout << "\nЛР4 — многопоточность\n1 — гонка потоков и "
                    "синхронизация\n2 — работники (вариант 26)\n3 — "
                    "алгоритм банкира (вариант 1)\n0 — выход\n";
            int choice = readInt("Ваш выбор: ", 0, 3);
            if (!choice)
                break;
            if (choice == 1)
                race();
            else if (choice == 2)
                employees();
            else
                banker();
        }
    } catch (const exception &e) {
        cerr << "Ошибка: " << e.what() << '\n';
        return 1;
    }
    return 0;
}

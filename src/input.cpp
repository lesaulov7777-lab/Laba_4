#include "common.h"

// Считывает целое число: prompt — подсказка, low и high — допустимые
// границы. Повторяет ввод при ошибке; при завершении ввода выбрасывает
// исключение.
int readInt(const string &prompt, int low, int high) {
    for (;;) {
        cout << prompt << flush;
        string line;
        if (!getline(cin, line))
            throw runtime_error("Ввод завершён");
        try {
            size_t pos;
            long long v = stoll(line, &pos);
            if (pos == line.size() && v >= low && v <= high)
                return static_cast<int>(v);
        } catch (const exception &) {
        }
        cout << "Ошибка: введите целое число от " << low << " до "
             << high << ".\n";
    }
}
// Считывает непустую строку целиком, включая пробелы; prompt содержит
// подсказку. При завершении ввода выбрасывает исключение.
string readText(const string &prompt) {
    for (;;) {
        cout << prompt << flush;
        string s;
        if (!getline(cin, s))
            throw runtime_error("Ввод завершён");
        if (!s.empty())
            return s;
        cout << "Ошибка: строка не должна быть пустой.\n";
    }
}

import subprocess
from pathlib import Path
binary = Path(__file__).resolve().parents[1] / 'build' / 'lab4'
def run(text):
    """Запускает программу с указанным вводом и возвращает её вывод при успешном завершении."""
    p = subprocess.run([binary], input=text, text=True, capture_output=True, timeout=20)
    assert p.returncode == 0, (p.stdout, p.stderr)
    return p.stdout
out = run('2\n4\n3\nИванов\nИнженер\n20\n100\nПетров\nИнженер\n22\n200\nСидоров\nИнженер\n28\n900\nВасильев\nВрач\n40\n500\nИнженер\n0\n')
assert 'Средний возраст: 23.333' in out and 'Максимальная зарплата: 200' in out
assert 'не совпали' not in out
out = run('2\n1\n2\nИмя\nВрач\n30\n100\nИнженер\n0\n')
assert 'не найдены' in out
out = run('2\n2\n2\nА\nX\n20\n500\nБ\nX\n30\n100\nX\n0\n')
assert 'Нет работников с отклонением' in out
out = run('3\n2\n1\n1\n1\n2\n0\n2\n1\n1\n1\n0\n')
assert 'Безопасная последовательность:' in out and 'небезопасное состояние' in out
out = run('3\n2\n1\n0\n0\n1\n0\n1\n0\n0\n')
assert 'Состояние небезопасное' in out
out = run('1\n2\n100\n0\n')
for x in ('Mutex:', 'Semaphore:', 'SpinLock:', 'SpinWait:', 'Monitor:', 'Barrier'): assert x in out
out = run('ошибка\n0\n')
assert 'Ошибка: введите целое число' in out
out = run('3\n1\n1\n2\n0\n2\n1\n0\n1\n0\n')
assert 'Запрос можно удовлетворить.' in out
out = run('3\n1\n1\n1\n0\n2\n1\n0\n2\n0\n')
assert 'превышена потребность или доступный ресурс' in out
out = run('1\n2\n10\n0\n')
assert out.count('финиш') == 2 and 'Медиана 5 замеров' in out
print('Все проверки пройдены: 10 сценариев интерфейса.')

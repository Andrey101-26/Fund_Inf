# Лабораторная работа №6. GCC и GDB

В `error1.txt`–`error7.txt` записан вывод GCC. В `debag.txt` сохранены команды GDB и их результаты. Цель работы и проверка описаны в [отчёте](report.md).

## Этапы сборки

Запускать команды из `lab-06`.

```powershell
gcc -E main.c -o main.i
gcc -S main.i -o main.s
gcc -c main.s -o main.o
gcc main.o -o lab.exe
```

| № | Что изменить перед запуском | Команда | Как исправить |
|---|---|---|---|
| 1 | Убрать кавычки вокруг `head.h` в `#include` | `gcc -E main.c` | Вернуть кавычки |
| 2 | Временно переименовать `head.h` в `head.h.bak` | `gcc -E main.c` | Вернуть исходное имя |
| 3 | Убрать точку с запятой после `return 0` в `w` | `gcc -S main.c` | Вернуть точку с запятой |
| 4 | Заменить `return 0;` в `w` на `return z;` | `gcc -S main.c` | Вернуть `return 0;` |
| 5 | Получить `main.s` через `gcc -S main.c` и добавить под `main:` строку `no_such_instruction` | `gcc -c main.s` | Убрать строку или заново выполнить `gcc -S main.c` |
| 6 | Получить `main.o` из исправленного файла через `gcc -c main.c` и передать его дважды | `gcc main.o main.o -o lab.exe` | Оставить один `main.o` |
| 7 | Заменить определение `w` строкой `int w(void);`, оставить вызов и выполнить `gcc -c main.c` | `gcc main.o -o lab.exe` | Вернуть тело `w`, заново собрать `main.o` и скомпоновать программу |

## Отладка в терминале

Каждый пример собирается отдельно. `-g` добавляет данные для отладки. `-O0` отключает оптимизацию, чтобы вызовы оставались видны в стеке.

```powershell
gcc -g -O0 recur_1.c -o recur_1.exe
gcc -g -O0 recur_2.c -o recur_2.exe
gcc -g -O0 recur_3.c -o recur_3.exe
gdb ./recur_1.exe
```

Если `gdb` недоступен по имени, можно запустить `gdb.exe` из комплекта CLion по полному пути.

```powershell
& 'C:\Program Files\JetBrains\CLion 2026.2.3.1\bin\gdb\win\x64\bin\gdb.exe' ./recur_1.exe
```

Для второго и третьего примеров выйти из GDB командой `quit` и открыть соответствующий `.exe`.

| Пример | Команды в GDB | Что видно |
|---|---|---|
| Прямая рекурсия | `break main`, `run`, `list`, `step`, `print n`, `next`, `step`, `bt`, `break rec if n == 1`, `continue`, `bt`, `continue` | Функция `rec` вызывает себя с меньшим `n` и заканчивает работу на единице |
| Косвенная рекурсия | `break rec_b if n == 0`, `run`, `bt`, `continue` | В стеке чередуются `rec_a` и `rec_b` |
| Бесконечная рекурсия | `break end`, `run`, `continue`, `continue`, `bt`, `print n`, `set var n = 1`, `print n`, `continue` | Во всех трёх вызовах `n` равно `5`. После изменения `n` в текущем вызове программа завершается |
# Unrolled List

STL-совместимый контейнер `unrolled_list` на C++23.

Проект реализует структуру данных Unrolled Linked List: связный список, где каждый узел хранит массив элементов. Это уменьшает количество аллокаций и улучшает локальность данных по сравнению с обычным linked list.

## Возможности

- шаблонный контейнер `unrolled_list<T, NodeMaxSize, Allocator>`;
- поддержка пользовательского аллокатора;
- двунаправленные итераторы;
- прямой и обратный обход;
- операции:
  - `push_back`;
  - `push_front`;
  - `pop_back`;
  - `pop_front`;
  - `insert`;
  - `erase`;
  - `clear`;
- работа с типами без конструктора по умолчанию;
- проверка exception safety;
- тесты на Google Test.

## Структура

```text
.
├── bin/
│   └── main.cpp
├── lib/
│   └── unrolled_list.h
├── tests/
│   ├── allocator_ut.cpp
│   ├── exception_safety_ut.cpp
│   ├── named_requirements_ut.cpp
│   ├── no_default_constructible_ut.cpp
│   └── simple_ut.cpp
├── CMakeLists.txt
└── README.md
```

## Сборка

```bash
cmake -S . -B build
cmake --build build
```

## Запуск примера

Linux / macOS / WSL:

```bash
./build/bin/unrolled_list
```

Windows PowerShell:

```powershell
.\build\bin\Debug\unrolled_list.exe
```

## Тесты

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## Требования

- C++23;
- CMake 3.12+;
- компилятор с поддержкой C++23.

## Контекст

Проект выполнен как лабораторная работа по предмету "Программирование на C++".
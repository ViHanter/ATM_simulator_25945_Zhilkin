# ATM Simulator

Курсовой проект по дисциплине «Основы объектно-ориентированного программирования»: симулятор банкомата.

## Возможности

- регистрация и вход по логину/паролю;
- регистрация банковских карт;
- вставка карты и проверка PIN-кода;
- пополнение счёта купюрами;
- снятие наличных с подбором купюр;
- история операций;
- сохранение аккаунтов, карт, балансов, кассы банкомата и истории в PostgreSQL.

## Требования

- компилятор с поддержкой C++20;
- CMake 3.20 или новее;
- pkg-config;
- библиотека [FTXUI](https://github.com/ArthurSonzogni/FTXUI);
- PostgreSQL и клиентская библиотека `libpq`;
- запущенный сервер PostgreSQL.

В Arch Linux зависимости можно установить так:

```bash
sudo pacman -S cmake pkgconf ftxui postgresql-libs postgresql
```

В Debian/Ubuntu:

```bash
sudo apt install cmake pkg-config libftxui-dev libpq-dev postgresql
```

## Сборка

```bash
cmake -S . -B build
cmake --build build -j
```

После сборки исполняемый файл находится в `build/atm.out`.

## Настройка базы данных

По умолчанию приложение подключается к PostgreSQL со следующими параметрами:

| Переменная | Значение по умолчанию |
|---|---|
| `ATM_DB_HOST` | `127.0.0.1` |
| `ATM_DB_PORT` | `5432` |
| `ATM_DB_NAME` | `atm_db` |
| `ATM_DB_USER` | `atm` |
| `ATM_DB_PASSWORD` | `atm` |

Пример создания пользователя и базы:

```bash
createuser atm
createdb -O atm atm_db
psql -c "ALTER USER atm WITH PASSWORD 'atm';"
```

Схема таблиц создаётся автоматически при запуске приложения (`Database::ensureSchema()` в `src/db.cpp`). При необходимости параметры подключения можно переопределить переменными окружения:

```bash
export ATM_DB_HOST=127.0.0.1
export ATM_DB_PORT=5432
export ATM_DB_NAME=atm_db
export ATM_DB_USER=atm
export ATM_DB_PASSWORD=atm
```

## Запуск

```bash
./build/atm.out
```

Управление: стрелки — навигация, `Enter` — выбор, `1`–`5` — быстрый выбор пунктов стартового меню.

## Структура проекта

```
src/
├── account.*        аккаунт пользователя и работа с БД
├── atm.*            логика банкомата
├── card.*           банковская карта
├── cash_storage.*   общая модель хранения купюр (Wallet, AtmCashBox)
├── db.*             подключение к PostgreSQL и схема
└── window/          терминальный интерфейс на FTXUI
    ├── app_context.h
    ├── main_screen.*
    └── screens.*
```

`Makefile` оставлен как альтернативный способ сборки, но основной является CMake.

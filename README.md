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

К сожалению, проект изначально разрабатывался под систему Omarchy (готовый дистрибутив Linux на базе Arch Linux), поэтому всех недочетов, связанных со сборкой на Windows, избежать не удалось.

В Arch Linux зависимости можно установить так:

```bash
sudo pacman -S cmake pkgconf ftxui postgresql-libs postgresql
```

В Debian/Ubuntu:

```bash
sudo apt install cmake pkg-config libftxui-dev libpq-dev postgresql
```

В Windows проще всего использовать MSYS2 (терминал **UCRT64**):

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-gcc \
  mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja \
  mingw-w64-ucrt-x86_64-ftxui mingw-w64-ucrt-x86_64-postgresql
```

## Сборка

```bash
cmake -S . -B build
cmake --build build -j
```

После сборки исполняемый файл находится в `build/atm.out` (в Windows — `build/atm.out.exe`).

В Windows сборка через Ninja:

```bash
cmake -S . -B build -G Ninja
cmake --build build -j
./build/atm.out.exe
```

Если каталог `build` уже создавался другим генератором (например, Visual Studio), его нужно удалить и сконфигурировать заново.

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

### PostgreSQL через Docker

Если не хочется устанавливать PostgreSQL вручную, в корне проекта есть `docker-compose.yml` с готовой базой:

```bash
docker compose up -d
```

Параметры совпадают со значениями по умолчанию: `127.0.0.1:5432`, база `atm_db`, пользователь `atm`, пароль `atm`. Схема таблиц создастся автоматически при первом запуске приложения.

Полезные команды:

```bash
docker compose ps          # статус контейнера
docker compose logs -f db  # логи PostgreSQL
docker compose down        # остановить, данные сохраняются
docker compose down -v     # остановить и удалить данные
```

Данные хранятся в томе `atm_pgdata` и переживают перезапуск контейнера и пересборку проекта.

Если порт 5432 уже занят, измените в `docker-compose.yml` строку:

```yaml
ports:
  - "5433:5432"
```

и задайте `ATM_DB_PORT=5433` перед запуском приложения.

## Запуск

```bash
./build/atm.out
```

Управление: стрелки — навигация, `Enter` — выбор, `1`–`5` — быстрый выбор пунктов стартового меню.

## Тесты

В проекте есть отдельная цель `atm_tests` с автоматическими тестами:
функциональные сценарии T-01–T-12 и граничные случаи алгоритма выдачи
купюр (таблица 10 пояснительной записки). Тесты не используют FTXUI,
поэтому для них достаточно `libpq`.

```bash
cmake -S . -B build
cmake --build build --target atm_tests -j
ctest --test-dir build -V
```

Или напрямую:

```bash
./build/tests/atm_tests
```

Тестам нужна та же PostgreSQL, что и приложению. Если база недоступна,
тесты, работающие с БД, помечаются как `[SKIP]`, а проверки алгоритма
всё равно выполняются. Параметры подключения задаются переменными
`ATM_DB_*` (см. раздел выше). Каждый тест создаёт аккаунт с уникальным
именем и удаляет его после завершения.

При сборке через `Makefile`:

```bash
make test
```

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
tests/
└── atm_tests.cpp    автотесты T-01–T-12 и алгоритма выдачи
```

`Makefile` оставлен как альтернативный способ сборки, но основной является CMake.

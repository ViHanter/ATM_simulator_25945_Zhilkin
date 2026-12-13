#pragma once

#include <string>
#include <vector>

#include <libpq-fe.h>

// обёртка над libpq
class Database {
    public:
        // результат запроса: флаг, строки, текст ошибки
        struct Result {
            bool ok = false;
            std::vector<std::vector<std::string>> rows;
            std::string error;

            // пустой ли результат, первое значение первой строки
            bool empty() const { return rows.empty(); }
            std::string scalar() const {
                return (rows.empty() || rows[0].empty()) ? std::string() : rows[0][0];
            }
        };

        Database();
        ~Database();

        // соединение не копируем
        Database(const Database&) = delete;
        Database& operator=(const Database&) = delete;

        // состояние подключения и текст ошибки
        bool ok() const { return conn_ != nullptr && PQstatus(conn_) == CONNECTION_OK; }
        const std::string& error() const { return error_; }

        // выполнение sql, экранирование строки, создание схемы
        Result exec(const std::string& sql);

        std::string quote(const std::string& value);

        bool ensureSchema();

    private:
        // соединение и последняя ошибка
        PGconn* conn_ = nullptr;
        std::string error_;
};

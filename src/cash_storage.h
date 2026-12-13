#pragma once

#include <map>
#include <string>

class Database;

// базовый класс для хранилищ купюр
class CashStorage {
    public:
        virtual ~CashStorage() = default;

        // количество купюр номинала, добавление, изъятие
        int count(int nominal) const;
        void add(int nominal, int cnt);
        bool take(int nominal, int cnt);

        // сумма, список купюр, подбор набора под сумму
        long long total() const;
        std::string list() const;
        bool pick(long long money, std::map<int,int>& out) const;

    protected:
        // проверка допустимости номинала
        virtual bool canAccept(int nominal) const;
        // номинал - количество купюр
        std::map<int,int> bills_;
};

// кошелёк пользователя (выданные купюры)
class Wallet : public CashStorage {
    public:
        Wallet();

        // сброс к начальному набору
        void reset();

        // загрузка и сохранение в бд
        bool dbLoad(Database& db, int account_id);
        bool dbSave(Database& db, int account_id);
};

// касса банкомата
class AtmCashBox : public CashStorage {
    public:
        AtmCashBox();

        // загрузка и сохранение в бд
        bool dbLoad(Database& db);
        bool dbSave(Database& db);

    protected:
        // в кассу принимаются только известные номиналы
        bool canAccept(int nominal) const override;
};

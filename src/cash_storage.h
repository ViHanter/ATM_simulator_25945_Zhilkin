#pragma once

#include <map>
#include <string>

class Database;

class CashStorage {
    public:
        virtual ~CashStorage() = default;

        int count(int nominal) const;
        void add(int nominal, int cnt);
        bool take(int nominal, int cnt);
        long long total() const;
        std::string list() const;
        bool pick(long long money, std::map<int,int>& out) const;

    protected:
        virtual bool canAccept(int nominal) const;
        std::map<int,int> bills_;
};

class Wallet : public CashStorage {
    public:
        Wallet();

        void reset();

        bool dbLoad(Database& db, int account_id);
        bool dbSave(Database& db, int account_id);
};

class AtmCashBox : public CashStorage {
    public:
        AtmCashBox();

        bool dbLoad(Database& db);
        bool dbSave(Database& db);

    protected:
        bool canAccept(int nominal) const override;
};

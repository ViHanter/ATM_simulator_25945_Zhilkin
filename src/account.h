#pragma once

#include <string>
#include <vector>
#include <random>
#include <iostream>
#include <map>
#include "card.h"
#include "cash_storage.h"

class Database;

// структура для истории транзакций
struct TransactionHistoryEntry {
    std::string created_at;
    std::string type;
    std::string card_num;
    long long   amount = 0;
    std::string detail;
};

// класс для аккаунтов пользователей
class Account{
    private:
    // поля: пароль, список кард, имя, зарегестрирован ли,  "кошелек" + id
        std::string password;
        std::map<std::string,Card> card_list;
        std::string name;
        bool registred = false;
        Wallet wallet;
        int db_id_ = -1;
    
    public:
        Account();
        
        // регистрация аккаунта, карты
        void regAccount(
            const std::string& name_,
            const std::string& password_);
        Card regNewCard(BankName Bankname_,std::string& data_ ,std::string& pincode_);
            
        // прикрепление карты
        void addCard(Card& card);

        // вывод инфо
        void printInfo();

        // проверка пароля, регистрации
        bool checkPassword(const std::string& pass) const { return password == pass; }
        bool isRegistred(){return registred;}
        bool isCard_listNull() {return card_list.size() == 0;}

        
        // работа с бд (psql)
        bool dbRegister(Database& db, const std::string& name_, const std::string& password_);
        bool dbLogin(Database& db, const std::string& name_, const std::string& password_);
        bool dbAddCard(Database& db, const Card& card);
        bool dbUpdateBalance(Database& db, const std::string& card_num, long long balance);
        bool dbLoadMoneyBag(Database& db);
        bool dbSaveMoneyBag(Database& db);
        bool dbAddTransaction(Database& db, const std::string& card_num,
            const std::string& type, long long amount,
            const std::string& detail);
        // геттеры

        std::vector<TransactionHistoryEntry> getTransactionHistory(Database& db);
        std::string GetName();
        std::string getCard_list();
        const std::map<std::string,Card>& getCard_map();
        Card& getCard(const std::string& card_num) { return card_list.at(card_num); }
        Wallet& getWallet() { return wallet; }
        const Wallet& getWallet() const { return wallet; }
            
        void reset();
};

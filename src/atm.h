#pragma once

#include "card.h"
#include "account.h"
#include "cash_storage.h"
#include <string>
#include <iostream>
#include <map>
#include <random>

enum class WithdrawResult {
    Success,
    NoCard,
    InvalidAmount,
    NotEnoughBalance,
    NotEnoughCash
};

std::string withdrawResultText(WithdrawResult result);

class Database;

// основной класс банкомата
class ATM {
    private:
        // залогиненный аккаунт
        Account* account = nullptr; 
        // вставленная карточка
        Card* card = nullptr;
        // купюры в банкомате
        AtmCashBox cashbox;

        // мапы для транзакций
        std::map<int,int> transaction_map;
        std::map<int,int> transaction_error_map;
        std::map<int,int> dispensed_map;
    public:
        ATM();

        // логин, вставка/забирание карты
        int insertCard(Card& card_, const std::string& pin_code_);
        void log(Account& account_, const std::string& pass);
        void eraseCard();

        // проверки
        bool checkCardInsert() const {return card != nullptr;}
        bool isLogged();

        // геттеры
        long long getBalance();
        void getCard(Card &card_);
        std::string getStatus();

        // пополнение
        long long put_money_transaction(int type_money);
        void clear_transaction_map() {transaction_map.clear();}
        int get_banknote_cnt(int type_money);
        long long topup_account_transaction();
        void get_rejected_banknotes(std::string& rejected);

        // снятие
        bool can_withdraw(long long money);
        WithdrawResult withdrew_transaction(long long money);
        void get_dispensed_banknotes(std::string& dispensed);

        // работа с бд
        bool dbLoadMoneyBag(Database& db);
        bool dbSaveMoneyBag(Database& db);
};
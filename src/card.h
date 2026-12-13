#pragma once

#include <string>
#include <random>
#include <format>

// банки-эмитенты, по ним выбирается префикс номера карты
enum class BankName {
    RofloBank,
    SbeerBank,
    Tankoff,
    MusorBank
};

// класс банковской карты
class Card {
    private:
    // поля: номер карты, банк, баланс, пин-код, cvv, срок действия, зарегистрирована ли
        std::string card_num;
        std::string bank_name;
        long long balance = 0;
        std::string pin_code;
        std::string cvv;
        std::string data;
        bool isRegistered = false;

        // случайные числа для номера карты и cvv
        static std::mt19937& rng();
        static std::string generateDigits(int digitsCnt);

        // доступ к приватным полям из аккаунта
        friend class Account;

        // восстановление карты из бд
        void restore(const std::string& card_num_,
                     const std::string& bank_name_,
                     const std::string& cvv_,
                     const std::string& data_,
                     long long          balance_,
                     const std::string& pin_code_);
    public:
        // регистрация карты
        void regCard(BankName           bank_,
                     const std::string& data_,
                     const std::string& pin_code_);

        // геттеры
        const std::string& getCardNum() const { return card_num; }
        std::string getBankName() const {return bank_name;}
        const std::string& getPin() const { return pin_code; }
        const std::string& getCVV() const { return cvv; }
        const std::string& getData() const { return data; }
        bool registered() const { return isRegistered; }

        // проверка баланса, пин-кода
        long long chekBalance() const {return balance;}

        bool checkPin(const std::string& input) const { return input == pin_code; }

        // пополнение, инфо, снятие
        int push_request_tupup(long long money);
        std::string getCardInfo() const;
        void withdrew(long long money);
};

#include "card.h"

// генератор случайных чисел
std::mt19937& Card::rng() {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    return gen;
}

// строка из случайных цифр
std::string Card::generateDigits(int digitsCnt) {
    std::string result;
    std::uniform_int_distribution<int> dist_num(0, 9);
    for (int i = 0; i < digitsCnt; ++i)
        result += std::to_string(dist_num(rng()));
    return result;
}

// регистрация карты: префикс банка + 6 случайных цифр
void Card::regCard(BankName           bank_,
                   const std::string& data_,
                   const std::string& pin_code_)
{
    if (isRegistered) return;

    switch (bank_) {
        case BankName::RofloBank:
            bank_name = "RofloBank";
            card_num = "6767";
            break;
        case BankName::SbeerBank:
            bank_name = "SbeerBank";
            card_num = "9999";
            break;
        case BankName::Tankoff:
            bank_name = "Tankoff";
            card_num = "1444";
            break;
        case BankName::MusorBank:
            bank_name = "MusorBank";
            card_num = "7777";
            break;
    }

    card_num += generateDigits(6);
    data      = data_;
    cvv       = generateDigits(3);
    pin_code  = pin_code_;
    isRegistered = true;
    balance = 0;
}

// восстановление карты из бд
void Card::restore(const std::string& card_num_,
                   const std::string& bank_name_,
                   const std::string& cvv_,
                   const std::string& data_,
                   long long          balance_,
                   const std::string& pin_code_)
{
    card_num     = card_num_;
    bank_name    = bank_name_;
    cvv          = cvv_;
    data         = data_;
    balance      = balance_;
    pin_code     = pin_code_;
    isRegistered = true;
}

// инфа о карте
std::string Card::getCardInfo() const {
    if (!isRegistered) return "Not registered.";
    std::string result = card_num + " | " + data + " | " + cvv;
    return result;
}

// пополнение баланса
int Card::push_request_tupup(long long money){
    //TODO: мб шанс ошибки пополнения
    balance += money;
    return 0;
}

// снятие, если денег хватает
void Card::withdrew(long long money){
    if (money > 0 && money <= balance) {
        balance -= money;
    }
}

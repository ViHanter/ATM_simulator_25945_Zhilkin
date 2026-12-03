#include "atm.h"
#include "db.h"

ATM::ATM(){}

int ATM::insertCard(Card& card_, const std::string& pin_code_){
    if (!card_.registered()) {return 2;}
    if (!card_.checkPin(pin_code_)) {return 1;}

    if (card) eraseCard();

    card = &card_;
    return 0;
}
void ATM::eraseCard(){
    card = nullptr;
}

long long ATM::getBalance(){
    if (!card) {return -1;}

    return card->chekBalance();
}

void ATM::getCard(Card& card_){
    if (card) card_ = *card;
}

void ATM::log(Account& account_,const std::string& pass){
    if (account_.checkPassword(pass)) {
        account = &account_;
    }
}

bool ATM::isLogged(){
    return account != nullptr && account->isRegistred();
}

std::string ATM::getStatus(){
    std::string account_name = account ? account->GetName() : "неавторизован";
    std::string result = "Account: " + account_name + '\n';
    if (card) {
        result += "Card: " + card->getCardNum() + '\n' + "isCardInsert: True";
    } else result += "isCardInsert: False";

    return result;
}
long long ATM::put_money_transaction(int type_money){
    // купюра вставлена в приёмник, но ещё не проверена
    transaction_map[type_money]++;
    return type_money;
}

long long ATM::topup_account_transaction(){
    if (!card) return 0;

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> roll_luck(1, 100);
    long long accepted = 0;

    for (const auto&[type,cnt] : transaction_map){
        if (account) account->getWallet().take(type, cnt);
        for (int i = 0; i < cnt; ++i){
            if (roll_luck(gen) < 6){
                transaction_error_map[type] += 1;
                if (account) account->getWallet().add(type, 1);
            } else {
                accepted += type;
                cashbox.add(type, 1);
            }
        }
    }
    transaction_map.clear();

    if (accepted > 0) card->push_request_tupup(accepted);
    return accepted;
}
void ATM::get_rejected_banknotes(std::string& rejected){
    for (auto[type,cnt] : transaction_error_map){
        rejected += std::to_string(type) + "x" + std::to_string(cnt) + ' ';
    }
    transaction_error_map.clear();
}


int ATM::get_banknote_cnt(int type_money){
    return transaction_map[type_money];
}

bool ATM::can_withdraw(long long money){
    std::map<int,int> tmp;
    return cashbox.pick(money, tmp);
}

WithdrawResult ATM::withdrew_transaction(long long money){
    if (!card) return WithdrawResult::NoCard;

    if (money <= 0 || money % 50 != 0) return WithdrawResult::InvalidAmount;
    if (card->chekBalance() < money) return WithdrawResult::NotEnoughBalance;

    std::map<int,int> notes;
    if (!cashbox.pick(money, notes)) return WithdrawResult::NotEnoughCash;

    for (const auto&[type,cnt] : notes){
        cashbox.take(type, cnt);
        if (account) account->getWallet().add(type, cnt);
    }

    card->withdrew(money);
    dispensed_map = notes;
    return WithdrawResult::Success;
}

void ATM::get_dispensed_banknotes(std::string& dispensed){
    for (const auto&[type,cnt] : dispensed_map){
        dispensed += std::to_string(type) + "x" + std::to_string(cnt) + ' ';
    }
    dispensed_map.clear();
}

bool ATM::dbLoadMoneyBag(Database& db){
    return cashbox.dbLoad(db);
}

bool ATM::dbSaveMoneyBag(Database& db){
    return cashbox.dbSave(db);
}

std::string withdrawResultText(WithdrawResult result){
    switch (result){
        case WithdrawResult::Success:
            return "Успешно";
        case WithdrawResult::NoCard:
            return "Карта не вставлена.";
        case WithdrawResult::InvalidAmount:
            return "Некорректная сумма (кратно 50).";
        case WithdrawResult::NotEnoughBalance:
            return "Недостаточно средств на карте.";
        case WithdrawResult::NotEnoughCash:
            return "В банкомате нет нужных купюр.";
    }
    return "Неизвестная ошибка.";
}
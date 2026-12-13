#include "cash_storage.h"

#include <vector>

#include "db.h"

// количество купюр данного номинала
int CashStorage::count(int nominal) const {
    auto it = bills_.find(nominal);
    return it == bills_.end() ? 0 : it->second;
}

// добавление купюр
void CashStorage::add(int nominal, int cnt) {
    if (cnt <= 0) return;
    if (!canAccept(nominal)) return;
    bills_[nominal] += cnt;
}

// изъятие купюр, если хватает
bool CashStorage::take(int nominal, int cnt) {
    if (cnt <= 0) return false;
    int current = count(nominal);
    if (current < cnt) return false;
    bills_[nominal] = current - cnt;
    return true;
}

// общая сумма
long long CashStorage::total() const {
    long long result = 0;
    for (const auto& [nominal, cnt] : bills_) {
        result += 1LL * nominal * cnt;
    }
    return result;
}

// список купюр строкой
std::string CashStorage::list() const {
    std::string result;
    for (const auto& [nominal, cnt] : bills_) {
        if (cnt > 0) result += std::to_string(nominal) + "x" + std::to_string(cnt) + " ";
    }
    if (result.empty()) result = "нет купюр";
    return result;
}

// подбор набора купюр под сумму (динамическое программирование)
bool CashStorage::pick(long long money, std::map<int,int>& out) const {
    out.clear();

    if (money <= 0 || money % 50 != 0) return false;
    if (money > total()) return false;

    std::vector<bool> can(static_cast<size_t>(money + 1), false);
    std::vector<long long> from(static_cast<size_t>(money + 1), -1);
    std::vector<int> bill(static_cast<size_t>(money + 1), -1);
    can[0] = true;

    for (auto it = bills_.rbegin(); it != bills_.rend(); ++it) {
        const auto& [nominal, avail] = *it;
        std::vector<int> used(static_cast<size_t>(money + 1), 0);
        for (long long sum = nominal; sum <= money; ++sum) {
            size_t idx = static_cast<size_t>(sum);
            size_t prev = static_cast<size_t>(sum - nominal);
            if (can[idx] || !can[prev]) continue;
            if (used[prev] >= avail) continue;

            can[idx] = true;
            used[idx] = used[prev] + 1;
            from[idx] = sum - nominal;
            bill[idx] = nominal;
        }
    }

    if (!can[static_cast<size_t>(money)]) return false;

    for (long long sum = money; sum > 0; sum = from[static_cast<size_t>(sum)]) {
        out[bill[static_cast<size_t>(sum)]]++;
    }

    for (const auto& [nominal, cnt] : out) {
        if (cnt > count(nominal)) {
            out.clear();
            return false;
        }
    }
    return true;
}

// по умолчанию любой положительный номинал
bool CashStorage::canAccept(int nominal) const {
    return nominal > 0;
}

// кошелёк: стартовый набор
Wallet::Wallet() {
    reset();
}

// сброс кошелька
void Wallet::reset() {
    bills_.clear();
    bills_[50] = 5;
    bills_[100] = 5;
    bills_[200] = 5;
    bills_[500] = 5;
    bills_[1000] = 5;
    bills_[2000] = 5;
    bills_[5000] = 5;
}

// загрузка кошелька из бд
bool Wallet::dbLoad(Database& db, int account_id) {
    if (!db.ok() || account_id < 0) return false;

    Database::Result res = db.exec(
        "SELECT nominal, count FROM money_bag WHERE account_id = "
        + std::to_string(account_id) + ";");

    if (!res.ok) return false;
    if (res.empty()) return dbSave(db, account_id);

    for (const auto& row : res.rows) {
        bills_[std::stoi(row[0])] = std::stoi(row[1]);
    }
    return true;
}

// сохранение кошелька в бд
bool Wallet::dbSave(Database& db, int account_id) {
    if (!db.ok() || account_id < 0) return false;

    std::string sql = "INSERT INTO money_bag(account_id, nominal, count) VALUES ";
    size_t i = 0;
    for (const auto& [nominal, cnt] : bills_) {
        if (i++) sql += ", ";
        sql += "(" + std::to_string(account_id) + ", "
             + std::to_string(nominal) + ", " + std::to_string(cnt) + ")";
    }
    sql += " ON CONFLICT (account_id, nominal) DO UPDATE SET count = EXCLUDED.count;";

    return db.exec(sql).ok;
}

// касса: стартовый запас
AtmCashBox::AtmCashBox() {
    bills_[50] = 500;
    bills_[100] = 500;
    bills_[200] = 500;
    bills_[500] = 500;
    bills_[1000] = 500;
    bills_[2000] = 500;
    bills_[5000] = 500;
}

// загрузка кассы из бд
bool AtmCashBox::dbLoad(Database& db) {
    if (!db.ok()) return false;

    Database::Result res = db.exec("SELECT nominal, count FROM atm_money_bag;");
    if (!res.ok) return false;
    if (res.empty()) return dbSave(db);

    for (const auto& row : res.rows) {
        bills_[std::stoi(row[0])] = std::stoi(row[1]);
    }
    return true;
}

// сохранение кассы в бд
bool AtmCashBox::dbSave(Database& db) {
    if (!db.ok()) return false;

    std::string sql = "INSERT INTO atm_money_bag(nominal, count) VALUES ";
    size_t i = 0;
    for (const auto& [nominal, cnt] : bills_) {
        if (i++) sql += ", ";
        sql += "(" + std::to_string(nominal) + ", " + std::to_string(cnt) + ")";
    }
    sql += " ON CONFLICT (nominal) DO UPDATE SET count = EXCLUDED.count;";

    return db.exec(sql).ok;
}

// в кассе только известные номиналы
bool AtmCashBox::canAccept(int nominal) const {
    return bills_.find(nominal) != bills_.end();
}

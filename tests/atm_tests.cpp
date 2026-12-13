// Автоматические тесты симулятора банкомата.
//
// Покрывают функциональные сценарии T-01–T-12 (таблица 9 пояснительной
// записки) и граничные случаи алгоритма выдачи купюр (таблица 10).
//
// Сборка: cmake --build build --target atm_tests
// Запуск:  ctest --test-dir build -V   или   ./build/atm_tests
//
// Тесты, которым нужна PostgreSQL, пропускаются, если база недоступна.
// Параметры подключения берутся из переменных ATM_DB_* (см. src/db.cpp).
// Все тестовые аккаунты создаются с уникальными именами и удаляются после
// завершения теста (ON DELETE CASCADE очищает карты, кошелёк и историю).

#include <chrono>
#include <cstddef>
#include <exception>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "account.h"
#include "atm.h"
#include "card.h"
#include "cash_storage.h"
#include "db.h"

namespace {

// ------------------------------------------------------------------
// Минимальный тестовый каркас: CHECK / REQUIRE / SKIP
// ------------------------------------------------------------------

struct SkipTest : std::runtime_error {
    using std::runtime_error::runtime_error;
};

struct TestFailure : std::runtime_error {
    using std::runtime_error::runtime_error;
};

std::string g_current;            // ID и название текущего теста
int g_checks = 0;                 // всего проверок
int g_failures = 0;               // всего проваленных проверок
std::vector<std::string> g_messages;  // сообщения текущего теста

void checkImpl(bool ok, const std::string& text, const char* file, int line,
               bool fatal) {
    ++g_checks;
    if (ok) return;
    ++g_failures;
    std::string message = g_current + ": " + text + " (" + file + ":" +
                          std::to_string(line) + ")";
    g_messages.push_back(message);
    if (fatal) throw TestFailure(message);
}

template <typename Actual, typename Expected>
void checkEqImpl(const Actual& actual, const Expected& expected,
                 const char* expression, const char* file, int line) {
    ++g_checks;
    if (actual == expected) return;
    ++g_failures;
    std::ostringstream out;
    out << expression << " == " << expected << ", получено: " << actual;
    g_messages.push_back(g_current + ": " + out.str() + " (" + file + ":" +
                         std::to_string(line) + ")");
}

void failImpl(const std::string& text, const char* file, int line) {
    checkImpl(false, text, file, line, true);
}

// CHECK фиксирует ошибку и продолжает тест.
#define CHECK(condition) \
    checkImpl((condition), #condition, __FILE__, __LINE__, false)

// REQUIRE фиксирует ошибку и прерывает тест.
#define REQUIRE(condition) \
    checkImpl((condition), #condition, __FILE__, __LINE__, true)

#define CHECK_EQ(actual, expected) \
    checkEqImpl((actual), (expected), #actual, __FILE__, __LINE__)

#define FAIL(message) failImpl((message), __FILE__, __LINE__)

// SKIP прерывает тест, если для него нет окружения (например, нет БД).
#define SKIP(message) throw SkipTest(message)

// ------------------------------------------------------------------
// Подключение к PostgreSQL
// ------------------------------------------------------------------

std::unique_ptr<Database>& sharedDb() {
    static std::unique_ptr<Database> instance;
    return instance;
}

// Возвращает готовое соединение или пропускает тест, если БД недоступна.
Database& requireDb() {
    static bool checked = false;
    static std::string error;

    if (!checked) {
        checked = true;
        auto db = std::make_unique<Database>();
        if (!db->ok()) {
            error = "нет соединения";
            if (!db->error().empty()) error += ": " + db->error();
        } else if (!db->ensureSchema()) {
            error = "не удалось создать схему";
            if (!db->error().empty()) error += ": " + db->error();
        } else {
            sharedDb() = std::move(db);
        }
    }

    if (!sharedDb()) {
        SKIP("PostgreSQL недоступен (" + error + ")");
    }
    return *sharedDb();
}

std::string uniqueName(const std::string& prefix) {
    static int counter = 0;
    const long long stamp =
        std::chrono::high_resolution_clock::now().time_since_epoch().count();
    return "test_" + prefix + "_" + std::to_string(stamp) + "_" +
           std::to_string(++counter);
}

// Удаляет тестовый аккаунт вместе со связанными строками.
struct AccountCleanup {
    Database& db;
    std::string name;

    ~AccountCleanup() {
        db.exec("DELETE FROM accounts WHERE name = " + db.quote(name) + ";");
    }
};

// Аккаунт с зарегистрированной картой для сценариев работы с банкоматом.
class TestAccount {
public:
    static constexpr const char* kPassword = "test-pass";
    static constexpr const char* kPin = "4321";

    TestAccount(Database& db, const std::string& prefix)
        : db_(db),
          name_(uniqueName(prefix)),
          guard_{db_, name_} {
        REQUIRE(account_.dbRegister(db_, name_, kPassword));
        registerCard();
        account_.addCard(card_);
    }

    Database& db() { return db_; }
    const std::string& name() const { return name_; }
    Account& account() { return account_; }
    Card& card() { return card_; }

private:
    // Создаётся до регистрации, поэтому сработает и при исключении.
    struct Guard {
        Database& db;
        std::string name;

        ~Guard() {
            db.exec("DELETE FROM accounts WHERE name = " + db.quote(name) + ";");
        }
    };

    void registerCard() {
        // card_num содержит случайные цифры, поэтому возможна коллизия
        // с уже существующей картой — пробуем несколько раз.
        for (int attempt = 0; attempt < 5; ++attempt) {
            std::string data = "12/30";
            std::string pin = kPin;
            Card candidate = account_.regNewCard(BankName::RofloBank, data, pin);
            if (account_.dbAddCard(db_, candidate)) {
                card_ = candidate;
                return;
            }
        }
        FAIL("не удалось зарегистрировать карту: номер занят");
    }

    Database& db_;
    std::string name_;
    Guard guard_;
    Account account_;
    Card card_;
};

void loginAndInsert(ATM& atm, TestAccount& fixture) {
    atm.log(fixture.account(), TestAccount::kPassword);
    REQUIRE(atm.isLogged());
    CHECK_EQ(atm.insertCard(fixture.card(), TestAccount::kPin), 0);
    REQUIRE(atm.checkCardInsert());
}

// ------------------------------------------------------------------
// T-01 – T-12: функциональные тесты (таблица 9)
// ------------------------------------------------------------------

// T-01: регистрация нового логина.
void testT01() {
    Database& db = requireDb();
    const std::string name = uniqueName("reg");
    AccountCleanup cleanup{db, name};

    Account account;
    CHECK(account.dbRegister(db, name, "secret"));
    CHECK(account.isRegistred());
    CHECK_EQ(account.GetName(), name);
}

// T-02: повторная регистрация того же логина отклоняется.
void testT02() {
    Database& db = requireDb();
    const std::string name = uniqueName("dup");
    AccountCleanup cleanup{db, name};

    Account first;
    REQUIRE(first.dbRegister(db, name, "secret"));

    Account second;
    CHECK(!second.dbRegister(db, name, "other"));
    CHECK(!second.isRegistred());
}

// T-03: вход с неверным паролем отклоняется.
void testT03() {
    Database& db = requireDb();
    const std::string name = uniqueName("login");
    AccountCleanup cleanup{db, name};

    Account owner;
    REQUIRE(owner.dbRegister(db, name, "correct-pass"));

    Account login;
    CHECK(!login.dbLogin(db, name, "wrong-pass"));
    CHECK(!login.isRegistred());

    CHECK(login.dbLogin(db, name, "correct-pass"));
    CHECK(login.isRegistred());
    CHECK_EQ(login.GetName(), name);
}

// T-04: регистрация карты и её загрузка при следующем входе.
void testT04() {
    Database& db = requireDb();
    const std::string name = uniqueName("card");
    AccountCleanup cleanup{db, name};

    Account owner;
    REQUIRE(owner.dbRegister(db, name, "secret"));

    const std::string data = "09/31";
    const std::string pin = "2468";

    Card card;
    bool added = false;
    for (int attempt = 0; attempt < 5 && !added; ++attempt) {
        std::string card_data = data;
        std::string card_pin = pin;
        card = owner.regNewCard(BankName::Tankoff, card_data, card_pin);
        added = owner.dbAddCard(db, card);
    }

    REQUIRE(added);
    CHECK(card.registered());
    CHECK_EQ(card.getBankName(), std::string("Tankoff"));
    CHECK_EQ(card.getCardNum().size(), static_cast<std::size_t>(10));
    CHECK_EQ(card.getPin(), pin);
    CHECK_EQ(card.chekBalance(), 0LL);

    Account loaded;
    REQUIRE(loaded.dbLogin(db, name, "secret"));
    const auto& cards = loaded.getCard_map();
    CHECK_EQ(cards.count(card.getCardNum()), static_cast<std::size_t>(1));
    if (cards.count(card.getCardNum()) == 1) {
        const Card& restored = cards.at(card.getCardNum());
        CHECK_EQ(restored.getData(), data);
        CHECK_EQ(restored.getPin(), pin);
        CHECK(restored.checkPin(pin));
        CHECK_EQ(restored.chekBalance(), 0LL);
    }
}

// T-05: вставка карты с верным PIN-кодом.
void testT05() {
    Database& db = requireDb();
    TestAccount fixture(db, "pin_ok");
    fixture.card().push_request_tupup(100);

    ATM atm;
    CHECK_EQ(atm.insertCard(fixture.card(), TestAccount::kPin), 0);
    CHECK(atm.checkCardInsert());
    CHECK_EQ(atm.getBalance(), 100LL);
}

// T-06: вставка карты с неверным PIN-кодом.
void testT06() {
    Database& db = requireDb();
    TestAccount fixture(db, "pin_bad");

    ATM atm;
    CHECK_EQ(atm.insertCard(fixture.card(), "0000"), 1);
    CHECK(!atm.checkCardInsert());
}

// T-07: пополнение на 1000 рублей.
void testT07() {
    Database& db = requireDb();
    TestAccount fixture(db, "topup");

    ATM atm;
    loginAndInsert(atm, fixture);

    // Банкомат отклоняет ~5 % купюр, поэтому повторяем попытку,
    // пока купюра не будет принята.
    long long accepted = 0;
    for (int attempt = 0; attempt < 200 && accepted == 0; ++attempt) {
        atm.put_money_transaction(1000);
        accepted = atm.topup_account_transaction();
    }

    CHECK_EQ(accepted, 1000LL);
    CHECK_EQ(fixture.card().chekBalance(), 1000LL);
    CHECK_EQ(fixture.account().getWallet().count(1000), 4);

    std::string rejected;
    atm.get_rejected_banknotes(rejected);  // очищаем состояние
}

// T-08: снятие 150 рублей при достаточном балансе (100 + 50).
void testT08() {
    Database& db = requireDb();
    TestAccount fixture(db, "withdraw150");
    fixture.card().push_request_tupup(1000);

    ATM atm;
    loginAndInsert(atm, fixture);

    const WithdrawResult result = atm.withdrew_transaction(150);
    CHECK_EQ(static_cast<int>(result),
             static_cast<int>(WithdrawResult::Success));
    CHECK_EQ(fixture.card().chekBalance(), 850LL);

    std::string dispensed;
    atm.get_dispensed_banknotes(dispensed);
    CHECK(dispensed.find("100x1") != std::string::npos);
    CHECK(dispensed.find("50x1") != std::string::npos);

    // Выданные купюры попадают в кошелёк клиента.
    CHECK_EQ(fixture.account().getWallet().count(100), 6);
    CHECK_EQ(fixture.account().getWallet().count(50), 6);
}

// T-09: сумма 75 рублей отклоняется как некратная 50.
void testT09() {
    Database& db = requireDb();
    TestAccount fixture(db, "amount75");
    fixture.card().push_request_tupup(1000);

    ATM atm;
    loginAndInsert(atm, fixture);

    const WithdrawResult result = atm.withdrew_transaction(75);
    CHECK_EQ(static_cast<int>(result),
             static_cast<int>(WithdrawResult::InvalidAmount));
    CHECK_EQ(fixture.card().chekBalance(), 1000LL);
}

// T-10: снятие суммы больше баланса карты.
void testT10() {
    Database& db = requireDb();
    TestAccount fixture(db, "low_balance");
    fixture.card().push_request_tupup(100);

    ATM atm;
    loginAndInsert(atm, fixture);

    const WithdrawResult result = atm.withdrew_transaction(150);
    CHECK_EQ(static_cast<int>(result),
             static_cast<int>(WithdrawResult::NotEnoughBalance));
    CHECK_EQ(fixture.card().chekBalance(), 100LL);
}

// T-11: снятие при нехватке купюр в кассе банкомата.
void testT11() {
    Database& db = requireDb();
    TestAccount fixture(db, "no_cash");
    // Касса по умолчанию содержит 4 425 000 рублей, баланс карты больше.
    fixture.card().push_request_tupup(5000000);

    ATM atm;
    loginAndInsert(atm, fixture);

    CHECK(!atm.can_withdraw(5000000));
    const WithdrawResult result = atm.withdrew_transaction(5000000);
    CHECK_EQ(static_cast<int>(result),
             static_cast<int>(WithdrawResult::NotEnoughCash));
    CHECK_EQ(fixture.card().chekBalance(), 5000000LL);
}

// T-12: история операций возвращается в обратном порядке.
void testT12() {
    Database& db = requireDb();
    TestAccount fixture(db, "history");
    const std::string card_num = fixture.card().getCardNum();

    REQUIRE(fixture.account().dbAddTransaction(db, card_num, "topup", 1000,
                                               "первая операция"));
    REQUIRE(fixture.account().dbAddTransaction(db, card_num, "withdraw", 150,
                                               "вторая операция"));
    REQUIRE(fixture.account().dbAddTransaction(db, card_num, "topup", 500,
                                               "третья операция"));

    // Новый объект Account имитирует перезапуск приложения: история
    // должна загружаться из базы, а не храниться в памяти.
    Account reloaded;
    REQUIRE(reloaded.dbLogin(db, fixture.name(), TestAccount::kPassword));
    const auto history = reloaded.getTransactionHistory(db);
    REQUIRE(history.size() == 3);

    CHECK_EQ(history[0].amount, 500LL);
    CHECK_EQ(history[0].type, std::string("topup"));
    CHECK_EQ(history[1].amount, 150LL);
    CHECK_EQ(history[1].type, std::string("withdraw"));
    CHECK_EQ(history[2].amount, 1000LL);
    CHECK_EQ(history[2].type, std::string("topup"));
    CHECK_EQ(history[0].card_num, card_num);
    CHECK(!history[0].created_at.empty());
}

// ------------------------------------------------------------------
// Таблица 10: граничные случаи алгоритма выдачи
// ------------------------------------------------------------------

std::map<int, int> pickNotes(const std::map<int, int>& supply, long long money,
                             bool& ok) {
    CashStorage cash;
    for (const auto& [nominal, count] : supply) {
        cash.add(nominal, count);
    }

    std::map<int, int> notes;
    ok = cash.pick(money, notes);
    return notes;
}

long long notesTotal(const std::map<int, int>& notes) {
    long long sum = 0;
    for (const auto& [nominal, count] : notes) {
        sum += 1LL * nominal * count;
    }
    return sum;
}

// A-01: 50 / 50×1 -> 50.
void testA01() {
    bool ok = false;
    const auto notes = pickNotes({{50, 1}}, 50, ok);

    CHECK(ok);
    CHECK_EQ(notesTotal(notes), 50LL);
    CHECK_EQ(notes.size(), static_cast<std::size_t>(1));
    CHECK_EQ(notes.count(50), static_cast<std::size_t>(1));
    CHECK_EQ(notes.at(50), 1);
}

// A-02: 150 / 100×1 + 50×1 -> 100 + 50.
void testA02() {
    bool ok = false;
    const auto notes = pickNotes({{100, 1}, {50, 1}}, 150, ok);

    CHECK(ok);
    CHECK_EQ(notesTotal(notes), 150LL);
    CHECK_EQ(notes.size(), static_cast<std::size_t>(2));
    CHECK_EQ(notes.at(100), 1);
    CHECK_EQ(notes.at(50), 1);
}

// A-03: 300 / 200×1 + 50×6.
// В таблице 10 как один из вариантов указан набор 50×6; алгоритм обходит
// номиналы по убыванию и потому выбирает 200 + 50 + 50. Проверяем главное
// свойство: решение существует, сумма верна, запас не превышен.
void testA03() {
    bool ok = false;
    const auto notes = pickNotes({{200, 1}, {50, 6}}, 300, ok);

    CHECK(ok);
    CHECK_EQ(notesTotal(notes), 300LL);
    CHECK(notes.count(200) == 0 || notes.at(200) <= 1);
    CHECK(notes.count(50) == 0 || notes.at(50) <= 6);

    for (const auto& [nominal, count] : notes) {
        CHECK(nominal == 200 || nominal == 50);
        CHECK(count > 0);
    }
}

// A-04: 300 / 200×1 + 100×0 -> решения нет.
void testA04() {
    bool ok = false;
    const auto notes = pickNotes({{200, 1}, {100, 0}}, 300, ok);

    CHECK(!ok);
    CHECK(notes.empty());
}

// A-05: 75 -> ошибка кратности.
void testA05() {
    bool ok = false;
    const auto notes = pickNotes({{100, 10}}, 75, ok);

    CHECK(!ok);
    CHECK(notes.empty());
}

// A-06: 0 -> ошибка суммы.
void testA06() {
    bool ok = false;
    const auto zero = pickNotes({{100, 10}}, 0, ok);
    CHECK(!ok);
    CHECK(zero.empty());

    const auto negative = pickNotes({{100, 10}}, -50, ok);
    CHECK(!ok);
    CHECK(negative.empty());
}

// A-07: 100 000 при недостатке купюр -> ошибка кассы.
void testA07() {
    bool ok = false;
    const auto notes = pickNotes({{50, 10}}, 100000, ok);

    CHECK(!ok);
    CHECK(notes.empty());
}

// A-08: 5000 / 5000×1 -> 5000.
void testA08() {
    bool ok = false;
    const auto notes = pickNotes({{5000, 1}}, 5000, ok);

    CHECK(ok);
    CHECK_EQ(notesTotal(notes), 5000LL);
    CHECK_EQ(notes.size(), static_cast<std::size_t>(1));
    CHECK_EQ(notes.at(5000), 1);
}

// ------------------------------------------------------------------
// Запуск
// ------------------------------------------------------------------

struct TestCase {
    const char* id;
    const char* title;
    void (*run)();
};

}  // namespace

int main() {
    const std::vector<TestCase> tests = {
        {"T-01", "Регистрация нового логина", testT01},
        {"T-02", "Повторная регистрация логина", testT02},
        {"T-03", "Вход с неверным паролем", testT03},
        {"T-04", "Регистрация банковской карты", testT04},
        {"T-05", "Вставка карты с верным PIN", testT05},
        {"T-06", "Вставка карты с неверным PIN", testT06},
        {"T-07", "Пополнение на 1000 рублей", testT07},
        {"T-08", "Снятие 150 рублей (100 + 50)", testT08},
        {"T-09", "Снятие некруглой суммы 75 рублей", testT09},
        {"T-10", "Снятие суммы больше баланса", testT10},
        {"T-11", "Снятие при нехватке купюр", testT11},
        {"T-12", "История операций в обратном порядке", testT12},
        {"A-01", "Алгоритм: 50 / 50×1", testA01},
        {"A-02", "Алгоритм: 150 / 100×1 + 50×1", testA02},
        {"A-03", "Алгоритм: 300 / 200×1 + 50×6", testA03},
        {"A-04", "Алгоритм: 300 / 200×1 + 100×0", testA04},
        {"A-05", "Алгоритм: 75 (ошибка кратности)", testA05},
        {"A-06", "Алгоритм: 0 (ошибка суммы)", testA06},
        {"A-07", "Алгоритм: 100000 при нехватке купюр", testA07},
        {"A-08", "Алгоритм: 5000 / 5000×1", testA08},
    };

    int failed = 0;
    int skipped = 0;

    for (const TestCase& test : tests) {
        g_current = std::string(test.id) + " " + test.title;
        g_messages.clear();
        const int failuresBefore = g_failures;

        try {
            test.run();
        } catch (const SkipTest& error) {
            ++skipped;
            std::cout << "[SKIP] " << g_current << " — " << error.what() << "\n";
            continue;
        } catch (const TestFailure&) {
            // Ошибка уже записана в checkImpl.
        } catch (const std::exception& error) {
            ++g_failures;
            g_messages.push_back(g_current + ": исключение: " + error.what());
        }

        if (g_failures > failuresBefore) {
            ++failed;
            std::cout << "[FAIL] " << g_current << "\n";
            for (const std::string& message : g_messages) {
                std::cout << "       " << message << "\n";
            }
        } else {
            std::cout << "[ OK ] " << g_current << "\n";
        }
    }

    std::cout << "\nПроверок: " << g_checks << ", тестов: " << tests.size()
              << ", провалено: " << failed << ", пропущено: " << skipped
              << "\n";

    if (failed == 0) {
        std::cout << "Все тесты пройдены";
        if (skipped > 0) {
            std::cout << " (тесты БД пропущены: PostgreSQL недоступен)";
        }
        std::cout << ".\n";
        return 0;
    }

    std::cout << "Есть ошибки.\n";
    return 1;
}

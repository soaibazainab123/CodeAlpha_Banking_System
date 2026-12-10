// CodeAlpha C++ Internship - Task 4: Banking System
// Build: g++ -std=c++17 -O2 task4_banking_system.cpp -o bank
// Money is stored as integer cents to avoid floating-point rounding errors.
#include <cmath>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>
using namespace std;

string money(long long cents) {
    ostringstream o;
    o << (cents < 0 ? "-" : "") << "$" << llabs(cents) / 100 << "." << setw(2) << setfill('0')
      << llabs(cents) % 100;
    return o.str();
}

string nowString() {
    time_t t = time(nullptr);
    char buf[32];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", localtime(&t));
    return buf;
}

// ---------------- Transaction ----------------
class Transaction {
public:
    enum class Type { Deposit, Withdrawal, TransferIn, TransferOut };

    Transaction(int id, Type type, long long amount, long long balanceAfter, string note)
        : id_(id), type_(type), amount_(amount), balanceAfter_(balanceAfter),
          note_(move(note)), time_(nowString()) {}

    string typeName() const {
        switch (type_) {
            case Type::Deposit: return "Deposit";
            case Type::Withdrawal: return "Withdrawal";
            case Type::TransferIn: return "Transfer In";
            default: return "Transfer Out";
        }
    }
    void print() const {
        cout << left << setw(6) << id_ << setw(21) << time_ << setw(14) << typeName() << right
             << setw(12) << money(amount_) << setw(14) << money(balanceAfter_) << "  " << note_ << "\n";
    }

private:
    int id_;
    Type type_;
    long long amount_, balanceAfter_;
    string note_, time_;
};

// ---------------- Account ----------------
class Account {
public:
    Account(int number, int ownerId) : number_(number), ownerId_(ownerId) {}

    int number() const { return number_; }
    int ownerId() const { return ownerId_; }
    long long balance() const { return balance_; }
    const vector<Transaction>& history() const { return history_; }

    bool deposit(long long amt, const string& note = "Cash deposit") {
        if (amt <= 0) return false;
        balance_ += amt;
        record(Transaction::Type::Deposit, amt, note);
        return true;
    }
    bool withdraw(long long amt, const string& note = "Cash withdrawal") {
        if (amt <= 0 || amt > balance_) return false;
        balance_ -= amt;
        record(Transaction::Type::Withdrawal, amt, note);
        return true;
    }
    // Used by Bank::transfer so the history shows the transfer type instead of deposit/withdrawal.
    void applyTransfer(long long amt, bool incoming, const string& note) {
        balance_ += incoming ? amt : -amt;
        record(incoming ? Transaction::Type::TransferIn : Transaction::Type::TransferOut, amt, note);
    }

    void printRecent(size_t n) const {
        if (history_.empty()) { cout << "  No transactions yet.\n"; return; }
        cout << left << setw(6) << "ID" << setw(21) << "Date/Time" << setw(14) << "Type" << right
             << setw(12) << "Amount" << setw(14) << "Balance" << "  Note\n"
             << string(80, '-') << "\n";
        size_t start = history_.size() > n ? history_.size() - n : 0;
        for (size_t i = start; i < history_.size(); i++) history_[i].print();
    }

private:
    void record(Transaction::Type t, long long amt, const string& note) {
        history_.emplace_back(static_cast<int>(history_.size()) + 1, t, amt, balance_, note);
    }
    int number_, ownerId_;
    long long balance_ = 0;
    vector<Transaction> history_;
};

// ---------------- Customer ----------------
class Customer {
public:
    Customer(int id, string name, string phone) : id_(id), name_(move(name)), phone_(move(phone)) {}
    int id() const { return id_; }
    const string& name() const { return name_; }
    const string& phone() const { return phone_; }
    const vector<int>& accounts() const { return accounts_; }
    void addAccount(int number) { accounts_.push_back(number); }

private:
    int id_;
    string name_, phone_;
    vector<int> accounts_;
};

// ---------------- Bank ----------------
class Bank {
public:
    int createCustomer(const string& name, const string& phone) {
        int id = nextCustomerId_++;
        customers_.emplace(id, Customer(id, name, phone));
        return id;
    }
    int openAccount(int customerId, long long initialDeposit) {
        auto it = customers_.find(customerId);
        if (it == customers_.end()) return -1;
        int number = nextAccountNumber_++;
        accounts_.emplace(number, Account(number, customerId));
        it->second.addAccount(number);
        if (initialDeposit > 0) accounts_.at(number).deposit(initialDeposit, "Initial deposit");
        return number;
    }
    Customer* customer(int id) { auto it = customers_.find(id); return it == customers_.end() ? nullptr : &it->second; }
    Account* account(int number) { auto it = accounts_.find(number); return it == accounts_.end() ? nullptr : &it->second; }

    // Returns an empty string on success, otherwise the error message.
    string transfer(int from, int to, long long amt) {
        Account *a = account(from), *b = account(to);
        if (!a || !b) return "One of the accounts does not exist.";
        if (from == to) return "Cannot transfer to the same account.";
        if (amt <= 0) return "Amount must be positive.";
        if (amt > a->balance()) return "Insufficient funds.";
        a->applyTransfer(amt, false, "Transfer to account " + to_string(to));
        b->applyTransfer(amt, true, "Transfer from account " + to_string(from));
        return "";
    }

    void printCustomer(const Customer& c) {
        cout << "\nCustomer #" << c.id() << ": " << c.name() << " (" << c.phone() << ")\n";
        if (c.accounts().empty()) cout << "  No accounts.\n";
        for (int n : c.accounts()) cout << "  Account " << n << "  balance " << money(accounts_.at(n).balance()) << "\n";
    }

private:
    map<int, Customer> customers_;
    map<int, Account> accounts_;
    int nextCustomerId_ = 1001, nextAccountNumber_ = 50001;
};

// ---------------- input helpers ----------------
string ask(const string& p) {
    cout << p << flush;
    string s;
    if (!getline(cin, s)) exit(0);
    return s;
}
int askInt(const string& p) {
    while (true) {
        try { size_t pos; string s = ask(p); int v = stoi(s, &pos); if (pos == s.size()) return v; } catch (...) {}
        cout << "  Enter a valid whole number.\n";
    }
}
long long askMoney(const string& p) {
    while (true) {
        try {
            size_t pos; string s = ask(p); double v = stod(s, &pos);
            if (pos == s.size() && v >= 0 && v < 1e12) return llround(v * 100);
        } catch (...) {}
        cout << "  Enter a valid amount, e.g. 150.75\n";
    }
}

int main() {
    Bank bank;
    while (true) {
        cout << "\n======= Banking System =======\n"
                "1. Create customer\n2. Open account\n3. Deposit\n4. Withdraw\n5. Transfer funds\n"
                "6. Account info\n7. Recent transactions\n8. Customer summary\n9. Exit\n";
        int choice = askInt("Choose: ");
        switch (choice) {
            case 1: {
                string name = ask("Name: ");
                if (name.empty()) { cout << "[Error] Name cannot be empty.\n"; break; }
                int id = bank.createCustomer(name, ask("Phone: "));
                cout << "[Success] Customer created. Customer ID: " << id << "\n";
                break;
            }
            case 2: {
                int cid = askInt("Customer ID: ");
                if (!bank.customer(cid)) { cout << "[Error] Customer not found.\n"; break; }
                int num = bank.openAccount(cid, askMoney("Initial deposit (0 for none): "));
                cout << "[Success] Account opened. Account number: " << num << "\n";
                break;
            }
            case 3: case 4: {
                Account* a = bank.account(askInt("Account number: "));
                if (!a) { cout << "[Error] Account not found.\n"; break; }
                long long amt = askMoney("Amount: ");
                bool ok = choice == 3 ? a->deposit(amt) : a->withdraw(amt);
                if (ok) cout << "[Success] New balance: " << money(a->balance()) << "\n";
                else cout << "[Error] " << (choice == 4 && amt > a->balance() ? "Insufficient funds." : "Invalid amount.") << "\n";
                break;
            }
            case 5: {
                int from = askInt("From account: "), to = askInt("To account: ");
                string err = bank.transfer(from, to, askMoney("Amount: "));
                if (err.empty()) cout << "[Success] Transfer complete. Your balance: " << money(bank.account(from)->balance()) << "\n";
                else cout << "[Error] " << err << "\n";
                break;
            }
            case 6: {
                Account* a = bank.account(askInt("Account number: "));
                if (!a) { cout << "[Error] Account not found.\n"; break; }
                Customer* c = bank.customer(a->ownerId());
                cout << "\nAccount:  " << a->number() << "\nOwner:    " << c->name() << "\nBalance:  "
                     << money(a->balance()) << "\nTransactions: " << a->history().size() << "\n";
                break;
            }
            case 7: {
                Account* a = bank.account(askInt("Account number: "));
                if (!a) { cout << "[Error] Account not found.\n"; break; }
                a->printRecent(10);
                break;
            }
            case 8: {
                Customer* c = bank.customer(askInt("Customer ID: "));
                if (!c) cout << "[Error] Customer not found.\n"; else bank.printCustomer(*c);
                break;
            }
            case 9: cout << "Goodbye!\n"; return 0;
            default: cout << "Invalid choice.\n";
        }
    }
}

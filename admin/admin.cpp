#include "config/common.h"
#include "helpers/helpers.h"
#include "admin.h"
#include <iostream>

using namespace std;

// Memeriksa apakah input hanya berisi angka
// dengan panjang karakter tertentu.
bool isValidDigitString(const string& value, int expectedLength) {
    if (value.length() != expectedLength) {
        return false;
    }

    for (char digit : value) {
        if (digit < '0' || digit > '9') {
            return false;
        }
    }

    return true;
}

// Memberikan jeda setelah proses input selesai.
void pauseAfterInput() {
    cout << "\nPress Enter to continue...";
    cin.get();
}

bool loginAdmin(int& adminLoginAttempts) {
    string inputUser, inputPass;

    while (adminLoginAttempts < MAX_LOGIN_ATTEMPTS) {
        system("cls");
        displayHeader("ADMIN LOGIN");

        cout << "Username: ";
        cin >> inputUser;

        cout << "Password: ";
        inputPass = inputPassword();

        if (inputUser == ADMIN_ID && inputPass == ADMIN_PIN) {
            cout << "\nAdmin login successful!" << endl;
            adminLoginAttempts = 0;
            waitEnter();
            return true;
        }

        adminLoginAttempts++;
        system("cls"); 

        displayHeader("ADMIN LOGIN");
        cout << "\nInvalid credentials. Please try again." << endl;

        if (adminLoginAttempts < MAX_LOGIN_ATTEMPTS) {
            waitEnter();
        }
    }

    system("cls");
    displayHeader("ADMIN LOGIN");
    cout << "\nMaximum login attempts reached. Access denied." << endl;
    waitEnter();

    return false;
}

bool logoutAdmin() {
    char choice;
    cout << "Are you sure you want to logout? (Y/N): ";
    cin >> choice;

    if (choice == 'Y' || choice == 'y') {
        cout << "Logging out..." << endl;
        waitEnter();
        return true;
    } else {
        cout << "Logout canceled." << endl;
        waitEnter();
        return false;
    }
}

void viewAllAccounts(AccountManager& accountManager) {
    system("cls");
    displayHeader("ALL ACCOUNTS");

    vector<Account>& accounts = accountManager.getAllAccounts();

    // Memeriksa apakah daftar rekening kosong
    if (accounts.empty()) {
        cout << "No accounts registered yet." << endl;
        waitEnter();
        return;
    }

    // Menampilkan judul tabel
    cout << left
         << setw(16) << "Account Number"
         << setw(25) << "Owner Name"
         << right
         << setw(18) << "Balance"
         << setw(12) << "Status" << endl;

    cout << string(71, '-') << endl;

    // Menampilkan seluruh rekening
    for (const Account& account : accounts) {
        cout << left
             << setw(16) << account.getAccountNumber()
             << setw(25) << account.getOwnerName()
             << right
             << setw(18) << formatRupiah(
                    static_cast<long long>(account.getBalance()))
             << setw(12)
             << (account.getIsActive() ? "Active" : "Inactive")
             << endl;
    }

    cout << string(71, '-') << endl;
    cout << "Total Accounts: " << accounts.size() << endl;

    waitEnter();
}
    // TODO [Deva]: Implementasi melihat daftar rekening


void createAccount(AccountManager& accountManager) {
    system("cls");
    displayHeader("CREATE NEW ACCOUNT");

    // Membersihkan Enter yang tersisa dari menu sebelumnya
    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    string ownerName;
    string accountNumber;
    string pin;

    // Input nama pemilik
    while (true) {
        cout << "Enter Owner Name: ";
        getline(cin, ownerName);

        if (ownerName.find_first_not_of(" \t") == string::npos) {
            cout << "Name cannot be empty." << endl;
            continue;
        }

        break;
    }

    // Input nomor rekening
    while (true) {
        cout << "Enter Account Number (10 digits): ";
        getline(cin, accountNumber);

        if (!isValidDigitString(accountNumber, ACCOUNT_NUMBER_LENGTH)) {
            cout << "Account number must contain exactly 10 digits."
                 << endl;
            continue;
        }

        if (accountManager.findAccount(accountNumber) != nullptr) {
            cout << "Account number already exists." << endl;
            continue;
        }

        break;
    }

    // Input PIN
    while (true) {
        cout << "Enter PIN (6 digits): ";
        pin = inputPassword();

        if (!isValidDigitString(pin, ACCOUNT_PIN_LENGTH)) {
            cout << "PIN must contain exactly 6 digits." << endl;
            continue;
        }

        break;
    }

    // Membuat objek rekening baru
    Account newAccount(accountNumber, ownerName, pin);

    // Menambahkan rekening ke AccountManager
    accountManager.addAccount(newAccount);

    cout << "\n====================================" << endl;
    cout << "Account successfully created!" << endl;
    cout << "Owner Name     : " << ownerName << endl;
    cout << "Account Number : " << accountNumber << endl;
    cout << "Initial Balance: Rp0" << endl;
    cout << "Status         : Active" << endl;
    cout << "====================================" << endl;

    pauseAfterInput();
}
    // TODO [Deva]: Implementasi create rekening


void updateAccount(AccountManager& accountManager) {
    system("cls");
    displayHeader("UPDATE ACCOUNT");

    // Membersihkan Enter dari menu sebelumnya
    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    string accountNumber;

    cout << "Enter Account Number: ";
    getline(cin, accountNumber);

    // Validasi nomor rekening
    if (!isValidDigitString(accountNumber, ACCOUNT_NUMBER_LENGTH)) {
        cout << "\nInvalid account number. It must contain 10 digits."
             << endl;
        pauseAfterInput();
        return;
    }

    // Mencari rekening
    Account* targetAccount = accountManager.findAccount(accountNumber);

    if (targetAccount == nullptr) {
        cout << "\nAccount not found." << endl;
        pauseAfterInput();
        return;
    }

    // Menu update
    while (true) {
        system("cls");
        displayHeader("UPDATE ACCOUNT");

        cout << "Owner Name     : "
             << targetAccount->getOwnerName() << endl;

        cout << "Account Number : "
             << targetAccount->getAccountNumber() << endl;

        cout << "Current Status : "
             << (targetAccount->getIsActive() ? "Active" : "Inactive")
             << endl;

        cout << "\n====================================" << endl;
        cout << "1. Change Account PIN" << endl;
        cout << "2. Change Account Status" << endl;
        cout << "3. Back" << endl;
        cout << "====================================" << endl;

        string choice;
        cout << "Enter your choice: ";
        getline(cin, choice);

        // Pilihan 1: Mengubah PIN
        if (choice == "1") {
            string newPin;
            string confirmPin;

            while (true) {
                cout << "\nEnter New PIN (6 digits): ";
                newPin = inputPassword();

                if (!isValidDigitString(newPin, ACCOUNT_PIN_LENGTH)) {
                    cout << "PIN must contain exactly 6 digits."
                         << endl;
                    continue;
                }

                cout << "Confirm New PIN: ";
                confirmPin = inputPassword();

                if (newPin != confirmPin) {
                    cout << "PIN confirmation does not match." << endl;
                    continue;
                }

                break;
            }

            targetAccount->setPin(newPin);

            cout << "\nAccount PIN successfully updated." << endl;
            pauseAfterInput();
            return;
        }

        // Pilihan 2: Mengubah status
        else if (choice == "2") {
            bool newStatus = !targetAccount->getIsActive();

            targetAccount->setIsActive(newStatus);

            cout << "\nAccount status successfully changed to "
                 << (newStatus ? "Active" : "Inactive")
                 << "." << endl;

            pauseAfterInput();
            return;
        }

        // Pilihan 3: Kembali
        else if (choice == "3") {
            cout << "\nReturning to Admin Dashboard..." << endl;
            pauseAfterInput();
            return;
        }

        else {
            cout << "\nInvalid choice. Please try again." << endl;
            pauseAfterInput();
        }
    }
}
    // TODO [Deva]: Implementasi update rekening (ganti PIN dan status)


void viewAccountTransactions(AccountManager& accountManager) {
    system("cls");
    displayHeader("Riwayat transaksi");

    string accountNumber;
    cout << "Masukkan nomor rekening: ";
    cin >> accountNumber;
    cout << "==================================================" << endl;

    Account* account = accountManager.findAccount(accountNumber);
    if (account == nullptr) {
        cout << "\nNomor rekening tidak terdaftar." << endl;
        waitEnter();
        return;
    }

    cout << "\nNama Pemilik Rekening : " << account->getOwnerName() << endl;
    cout << "Nomor Rekening        : " << account->getAccountNumber() << endl;
    cout << "==================================================" << endl;

    const vector<Transaction>& history = account->getTransactions();
    if (history.empty()) {
        cout << "Belum terdapat riwayat transaksi." << endl;
    } else {
        for (const auto& trx : history) {
            cout << "ID Transaksi : " << trx.getTransactionId() << endl;
            cout << "Jenis        : " << trx.getType() << endl;
            cout << "Tanggal      : " << trx.getTimestamp() << endl;
        int amount = trx.getAmount();
            cout << "Nominal      : Rp " << formatRupiah(amount) << endl;
        int balanceAfter = trx.getBalanceAfter();
            cout << "Saldo Akhir  : Rp " << formatRupiah(balanceAfter) << endl;
            cout << "Keterangan   : " << trx.getDescription() << endl;
            cout << "----------------------------------------" << endl;
        }
    }
    waitEnter();
    //TODO [Rayxel]: Implementasi melihat riwayat transaksi melalui admin
    // TODO [Rayxel]: Implementasi melihat riwayat transaksi melalui admin
}

void adminDashboard(AccountManager& accountManager) {
    int option;

    while (true) {
        system("cls");
        displayHeader("ADMIN DASHBOARD");
        cout << "Waktu Akses: " << getCurrentTimestamp() << endl;
        displayHeader("Menu");
        cout << "1. View All Accounts" << endl;
        cout << "2. Add New Account" << endl;
        cout << "3. Update Account (PIN or Status)" << endl;
        cout << "4. View Account Transaction History" << endl;
        cout << "5. Logout" << endl;
        cout << "==================================================" << endl;
        cout << "Enter your choice: ";
        cin >> option;
        cout << "==================================================" << endl;

        switch (option) {
            case 1:
                viewAllAccounts(accountManager);
                break;
            case 2:
                createAccount(accountManager);
                break;
            case 3:
                updateAccount(accountManager);
                break;
            case 4:
                viewAccountTransactions(accountManager);
                break;
            case 5:
                if (logoutAdmin()) {
                    return;
                }
                break;
            default:
                cout << "Invalid option. Please try again." << endl;
                waitEnter();
                break;
        }
    }
}

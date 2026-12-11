#include "config/common.h"
#include "helpers/helpers.h"
#include "account/account.h"
#include "transaction/transaction.h"
#include "user.h"
#include <iostream>

using namespace std;

bool loginUser(AccountManager& accountManager, Account*& loggedInAccount) {
    string inputAccNum;
    Account* acc = nullptr;

    while (true) {
        system("cls");
        displayHeader("LOGIN USER");

        cout << "Masukkan Nomor Rekening (10 digit): ";
        cin >> inputAccNum;

        acc = accountManager.findAccount(inputAccNum);

        if (acc == nullptr) {
            cout << "\nNomor rekening tidak terdaftar." << endl;
            waitEnter();
        } else {
            break;
        }
    }

    if (!acc->getIsActive()) {
        cout << "\nRekening Anda sedang dinonaktifkan, silahkan hubungi Admin." << endl;
        waitEnter();
        return false;
    }

    int userLoginAttempts = 0;

    while (userLoginAttempts < MAX_LOGIN_ATTEMPTS) {
        system("cls");
        displayHeader("LOGIN USER");
        cout << "Nomor Rekening: " << acc->getAccountNumber() << endl;
        cout << "Pemilik       : " << acc->getOwnerName() << endl;

        cout << "Masukkan PIN (6 digit): ";
        string inputPin = inputPassword();

        if (inputPin == acc->getPin()) {
            userLoginAttempts = 0;
            loggedInAccount = acc;

            cout << "\nLogin berhasil! Selamat datang, " << acc->getOwnerName() << "." << endl;
            waitEnter();
            return true;
        } else {
            cout << "\nPIN salah, silahkan coba lagi." << endl;
            userLoginAttempts++;
            waitEnter();
        }
    }

    system("cls");
    displayHeader("LOGIN USER");
    cout << "\nRekening Anda telah diblokir karena melebihi batas percobaan login." << endl;
    acc->setIsActive(false);
    waitEnter();

    return false;
}

void checkBalance(Account* loggedInAccount) {
    system("cls");
    displayHeader("CEK SALDO");
    if (loggedInAccount == nullptr) {
        cout << "Data rekening tidak tersedia." << endl;
        waitEnter();
        return;
    }
    cout << "Nama Pemilik Rekening : " << loggedInAccount->getOwnerName() << endl;
    cout << "Nomor Rekening        : " << loggedInAccount->getAccountNumber() << endl;
    cout << "==================================================" << endl;
    cout << "Saldo Anda: Rp " << formatRupiah(loggedInAccount->getBalance()) << endl;
    cout << "waktu Akses: " << getCurrentTimestamp() << endl;
    waitEnter();
    // TODO [Rayxel]: Implementasi cek saldo
}

void viewUserTransactionHistory(Account* loggedInAccount) {
    system("cls");
    displayHeader("RIWAYAT TRANSAKSI");
    if (loggedInAccount == nullptr) {
        cout << "Data rekening tidak tersedia." << endl;
        waitEnter();
        return;
    }

    const vector<Transaction>& history = loggedInAccount->getTransactions();
    if (history.empty()) {
        cout << "Belum terdapat riwayat transaksi." << endl;
    } else {
        for (const auto& trx : history) {
            cout << "ID Transaksi : " << trx.getTransactionId() << endl;
            cout << "Jenis        : " << trx.getType() << endl;
            cout << "Tanggal      : " << trx.getTimestamp()<< endl;
        int amount = trx.getAmount();
            cout << "Nominal      : Rp " << formatRupiah(amount) << endl;
        int balanceAfter = trx.getBalanceAfter();
            cout << "Saldo Akhir  : Rp " << formatRupiah(balanceAfter) << endl;
            cout << "Keterangan   : " << trx.getDescription() << endl;
            cout << "----------------------------------------" << endl;
        }
    }
    waitEnter();
    // TODO [Rayxel]: Implementasi melihat riwayat transaksi user
}

void withdrawCash(Account* loggedInAccount, TransactionManager& transactionManager) {
    system ("cls");
    displayHeader("TARIK TUNAI");

    // 1. Pastikan pointer valid sebelum dipakai
    if (loggedInAccount == nullptr) {
        cout << "Data rekening tidak tersedia." << endl;
        waitEnter();
        return;
    }
    // 2. Input nominal
    long long amount;
    cout << "Saldo saat ini : " << formatRupiah(static_cast<long long>(loggedInAccount->getBalance())) << endl;
    cout << "Masukkan nominal tarik tunai: Rp ";
    cin >> amount;


    // 3. Validasi input
    if (cin.fail()) {
        cin.clear();  // reset status error cin (sisa input dibuang oleh waitEnter)
        cout << "\nInput tidak valid. Masukkan angka saja." << endl;
        waitEnter();
        return;
    }
    // 4. Validasi jumlah yang ditarik lebih dari 0
    if (amount <= 0) {
        cout << "\nNominal tarik tunai harus lebih dari 0." << endl;
        waitEnter();
        return;
    }

    // 5. Validasi jumlah yang ditarik tidak melebihi saldo
    if (amount > loggedInAccount->getBalance()) {
        cout << "\nSaldo tidak mencukupi untuk melakukan tarik tunai." << endl;
        waitEnter();
        return;
    }
    // 6. Tampilkan konfirmasi
    cout << "==================================================" << endl;
    cout << "Anda akan menarik: " << formatRupiah(amount) << endl; 
    cout << "Lanjutkan? (Y/N): ";
    char choice;
    cin >> choice;

    // 7. Validasi transaksi jika tidak, batalkan transaksi
    if (choice != 'Y' && choice != 'y') {
        cout << "\nTarik tunai dibatalkan." << endl;
        waitEnter();
        return;
    }

    // 8. Ubah saldo lewat pointer (mengubah objek ASLI di AccountManager)
    double newBalance = loggedInAccount->getBalance() - amount;
    loggedInAccount->setBalance(newBalance);

    // 9. Catat transaksi: buat dulu, lalu simpan ke rekening
    Transaction trx = transactionManager.createTransaction(
        "Tarik Tunai",
        amount,
        getCurrentTimestamp(),
        "Tarik tunai melalui ATM",
        newBalance
    );
    loggedInAccount->addTransaction(trx);

    // 10. Tampilkan hasil
    cout << "\nTarik tunai berhasil!" << endl;
    cout << "Saldo sekarang: " << formatRupiah(static_cast<long long>(newBalance)) << endl;
    waitEnter();

    
}
    // TODO [Nanda]: Implementasi tarik tunai


void depositCash(Account* loggedInAccount, TransactionManager& transactionManager) {
    const long long MIN_CASH_DENOMINATION = 50000;  // pecahan uang terkecil
 
    system("cls");
    displayHeader("SETOR TUNAI");
 
    // 1. Pastikan pointer valid sebelum dipakai
    if (loggedInAccount == nullptr) {
        cout << "Data rekening tidak tersedia." << endl;
        waitEnter();
        return;
    }
 
    // 2. Input nominal
    long long amount;
    cout << "Saldo saat ini : " << formatRupiah(static_cast<long long>(loggedInAccount->getBalance())) << endl;
    cout << "Masukkan nominal setoran: Rp ";
    cin >> amount;
 
    // 3. Validasi input
    if (cin.fail()) {
        cin.clear();  // reset status error cin (sisa input dibuang oleh waitEnter)
        cout << "\nInput tidak valid. Masukkan angka saja." << endl;
        waitEnter();
        return;
    }
 
    if (amount <= 0) {
        cout << "\nNominal setoran harus lebih dari 0." << endl;
        waitEnter();
        return;
    }
 
    if (amount % MIN_CASH_DENOMINATION != 0) {
        cout << "\nNominal harus kelipatan " << formatRupiah(MIN_CASH_DENOMINATION) << "." << endl;
        waitEnter();
        return;
    }
 
    // 4. Konfirmasi
    cout << "==================================================" << endl;
    cout << "Anda akan menyetor: " << formatRupiah(amount) << endl;
    cout << "Lanjutkan? (Y/N): ";
    char choice;
    cin >> choice;
 
    if (choice != 'Y' && choice != 'y') {
        cout << "\nSetor tunai dibatalkan." << endl;
        waitEnter();
        return;
    }
 
    // 5. Ubah saldo lewat pointer (mengubah objek ASLI di AccountManager)
    double newBalance = loggedInAccount->getBalance() + amount;
    loggedInAccount->setBalance(newBalance);
 
    // 6. Catat transaksi: buat dulu, lalu simpan ke rekening
    Transaction trx = transactionManager.createTransaction(
        "Setor Tunai",
        amount,
        getCurrentTimestamp(),
        "Setoran tunai melalui ATM",
        newBalance
    );
    loggedInAccount->addTransaction(trx);
 
    // 7. Tampilkan hasil
    cout << "\nSetor tunai berhasil!" << endl;
    cout << "Saldo sekarang: " << formatRupiah(static_cast<long long>(newBalance)) << endl;
    waitEnter();

    // TODO [Nanda]: Implementasi setor tunai
    
}

void transferFunds(Account* loggedInAccount, AccountManager& accountManager, TransactionManager& transactionManager) {
    // TODO [Andika]: Implementasi transfer antar rekening
}

void userDashboard(Account* loggedInAccount, AccountManager& accountManager, TransactionManager& transactionManager) {
    if (loggedInAccount == nullptr) return;

    int option;

    while (true) {
        system("cls");
        displayHeader("MENU UTAMA USER");
        cout << "Pemilik Rekening : " << loggedInAccount->getOwnerName() << endl;
        cout << "Nomor Rekening   : " << loggedInAccount->getAccountNumber() << endl;
        cout << "Waktu            : " << getCurrentTimestamp() << endl;
        displayHeader("PILIHAN TRANSAKSI");
        cout << "1. Tarik Tunai" << endl;
        cout << "2. Setor Tunai" << endl;
        cout << "3. Cek Saldo" << endl;
        cout << "4. Transfer Rekening Lain" << endl;
        cout << "5. Riwayat Transaksi" << endl;
        cout << "6. Logout" << endl;
        cout << "==================================================" << endl;
        cout << "Enter your choice: ";
        cin >> option;
        cout << "==================================================" << endl;

        switch (option) {
            case 1:
                withdrawCash(loggedInAccount, transactionManager);
                break;
            case 2:
                depositCash(loggedInAccount, transactionManager);
                break;
            case 3:
                checkBalance(loggedInAccount);
                break;
            case 4:
                transferFunds(loggedInAccount, accountManager, transactionManager);
                break;
            case 5:
                viewUserTransactionHistory(loggedInAccount);
                break;
            case 6:
                cout << "\nLogout berhasil. Terima kasih telah menggunakan ATM Bank Nyahu." << endl;
                waitEnter();
                return;
            default:
                cout << "\nOpsi tidak valid. Silahkan coba lagi." << endl;
                waitEnter();
                break;
        }
    }
}

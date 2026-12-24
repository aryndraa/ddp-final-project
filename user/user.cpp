#include "config/common.h"
#include "helpers/helpers.h"
#include "account/account.h"
#include "transaction/transaction.h"
#include "user.h"
#include <iostream>

using namespace std;

namespace {
const string TRANSFER_OUT_TYPE = "Transfer Keluar";
const string TRANSFER_IN_TYPE = "Transfer Masuk";

Account* findTargetAccount(Account* loggedInAccount, AccountManager& accountManager, const string& targetAccountNumber) {
    if (targetAccountNumber == loggedInAccount->getAccountNumber()) {
        cout << "Tidak dapat transfer ke nomor rekening sendiri." << endl;
        return nullptr;
    }

    Account* targetAccount = accountManager.findAccount(targetAccountNumber);
    if (targetAccount == nullptr) {
        cout << "Nomor rekening tujuan tidak ditemukan." << endl;
        return nullptr;
    }

    if (!targetAccount->getIsActive()) {
        cout << "Rekening tujuan sedang dinonaktifkan." << endl;
        return nullptr;
    }

    return targetAccount;
}

bool readTransferAmount(double& transferAmount) {
    cout << "Masukkan Nominal Transfer: Rp ";
    if (!(cin >> transferAmount)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Nominal transfer tidak valid." << endl;
        return false;
    }

    return true;
}

bool confirmTransfer(Account* loggedInAccount, Account* targetAccount, double transferAmount) {
    cout << "\nDetail Transfer" << endl;
    cout << "Rekening Pengirim : " << loggedInAccount->getAccountNumber() << endl;
    cout << "Rekening Tujuan   : " << targetAccount->getAccountNumber() << endl;
    cout << "Nama Penerima     : " << targetAccount->getOwnerName() << endl;
    cout << "Nominal Transfer  : " << formatRupiah(static_cast<long long>(transferAmount)) << endl;

    char confirmation;
    cout << "\nLanjutkan transfer? (Y/N): ";
    cin >> confirmation;

    return confirmation == 'Y' || confirmation == 'y';
}

void executeTransfer(
    Account* loggedInAccount,
    Account* targetAccount,
    double transferAmount,
    TransactionManager& transactionManager
) {
    double senderBalanceAfter = loggedInAccount->getBalance() - transferAmount;
    double targetBalanceAfter = targetAccount->getBalance() + transferAmount;
    string timestamp = getCurrentTimestamp();

    Transaction senderTransaction = transactionManager.createTransaction(
        TRANSFER_OUT_TYPE,
        transferAmount,
        timestamp,
        "Transfer ke " + targetAccount->getOwnerName(),
        senderBalanceAfter
    );
    Transaction targetTransaction = transactionManager.createTransaction(
        TRANSFER_IN_TYPE,
        transferAmount,
        timestamp,
        "Transfer dari " + loggedInAccount->getOwnerName(),
        targetBalanceAfter
    );

    loggedInAccount->setBalance(senderBalanceAfter);
    targetAccount->setBalance(targetBalanceAfter);
    loggedInAccount->addTransaction(senderTransaction);
    targetAccount->addTransaction(targetTransaction);
}
}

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
    // 1. Pastikan pointer valid sebelum dipakai
    if (loggedInAccount == nullptr) {
        system("cls");
        displayHeader("TARIK TUNAI");
        cout << "Data rekening tidak tersedia." << endl;
        waitEnter();
        return;
    }

    // 2. Pilih pecahan uang
    int pilihpecahan;
    while (true) {
        system("cls");
        displayHeader("TARIK TUNAI");
        cout << "Saldo saat ini : " << formatRupiah(static_cast<long long>(loggedInAccount->getBalance())) << endl;
        cout << "==================================================" << endl;
        cout << "Pilih pecahan uang" << endl;
        cout << "==================================================" << endl;
        cout << "1. 50.000" << endl;
        cout << "2. 100.000" << endl;
        cout << "Pilih pecahan (1/2): ";
        cin >> pilihpecahan;

        if (cin.fail()) {
            cin.clear();
            cout << "\nInput tidak valid. Masukkan angka saja." << endl;
            waitEnter();
            continue;
        }

        if (pilihpecahan != 1 && pilihpecahan != 2) {
            cout << "\nPilihan pecahan tidak valid. Silahkan pilih 1 atau 2." << endl;
            waitEnter();
            continue;
        }

        break;
    }

    // 3. Pilih nominal tarik tunai
    long long amount;
    while (true) {
        system("cls");
        displayHeader("TARIK TUNAI CEPAT");
        cout << "Saldo saat ini : " << formatRupiah(static_cast<long long>(loggedInAccount->getBalance())) << endl;
        cout << "Pecahan        : " << (pilihpecahan == 1 ? "Rp50.000" : "Rp100.000") << endl;
        cout << "==================================================" << endl;
        cout << "1. 500.000" << endl;
        cout << "2. 1.000.000" << endl;
        cout << "3. 1.500.000" << endl;
        cout << "4. 2.000.000" << endl;
        cout << "5. 2.500.000" << endl;
        cout << "6. Masukkan nominal lain" << endl;
        cout << "==================================================" << endl;
        cout << "Pilih nominal tarik tunai (1-6): ";
        int pilihan;
        cin >> pilihan;

        if (cin.fail()) {
            cin.clear();
            cout << "\nInput tidak valid. Masukkan angka saja." << endl;
            waitEnter();
            continue;
        }

        switch (pilihan) {
            case 1:
                amount = 500000;
                break;
            case 2:
                amount = 1000000;
                break;
            case 3:
                amount = 1500000;
                break;
            case 4:
                amount = 2000000;
                break;
            case 5:
                amount = 2500000;
                break;
            case 6:
                cout << "Masukkan nominal tarik tunai: Rp ";
                cin >> amount;
                if (cin.fail()) {
                    cin.clear();
                    cout << "\nInput tidak valid. Masukkan angka saja." << endl;
                    waitEnter();
                    continue;
                }
                break;
            default:
                cout << "\nNominal tarik tunai tidak valid. Silahkan pilih 1-6." << endl;
                waitEnter();
                continue;
        }

        break;
    }

    // 4. Validasi jumlah yang ditarik lebih dari 0
    if (amount <= 0) {
        cout << "\nNominal tarik tunai harus lebih dari 0." << endl;
        waitEnter();
        return;
    }
    // 5. Validasi jumlah yang ditarik kelipatan pecahan yang dipilih
    if (pilihpecahan == 1 && amount % 50000 != 0) {
        cout << "\nNominal harus kelipatan Rp 50.000." << endl;
        waitEnter();
        return;
    } else if (pilihpecahan == 2 && amount % 100000 != 0) {
        cout << "\nNominal harus kelipatan Rp 100.000." << endl;
        waitEnter();
        return;
    }
    // 6. Validasi jumlah yang ditarik tidak lebih dari Rp 2.500.000
    if (amount > 2500000) {
        cout << "\nNominal tarik tunai tidak boleh lebih dari Rp 2.500.000." << endl;
        waitEnter();
        return;
    }
    // 7. Validasi jumlah yang ditarik tidak melebihi saldo
    if (amount > loggedInAccount->getBalance()) {
        cout << "\nSaldo tidak mencukupi untuk melakukan tarik tunai." << endl;
        waitEnter();
        return;
    }
    // 8. Tampilkan konfirmasi
    cout << "==================================================" << endl;
    cout << "Anda akan menarik: " << formatRupiah(amount) << endl; 
    cout << "Lanjutkan? (Y/N): ";
    char choice;
    cin >> choice;

    // 9. Validasi transaksi jika tidak, batalkan transaksi
    if (choice != 'Y' && choice != 'y') {
        cout << "\nTarik tunai dibatalkan." << endl;
        waitEnter();
        return;
    }

    // 10. Ubah saldo lewat pointer (mengubah objek ASLI di AccountManager)
    double newBalance = loggedInAccount->getBalance() - amount;
    loggedInAccount->setBalance(newBalance);

    // 11. Catat transaksi: buat dulu, lalu simpan ke rekening
    Transaction trx = transactionManager.createTransaction(
        "Tarik Tunai",
        amount,
        getCurrentTimestamp(),
        "Tarik tunai melalui ATM",
        newBalance
    );
    loggedInAccount->addTransaction(trx);

    // 12. Tampilkan hasil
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
    system("cls");
    displayHeader("TRANSFER ANTAR REKENING");

    if (loggedInAccount == nullptr) {
        cout << "Data rekening pengirim tidak tersedia." << endl;
        waitEnter();
        return;
    }

    string targetAccountNumber;
    cout << "Masukkan Nomor Rekening Tujuan: ";
    if (!(cin >> targetAccountNumber)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Nomor rekening tujuan tidak valid." << endl;
        waitEnter();
        return;
    }

    Account* targetAccount = findTargetAccount(loggedInAccount, accountManager, targetAccountNumber);
    if (targetAccount == nullptr) {
        waitEnter();
        return;
    }

    double transferAmount;
    if (!readTransferAmount(transferAmount)) {
        waitEnter();
        return;
    }

    if (transferAmount <= 0 || transferAmount > loggedInAccount->getBalance()) {
        cout << "Saldo tidak mencukupi atau nominal transfer tidak valid." << endl;
        waitEnter();
        return;
    }

    if (!confirmTransfer(loggedInAccount, targetAccount, transferAmount)) {
        cout << "\nTransfer dibatalkan." << endl;
        waitEnter();
        return;
    }

    executeTransfer(loggedInAccount, targetAccount, transferAmount, transactionManager);

    cout << "\nTransfer berhasil ke " << targetAccount->getOwnerName() << "." << endl;
    cout << "Sisa saldo Anda: " << formatRupiah(static_cast<long long>(loggedInAccount->getBalance())) << endl;
    waitEnter();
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

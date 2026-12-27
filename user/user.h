#pragma once
#include "account/account.h"
#include "transaction/transaction.h"

bool loginUser(AccountManager& accountManager, Account*& loggedInAccount);
void userDashboard(Account* loggedInAccount, AccountManager& accountManager, TransactionManager& transactionManager, long long& atmCashStock);

void checkBalance(Account* loggedInAccount);
void viewUserTransactionHistory(Account* loggedInAccount);

void withdrawCash(Account* loggedInAccount, TransactionManager& transactionManager, long long& atmCashStock);
void depositCash(Account* loggedInAccount, TransactionManager& transactionManager);

void transferFunds(Account* loggedInAccount, AccountManager& accountManager, TransactionManager& transactionManager);

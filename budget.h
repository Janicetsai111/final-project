#ifndef BUDGET_H
#define BUDGET_H

typedef struct {
    int id;
    char date[16];      // YYYY-MM-DD
    char category[32];  // 餐飲、交通等
    double amount;
    char note[64];
} ExpenseRecord;

// 組員 B 實作（自訂 library）
double budget_sum_recursive(const ExpenseRecord *records, int count, int index);
void budget_print_top3(const ExpenseRecord *records, int count);

// 組員 A 實作（SQLite / cJSON / CSV）
int storage_db_init(const char *db_path);
int storage_db_insert(const ExpenseRecord *rec);
int storage_export_csv(const char *csv_path, const ExpenseRecord *records, int count);
double config_load_budget(const char *json_path);

#endif
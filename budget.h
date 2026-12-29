#ifndef BUDGET_H
#define BUDGET_H

typedef struct {
    int id;
    char date[16];      // 例如 "2026-12-29"
    char category[32];  // 例如 "Food"、"Transport"
    double amount;
    char note[64];
} ExpenseRecord;

// 自訂 library 統計與分析介面
double calc_total_amount(const ExpenseRecord *records, int count);
double calc_total_recursive(const ExpenseRecord *records, int count, int index);
int get_top3_expenses(const ExpenseRecord *records, int count, ExpenseRecord top3[3]);
int check_budget_alert(double total, double monthly_budget);

// 對齊既有簽章的檔案與設定介面
int export_to_csv(const char *csv_path, const ExpenseRecord *list, int count);
double load_monthly_budget(const char *json_path);
int save_monthly_budget(const char *json_path, double budget);

#endif

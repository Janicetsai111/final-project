#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "budget.h"
#include "sqlite3.h"

#define DB_FILE "budget.db"
#define CONFIG_FILE "config.json"
#define CSV_FILE "export.csv"

static void clear_input_buffer(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {}
}

static int init_db(sqlite3 **db) {
    if (sqlite3_open(DB_FILE, db) != SQLITE_OK) {
        printf("Cannot open DB: %s\n", sqlite3_errmsg(*db));
        return 0;
    }
    const char *sql =
        "CREATE TABLE IF NOT EXISTS expenses ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "date TEXT NOT NULL,"
        "category TEXT NOT NULL,"
        "amount REAL NOT NULL,"
        "note TEXT);";
    char *err = NULL;
    if (sqlite3_exec(*db, sql, NULL, NULL, &err) != SQLITE_OK) {
        printf("SQL error: %s\n", err);
        sqlite3_free(err);
        return 0;
    }
    return 1;
}

static void add_expense(sqlite3 *db) {
    char date[16], category[32], note[64];
    double amount = 0.0;

    printf("日期（年/月/日）: ");
    if (scanf("%15s", date) != 1) { clear_input_buffer(); return; }
    clear_input_buffer();

    printf("消費類別: ");
    if (scanf("%31s", category) != 1) { clear_input_buffer(); return; }
    clear_input_buffer();

    printf("花費金額: ");
    if (scanf("%lf", &amount) != 1 || amount <= 0.0) {
        printf("金額錯誤，請輸入大於 0 的數\n");
        clear_input_buffer();
        return;
    }
    clear_input_buffer();

    printf("備註: ");
    if (scanf("%63s", note) != 1) { strcpy(note, "-"); }
    clear_input_buffer();

    const char *sql = "INSERT INTO expenses (date, category, amount, note) VALUES (?, ?, ?, ?);";
    sqlite3_stmt *stmt = NULL;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, date, -1, SQLITE_STATIC);
        sqlite3_bind_text(stmt, 2, category, -1, SQLITE_STATIC);
        sqlite3_bind_double(stmt, 3, amount);
        sqlite3_bind_text(stmt, 4, note, -1, SQLITE_STATIC);
        if (sqlite3_step(stmt) == SQLITE_DONE) {
            printf("已儲存\n");
        } else {
            printf("寫入失敗: %s\n", sqlite3_errmsg(db));
        }
    }
    sqlite3_finalize(stmt);
}

static ExpenseRecord *load_all_records(sqlite3 *db, int *out_count) {
    *out_count = 0;
    const char *count_sql = "SELECT COUNT(*) FROM expenses;";
    sqlite3_stmt *stmt = NULL;
    int total_rows = 0;

    if (sqlite3_prepare_v2(db, count_sql, -1, &stmt, NULL) == SQLITE_OK) {
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            total_rows = sqlite3_column_int(stmt, 0);
        }
    }
    sqlite3_finalize(stmt);

    if (total_rows <= 0) {
        return NULL;
    }

    ExpenseRecord *list = (ExpenseRecord *)malloc(sizeof(ExpenseRecord) * (size_t)total_rows);
    if (list == NULL) {
        return NULL;
    }

    const char *select_sql = "SELECT id, date, category, amount, note FROM expenses;";
    if (sqlite3_prepare_v2(db, select_sql, -1, &stmt, NULL) == SQLITE_OK) {
        int idx = 0;
        while (sqlite3_step(stmt) == SQLITE_ROW && idx < total_rows) {
            list[idx].id = sqlite3_column_int(stmt, 0);
            const unsigned char *d = sqlite3_column_text(stmt, 1);
            const unsigned char *cat = sqlite3_column_text(stmt, 2);
            const unsigned char *n = sqlite3_column_text(stmt, 4);
            snprintf(list[idx].date, sizeof(list[idx].date), "%s", d ? (const char *)d : "-");
            snprintf(list[idx].category, sizeof(list[idx].category), "%s", cat ? (const char *)cat : "-");
            list[idx].amount = sqlite3_column_double(stmt, 3);
            snprintf(list[idx].note, sizeof(list[idx].note), "%s", n ? (const char *)n : "-");
            idx++;
        }
        *out_count = idx;
    }
    sqlite3_finalize(stmt);
    return list;
}

static void show_summary(sqlite3 *db, double monthly_budget) {
    int count = 0;
    ExpenseRecord *records = load_all_records(db, &count);
    if (records == NULL || count == 0) {
        printf("目前沒有消費記錄\n");
        free(records);
        return;
    }

    double total_iter = calc_total_amount(records, count);
    double total_rec = calc_total_recursive(records, count, 0);

    printf("\n=== Expense Summary (%d records) ===\n", count);
    printf("總花費：%.1f（迴圈／指標）｜遞迴驗證：%.1f\n", total_iter, total_rec);
    check_budget_alert(total_iter, monthly_budget);

    ExpenseRecord top3[3];
    int top_n = get_top3_expenses(records, count, top3);
    printf("\n--- Top %d 花費 ---\n", top_n);
    for (int i = 0; i < top_n; i++) {
        printf("%d. [%s] %s - %.1f (%s)\n",
               i + 1, top3[i].date, top3[i].category, top3[i].amount, top3[i].note);
    }
    free(records);
}

static void export_db_to_csv(sqlite3 *db) {
    int count = 0;
    ExpenseRecord *records = load_all_records(db, &count);
    if (records == NULL || count == 0) {
        printf("目前沒有消費記錄可匯出\n");
        free(records);
        return;
    }
    if (export_to_csv(CSV_FILE, records, count)) {
        printf("已將 %d 筆資料匯出至 %s\n", count, CSV_FILE);
    } else {
        printf("匯出 %s 失敗\n", CSV_FILE);
    }
    free(records);
}

int main(void) {
    sqlite3 *db = NULL;
    if (!init_db(&db)) {
        return 1;
    }

    double monthly_budget = load_monthly_budget(CONFIG_FILE);
    int choice = -1;

    while (choice != 0) {
        printf("\n==============================\n");
        printf(" Personal Budget CLI (Limit: %.1f)\n", monthly_budget);
        printf("==============================\n");
        printf("1. 新增消費紀錄\n");
        printf("2. 資料統計與前三大花費項目\n");
        printf("3. 設定每月預算\n");
        printf("4. 匯出資料\n");
        printf("0. 結束\n");
        printf("功能選擇: ");

        if (scanf("%d", &choice) != 1) {
            printf("請輸入有效數字\n");
            clear_input_buffer();
            choice = -1;
            continue;
        }
        clear_input_buffer();

        switch (choice) {
            case 1:
                add_expense(db);
                break;
            case 2:
                show_summary(db, monthly_budget);
                break;
            case 3: {
                double new_b = 0.0;
                printf("新預算: ");
                if (scanf("%lf", &new_b) == 1 && new_b > 0.0) {
                    monthly_budget = new_b;
                    if (save_monthly_budget(CONFIG_FILE, monthly_budget)) {
                        printf("已將 %s 中的預算更新為 %.1f\n", CONFIG_FILE, monthly_budget);
                    } else {
                        printf("寫入失敗\n");
                    }
                } else {
                    printf("請輸入大於 0 的數\n");
                }
                clear_input_buffer();
                break;
            }
            case 4:
                export_db_to_csv(db);
                break;
            case 0:
                printf("Bye!\n");
                break;
            default:
                printf("請重新輸入\n");
                break;
        }
    }

    sqlite3_close(db);
    return 0;
}
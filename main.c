#include <stdio.h>
#include <string.h>
#include "budget.h"

static void clear_input_buffer(void) {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {}
}

int main(void) {
    ExpenseRecord records[100];
    int count = 0;
    double budget = 10000.0;
    int choice = -1;

    while (1) {
        printf("\n=== 記帳 CLI（預算: %.0f）===\n", budget);
        printf("1. 新增紀錄\n2. 查總額與前三大\n3. 匯出 CSV\n4. 修改預算\n0. 離開\n請選擇: ");
        if (scanf("%d", &choice) != 1) {
            clear_input_buffer();
            printf("請輸入數字。\n");
            continue;
        }
        clear_input_buffer();

        switch (choice) {
            case 1: {
                if (count >= 100) {
                    printf("紀錄已滿。\n");
                    break;
                }
                ExpenseRecord r;
                r.id = count + 1;
                printf("日期 (YYYY-MM-DD): ");
                scanf("%15s", r.date);
                printf("類別: ");
                scanf("%31s", r.category);
                printf("金額: ");
                if (scanf("%lf", &r.amount) != 1 || r.amount < 0) {
                    clear_input_buffer();
                    printf("金額無效。\n");
                    break;
                }
                printf("備註: ");
                scanf("%63s", r.note);
                clear_input_buffer();

                records[count++] = r;
                printf("已新增（目前共 %d 筆）。\n", count);
                break;
            }
            case 2: {
                double total = budget_sum_recursive(records, count, 0);
                printf("總支出: %.2f\n", total);
                if (total > budget) {
                    printf("警示：已超過預算！\n");
                }
                budget_print_top3(records, count);
                break;
            }
            case 3:
                printf("CSV 匯出功能待接上組員 A 實作（目前 %d 筆）。\n", count);
                break;
            case 4:
                printf("輸入新預算: ");
                if (scanf("%lf", &budget) != 1 || budget < 0) {
                    clear_input_buffer();
                    printf("預算無效。\n");
                } else {
                    clear_input_buffer();
                    printf("已更新預算為 %.2f\n", budget);
                }
                break;
            case 0:
                return 0;
            default:
                printf("無效選項。\n");
                break;
        }
    }
}
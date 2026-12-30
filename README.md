# 錢包守門員 (Personal Budget CLI)

![Language](https://img.shields.io/badge/Language-C-blue)
![Database](https://img.shields.io/badge/Database-SQLite3-lightgrey)
![Config](https://img.shields.io/badge/Config-cJSON-green)

**國立臺北科技大學 電子工程系 (NTUT ECE) — 第 20 組期末專題**  
一套以 C 語言打造的輕量、免連網、無廣告且資料完全儲存於本地端的終端機（CLI）個人記帳與預算管理工具。

- **Demo 與專題簡報影片**：[YouTube 影片連結](http://www.youtube.com/watch?v=MsNC2ZA3gx4)
- **GitHub 專案連結**：[Janicetsai111/final-project](https://github.com/Janicetsai111/final-project.git)

---

## 製作動機

日常生活中存在許多小額支出（如餐費與交通費），然而市面上的記帳 App 往往功能繁雜、充滿廣告，或是要求註冊帳號並將個人消費紀錄上傳至雲端。因此，我們決定使用 C 語言開發一套 **純本地端、免費、無廣告** 的 CLI 記帳工具，讓使用者在終端機中就能快速記帳、追蹤每月預算上限、查看前三大花費項目（Top 3），並隨時一鍵匯出 CSV 進行後續分析。

---

## 核心功能

執行程式後，可透過互動式主選單操作以下功能：

1. **新增消費紀錄 (`case 1`)**  
   依序輸入日期（`年/月/日`）、消費類別、花費金額與備註，系統將自動寫入本地端 SQLite 資料庫並顯示「已儲存」。
2. **資料統計與前三大花費項目 (`case 2`)**  
   - 同時以 **迴圈（指標）** 與 **遞迴** 兩種方式加總總花費並進行交叉驗證，確保計算結果零誤差。
   - 即時比對每月預算上限，顯示目前預算狀態（如 `[Budget OK]` 或超支警示）。
   - 自動排序並列出花費金額最高的 **Top 3 項目**。
3. **設定每月預算 (`case 3`)**  
   輸入新的預算金額（含防呆驗證，必須為大於 0 的數字），系統會同步更新 `config.json`，回到主選單後立即生效。
4. **匯出資料 (`case 4`)**  
   免費內建一鍵匯出功能，將所有消費紀錄轉存為標準 `export.csv`（包含欄位：`ID`, `Date`, `Category`, `Amount`, `Note`），方便使用 Excel 或 Google 試算表進一步分析。
5. **結束程式 (`case 0`)**  
   印出 `Bye!` 並安全結束程式，返回終端機。

---

## 功能對比

| 功能項目 | 設定預算 | 無廣告 | 需付費解鎖進階功能 | 輸出三大支出 |
| :--- | :---: | :---: | :---: | :---: |
| 天天記帳 | ✅ | ❌ | ✅ | ✅ |
| 簡單記帳 (Smoney) | ✅ | ✅ | ✅ | ✅ |
| AndroMoney | ✅ | ❌ | ✅ | ✅ |
| **錢包守門員 (本專案)** | ✅ | ✅ | **完全免費** | ✅ |

---

## 系統架構與檔案說明

本專案採用模組化設計，透過共用的標頭檔 `budget.h` 定義統一的資料結構 `ExpenseRecord`，串接以下四個核心模組：

- **`main.c`**：主程式與 CLI 互動層，負責主選單顯示、使用者輸入接收與防呆、串接各模組。
- **`budget.c` / `budget.h`**：核心統計與計算模組，實作 `ExpenseRecord` 結構體、迴圈與遞迴總支出交叉驗證、預算狀態比對與 Top 3 排序。
- **`storage.c`**：本地資料庫與報表匯出模組，整合 `sqlite3` 管理 `budget.db` 的初始化與存取，並實作 `export.csv` 匯出。
- **`config_json.c` / `config_json.h`**：設定檔管理模組，整合 `cJSON` 讀寫 `config.json` 以管理每月預算上限（若設定檔遺失或格式異常會自動載入預設值）。

### 統一資料結構 (`ExpenseRecord`)

```c
typedef struct {
    int id;             // 唯一編號（資料庫主鍵）
    char date[16];      // 消費日期 (如 "2026-12-28")
    char category[32];  // 消費類別 (如 "飲食"、"交通"、"休閒")
    double amount;      // 花費金額 (浮點數確保精確度)
    char note[64];      // 備註說明
} ExpenseRecord;

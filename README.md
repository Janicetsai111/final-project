# 本地端個人記帳與餐費分析 CLI 工具

結合 C 語言 CLI 選單、自訂統計函式庫與本地端資料儲存（SQLite / cJSON / CSV 匯出）的簡易個人記帳工具。

## 功能列表
- 新增支出紀錄（日期、類別、金額、備註）
- 查詢總支出與前三大支出紀錄
- 預算設定與超支警示
- 匯出 CSV 紀錄檔

## 三人分工
- **組員 A** (`feat/db-json`)：SQLite 資料庫讀寫、cJSON 設定檔讀取、CSV 匯出
- **組員 B** (`feat/budget-lib`)：自訂 library（`budget.c`）、遞迴加總與前三大統計邏輯
- **組員 C** (`feat/cli-flow`)：CLI 主選單流程、模組整合、GitHub 管理、README / PPT / 示範影片

## 如何編譯與執行
```bash
# 待組員 A、B 模組整合完成後更新完整編譯指令
gcc main.c budget.c storage.c -o app
./app
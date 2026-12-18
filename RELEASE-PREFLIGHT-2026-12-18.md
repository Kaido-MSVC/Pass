# Pass-SSL v2.2.7 發布前檢查

檢查日期為 2026-12-18。原始碼基準為 `2aa266129c0918f0efcdc4532cbb3537b72c3380`，與已公開的 `v2.2.7` 標籤指向相同。檢查涵蓋專案建置、相依套件版本與公告、一般防禦性安全審查，以及既有發布檔的完整性。

**判定：既有 v2.2.7 的本次檢查通過。** 上游沒有可套用的較新正式版或更新提交，因此本次僅提交檢查紀錄。

## 相依套件

| 元件 | 核對結果 |
| --- | --- |
| Qt | 維持 **6.12.1**，官方 6.12 系列目前最新正式版。可攜包的 9 個 Qt DLL 與本機同版 SDK 檔案逐一比對 SHA-256，相符。[Qt 官方版本目錄](https://download.qt.io/official_releases/qt/6.12/) |
| OpenSSL | 維持 **4.1.1**，上游最新正式版。建置、可攜包與本機 SDK 的 `libcrypto-4-x64.dll` SHA-256 相符。授權與作者清單亦與本機發行套件相符。[OpenSSL 正式版](https://github.com/openssl/openssl/releases/tag/openssl-4.1.1) |
| zxcvbn-c | 維持 `4011582de2ee7885c8f29560f86716829cfdfd44`，與 `git ls-remote … HEAD` 核對相符。[zxcvbn-c 原始碼](https://github.com/tsyrogit/zxcvbn-c) |
| EFF Long Wordlist | 本機原始素材 SHA-256 與 `THIRD_PARTY_NOTICES.md` 記錄相符。 |
| Visual C++ 執行階段 | 既有可攜包內為 **14.52.37029.0**。本輪建置採用本機 MSVC **14.52.37025** 工具集目錄、Windows SDK **10.0.26100.0**、CMake **4.5.1**、Ninja **1.12.1**，組態為 C++23、x64 Release、`/MD`。 |

## 安全審查

- OpenSSL 4.1 的官方公告列出的近期修補已納入 4.1.1。Pass-SSL 以 `libcrypto` 的預設 provider 執行離線亂數產生。發布包沒有 `libssl`。[OpenSSL 4.1 安全公告](https://openssl-library.org/news/vulnerabilities-4.1/index.html)
- Qt **CVE-2026-124650** 涵蓋 6.12.1。公告指出載入特製彩色字型可能造成程式終止。Pass-SSL 的介面以名稱選用系統字型，沒有提供字型檔匯入或呼叫 `QFontDatabase::addApplicationFont`。本輪在正常使用入口未找到外來字型檔載入路徑。系統已安裝字型與 Qt 內部解析行為未做動態驗證。Qt 6.12.2 正式版可用後應重新評估。[Qt 字型安全公告](https://www.qt.io/blog/security-advisory-cve-2026-124650-qt)
- MSVC `/analyze:only` 涵蓋 `secure_random.cpp`、`main.cpp` 和 `strength_estimator.cpp`，共四項警告。C28301 來自 Windows SDK 與 Qt 標頭的 `HRESULT` 註釋，兩項 C6246 來自 zxcvbn-c 的區域變數遮蔽。C6385 指出分析器無法排除 `ChildLocs` 越界。另以實際生成的字典檢查全部 **84,251 個節點**及 **185,261 筆子節點索引**，各節點的位圖範圍、子節點索引區段與目標節點均在陣列內。此結果僅適用於本次生成的字典。
- `tools\build-asan.cmd` 通過，估算器完成 **582 組配置失敗注入**，計數器回到零，清除驗證通過，未出現 AddressSanitizer 錯誤。範圍為估算器測試執行檔。
- 指定的 Cloudflare Full Audit Mode（`quick`）未執行。環境未證實具備技能要求的作業系統隔離控制。本輪僅記錄一般防禦性審查，未發現已確認且影響正常使用路徑的新增漏洞。未覆蓋 Qt 字型解析器全文、整套 OpenSSL 或完整應用程式攻擊面。

## 發布檔

- 既有 ZIP 解壓後共 87 個檔案，10 份主要授權及聲明檔與來源一致。將 `PATH` 限制為 Windows 系統目錄，並指定不存在的 `OPENSSL_CONF` 與 `OPENSSL_MODULES`，執行封裝版 `Pass.exe --smoke-test` 回傳 0。
- 本機 ZIP 與安裝程式的 SHA-256 與 GitHub Release 的資產摘要相符。[Pass-SSL v2.2.7](https://github.com/Kaido-MSVC/Pass/releases/tag/v2.2.7)
  - `Pass-SSL-2.2.7-win64-portable.zip` · `b75f3171b3ad2cf5d86d236d4c3dce6564cb625a16252674052bdd2400264060`
  - `Pass-SSL-2.2.7-win64-setup.exe` · `f9f29d27b1ebcfe95a62363b7de3c2c674ded73442f53e0a2339c0a7d74b414d`
- 安裝器沿用既有 v2.2.7 的隔離測試證據（42/42）。本輪僅核對既有資產，未重做安裝、UAC 提權或全新 Windows VM 測試。

## 建置與回歸

- `build.cmd` 重新組態、增量建置及 CTest 均成功。CTest **12/12 組**通過，包含先前曾失敗的 `clipboardLockedExpiry`、剪貼簿結束流程、四種 DRBG、密碼與密語規則、機密資料生命週期及擷取保護。
- `tools\run-validation.ps1 -CollectOnly -SkipStress` 彙整同一次測試結果。基準 **87/87 項**通過，彙整共 267 項案例，0 項跳過。未另跑獨立壓力測試。本機摘要與機器可讀紀錄位於 `validation/release-preflight-2026-12-18/`。

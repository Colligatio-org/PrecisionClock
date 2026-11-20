# Precision Clock / 精密时钟

**Languages:** [简体中文](#简体中文) · [繁體中文](#繁體中文) · [English](#english) · [Deutsch](#deutsch) · [日本語](#日本語)

当前对外版本：2.0.0-rc1（见 [Releases](https://github.com/Colligatio-org/PrecisionClock/releases)）

---

<a id="简体中文"></a>
## 简体中文

轻量高精度系统时钟工具，提供图形界面与命令行双模式，用于查看、校准、管理系统时间与时区。源码完全开源，可自行审计。

**当前版本**：2.0.0-rc1 ｜ **下载**：https://github.com/Colligatio-org/PrecisionClock/releases/tag/v2.0.0-rc1-win

### 功能

- 高精度时间显示、UTC/本地时区切换
- 时区管理、时区预设
- 命令行批量操作，支持脚本调用
- 无后台常驻、无遥测、无联网收集用户数据

### 系统要求

- Windows 10 / Windows 11
- 无额外运行库依赖，单文件直接运行

### 第三方标识声明

本项目不捆绑任何第三方组件、广告、追踪程序。所有功能均为原生实现。

### 安全说明

本项目源代码全部公开，您可自行查阅、编译审计。
程序**不会**静默修改您的系统时间。
仅当您主动勾选相关选项时，软件会添加环境变量或设置开机自启动，您可随时在设置中关闭。
开源软件无法做到绝对零风险，建议您在测试环境先行验证。

### 许可

**GPL-3.0。** 详见 [LICENSE](LICENSE)。

### 数字签名说明

发布包提供 SHA256 校验值，可在 Release 页面核对，用于校验文件完整性。
如后续提供代码签名证书，签名信息将同步标注在 Release 中。

### 版本沿革

- **2.0.0-rc1**（当前）：GUI + CLI 双模式，优化毛玻璃效果，异常场景不再硬退出。
- **1.2.0**：上一稳定版。
- **1.1.0**：旧版存档。
- **Pclock TZ（历史独立项目）**：功能已合并至 2.0.0，不再单独更新。

链接：
https://github.com/Colligatio-org/PrecisionClock
https://github.com/Colligatio-org/PrecisionClock/releases

---

<a id="繁體中文"></a>
## 繁體中文

輕量高精度系統時鐘工具，提供圖形介面與命令列雙模式，用於檢視、校準、管理系統時間與時區。原始碼完全開放，可自行審計。

**當前版本**：2.0.0-rc1 ｜ **下載**：https://github.com/Colligatio-org/PrecisionClock/releases/tag/v2.0.0-rc1-win

### 功能

- 高精度時間顯示、UTC/本地時區切換
- 時區管理、時區預設
- 命令列批量操作，支援指令稿呼叫
- 不常駐背景、無遙測、不會聯網收集使用者資料

### 系統需求

- Windows 10 / Windows 11
- 無額外執行函式庫依賴，單一檔案直接執行

### 第三方標識聲明

本專案不捆綁任何第三方元件、廣告、追蹤程式。所有功能皆為原生實作。

### 安全說明

本專案原始碼全部公開，您可自行閱讀、編譯審查。
程式**不會**靜默修改您的系統時間。
僅當您主動勾選相關選項時，軟體會加入環境變數或設定開機自動啟動，您可隨時在設定中關閉。
開源軟體無法保證絕對零風險，建議先於測試環境驗證。

### 許可

**GPL-3.0。** 詳見 [LICENSE](LICENSE)。

### 數位簽章說明

發行套件提供 SHA256 雜湊值，可於 Release 頁面比對，確認檔案完整性。
若後續提供程式簽章憑證，簽章資訊將同步標註於 Release。

### 版本沿革

- **2.0.0-rc1**（目前）：GUI + CLI 雙模式，優化毛玻璃效果，異常情境不再直接結束程式。
- **1.2.0**：上一穩定版。
- **1.1.0**：舊版存檔。
- **Pclock TZ（歷史獨立專案）**：功能已合併至 2.0.0，不再單獨更新。

連結：
https://github.com/Colligatio-org/PrecisionClock
https://github.com/Colligatio-org/PrecisionClock/releases

---

<a id="english"></a>
## English

A lightweight high-precision system clock utility with both GUI and CLI, for viewing, calibrating and managing system time & time zones. Source code is fully open for audit.

**Current version**: 2.0.0-rc1 | **Downloads**: https://github.com/Colligatio-org/PrecisionClock/releases/tag/v2.0.0-rc1-win

### Features

- High-precision time display, UTC / local timezone switch
- Timezone management and presets
- Batch operations via CLI, script-friendly
- No background service, no telemetry, no data collection

### System Requirements

- Windows 10 / Windows 11
- No runtime dependencies, single executable

### Third-Party Notice

This project does not bundle third-party libraries, ads or trackers. All features are natively implemented.

### Security Statement

All source code is open. You may review and build it yourself.
This program **does not** silently modify your system time.
It only adds environment variables or enables auto-start when you explicitly check the corresponding options. You can disable them at any time.
Open-source software cannot be guaranteed risk-free. Test in sandbox first.

### License

**GPL-3.0.** See [LICENSE](LICENSE).

### Signature & Integrity

SHA256 checksum is available on Releases for integrity verification.
Code signing info will be added if signing certificate is available.

### Version History

- **2.0.0-rc1** (current): GUI + CLI dual mode, optimized glassmorphism effect, no longer exits on error scenarios.
- **1.2.0**: Last stable release.
- **1.1.0**: Legacy archive.
- **Pclock TZ (legacy separate project)**: Features merged into 2.0.0, no longer updated separately.

Links:
https://github.com/Colligatio-org/PrecisionClock
https://github.com/Colligatio-org/PrecisionClock/releases

---

<a id="deutsch"></a>
## Deutsch

Ein leichtes Hochpräzisions-Uhrwerkzeug mit GUI und CLI zum Anzeigen, Kalibrieren und Verwalten von Systemzeit und Zeitzonen. Der Quellcode ist vollständig offen und prüfbar.

**Aktuelle Version**: 2.0.0-rc1 | **Downloads**: https://github.com/Colligatio-org/PrecisionClock/releases/tag/v2.0.0-rc1-win

### Funktionen

- Hochgenaue Zeitanzeige, Umschaltung UTC / lokale Zeitzone
- Zeitzonenverwaltung und Voreinstellungen
- CLI für Skripte und Stapelverarbeitung
- Kein Hintergrunddienst, keine Telemetrie, keine Datenerfassung

### Systemvoraussetzungen

- Windows 10 / Windows 11
- Keine zusätzlichen Laufzeitbibliotheken, eine einzelne EXE

### Hinweis zu Drittkomponenten

Das Projekt bindet keine Drittbibliotheken, Werbung oder Tracker ein. Alle Funktionen sind nativ implementiert.

### Sicherheitshinweis

Der gesamte Quellcode ist öffentlich. Sie können ihn selbst prüfen und kompilieren.
Das Programm ändert Ihre Systemzeit **nicht** stillschweigend.
Es fügt nur dann Umgebungsvariablen hinzu oder aktiviert den Autostart, wenn Sie die entsprechenden Optionen ausdrücklich auswählen. Sie können dies jederzeit deaktivieren.
Keine Garantie für risikofreien Betrieb. Zuerst in einer Testumgebung prüfen.

### Lizenz

**GPL-3.0.** Siehe [LICENSE](LICENSE).

### Prüfsumme

SHA256-Werte auf der Releases-Seite zur Integritätsprüfung.
Signaturinformationen folgen, falls ein Zertifikat verwendet wird.

### Versionsverlauf

- **2.0.0-rc1** (aktuell): GUI + CLI Dualmodus, Glassmorphism-Effekt optimiert, beendet sich bei Fehlern nicht mehr.
- **1.2.0**: Letzte stabile Version.
- **1.1.0**: Alte Archivversion.
- **Pclock TZ (historisches Einzelprojekt)**: Funktionen nach 2.0.0 übernommen, keine separaten Updates mehr.

Links:
https://github.com/Colligatio-org/PrecisionClock
https://github.com/Colligatio-org/PrecisionClock/releases

---

<a id="日本語"></a>
## 日本語

軽量かつ高精度なシステム時計ツールです。GUI と CLI を備え、システム時刻・タイムゾーンの確認、校正、管理に使えます。ソースコードは完全公開、自主監査可能です。

**現在のバージョン**：2.0.0-rc1 ｜ **ダウンロード**：https://github.com/Colligatio-org/PrecisionClock/releases/tag/v2.0.0-rc1-win

### 機能

- 高精度時刻表示、UTC / ローカルタイムゾーン切替
- タイムゾーン管理、プリセット
- CLI によるスクリプト連携、一括操作
- 常駐なし、テレメトリなし、データ収集なし

### 動作環境

- Windows 10 / Windows 11
- 追加ランタイム不要、単一EXEで起動

### サードパーティに関する記載

本プロジェクトはサードパーティ製ライブラリ、広告、追跡プログラムを同梱していません。全機能ネイティブ実装です。

### セキュリティについて

ソースコードはすべて公開されており、自分でビルド・確認できます。
本プログラムはシステム時刻を**暗黙に変更しません**。
該当するオプションを明示的に選択した場合にのみ、環境変数の追加や自動起動を設定します。これらはいつでも無効にできます。
オープンソースにリスクゼロ保証はないため、事前にテスト環境で確認してください。

### ライセンス

**GPL-3.0。** 詳細は [LICENSE](LICENSE) を参照。

### 検証情報

Releases ページに SHA256 ハッシュを掲載、ファイルの完全性確認に使用できます。
コード署名証明書を使用する場合は別途記載します。

### バージョン履歴

- **2.0.0-rc1**（現在）：GUI + CLI デュアルモード、ガラス効果を最適化、異常時に強制終了しない。
- **1.2.0**：前回の安定版。
- **1.1.0**：旧版アーカイブ。
- **Pclock TZ（旧・独立プロジェクト）**：機能は 2.0.0 に統合、単独更新は終了。

リンク：
https://github.com/Colligatio-org/PrecisionClock
https://github.com/Colligatio-org/PrecisionClock/releases

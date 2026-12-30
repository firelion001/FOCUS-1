#pragma once
#include <QString>
#include <QHash>
#include <QLocale>
#include <array>

// 簡單的多語系：每個字串用一個 key，對應「中文 / English / Bahasa Indonesia」三種翻譯
// 用法：TR("newTask") → 依目前語言回傳 "+ 新增任務" / "+ New task" / "+ Tugas baru"
namespace I18n {

enum Lang { Zh = 0, En = 1, Id = 2 };

// 目前使用的語言（整個程式共用一份）
inline Lang &current() { static Lang l = Zh; return l; }

// 電腦的系統語言：中文 → 中文、印尼文 → 印尼文、其他 → 英文
inline Lang systemLang() {
    switch (QLocale::system().language()) {
    case QLocale::Chinese:    return Zh;
    case QLocale::Indonesian: return Id;
    default:                  return En;
    }
}

// 語言選單上顯示的名稱（固定用該語言本身的寫法，不管目前介面是哪種語言）
inline QString nativeName(Lang l) {
    switch (l) {
    case Zh: return QStringLiteral("繁體中文");
    case En: return QStringLiteral("English");
    case Id: return QStringLiteral("Bahasa Indonesia");
    }
    return {};
}

using Row = std::array<QString, 3>;   // { 中文, English, Indonesia }

inline const QHash<QString, Row> &table() {
    static const QHash<QString, Row> t = {
        // ---- 上方按鈕 ----
        {"settings",     {"⚙ 設定", "⚙ Settings", "⚙ Pengaturan"}},
        {"mini",         {"⧉ 小視窗", "⧉ Mini", "⧉ Mini"}},
        {"miniTip",      {"開啟置頂小視窗（雙擊小視窗可回到這裡）",
                          "Open the always-on-top mini timer (double-click it to come back)",
                          "Buka timer mini di atas jendela lain (klik dua kali untuk kembali)"}},
        {"themeSystem",  {"◐ 跟隨系統 ▾", "◐ System ▾", "◐ Ikuti sistem ▾"}},
        {"themeLight",   {"☀ 淺色 ▾", "☀ Light ▾", "☀ Terang ▾"}},
        {"themeDark",    {"☾ 深色 ▾", "☾ Dark ▾", "☾ Gelap ▾"}},
        {"menuSystem",   {"跟隨系統", "Follow system", "Ikuti sistem"}},
        {"menuLight",    {"淺色", "Light", "Terang"}},
        {"menuDark",     {"深色", "Dark", "Gelap"}},

        {"noTask",       {"無任務", "No task", "Tidak ada tugas"}},

        // ---- 計時按鈕 ----
        {"pauseTip",     {"開始／暫停", "Start / Pause", "Mulai / Jeda"}},
        {"doneTip",      {"完成並記錄時間", "Finish and record the time", "Selesai dan catat waktu"}},

        // ---- 任務清單 ----
        {"newTask",      {"+ 新增任務", "+ New task", "+ Tugas baru"}},
        {"checkTip",     {"勾選表示完成，再按一次可取消", "Check to finish, click again to undo",
                          "Centang untuk selesai, klik lagi untuk membatalkan"}},
        {"spinTip",      {"可直接輸入分鐘數", "Type the minutes directly", "Ketik jumlah menit langsung"}},
        {"deleteTip",    {"刪除任務", "Delete task", "Hapus tugas"}},
        {"markDone",     {"標記完成", "Mark as done", "Tandai selesai"}},
        {"undoDone",     {"取消完成", "Mark as not done", "Batalkan selesai"}},
        {"deleteTask",   {"刪除任務", "Delete task", "Hapus tugas"}},
        {"doneNoTime",   {"已完成（未計時）", "Done (not timed)", "Selesai (tanpa waktu)"}},
        {"doneResult",   {"預估 %1 分 → 實際 %2 分（%3%4）", "Est. %1 min → actual %2 min (%3%4)",
                          "Perkiraan %1 mnt → aktual %2 mnt (%3%4)"}},

        // ---- 新增任務視窗 ----
        {"addTitle",     {"新增任務", "New task", "Tugas baru"}},
        {"taskName",     {"任務名稱：", "Task name:", "Nama tugas:"}},
        {"namePh",       {"例如：機統習題 Ch5", "e.g. Statistics homework Ch5", "mis. PR Statistika Bab 5"}},
        {"estimate",     {"預估時間：", "Estimate:", "Perkiraan:"}},
        {"minSuffix",    {" 分鐘", " min", " menit"}},
        {"add",          {"新增", "Add", "Tambah"}},
        {"cancel",       {"取消", "Cancel", "Batal"}},

        // ---- 刪除確認 ----
        {"delConfirm",   {"確定要刪除「%1」嗎？", "Delete \"%1\"?", "Hapus \"%1\"?"}},
        {"delRunning",   {"這個任務正在計時，刪除後計時會停止，時間不會被記錄。",
                          "This task is being timed. Deleting it stops the timer and the time won't be recorded.",
                          "Tugas ini sedang dihitung. Jika dihapus, timer berhenti dan waktunya tidak dicatat."}},
        {"delete",       {"刪除", "Delete", "Hapus"}},

        // ---- 歷史紀錄 ----
        {"history",      {"◷ 歷史紀錄", "◷ History", "◷ Riwayat"}},
        {"historyTitle", {"歷史紀錄", "History", "Riwayat"}},
        {"colTask",      {"任務", "Task", "Tugas"}},
        {"colActual",    {"實際", "Actual", "Aktual"}},
        {"colEstimate",  {"預估", "Estimate", "Perkiraan"}},
        {"colTime",      {"完成於", "Finished", "Selesai"}},
        {"today",        {"今天", "Today", "Hari ini"}},
        {"taskCount",    {"%1 項任務", "%1 tasks", "%1 tugas"}},
        {"noHistory",    {"還沒有紀錄，完成一個有計時的任務就會出現在這裡",
                          "No records yet. Finish a timed task and it will show up here.",
                          "Belum ada riwayat. Selesaikan tugas yang dihitung waktunya dan akan muncul di sini."}},
        {"historySummary",{"共 %1 天，累計 %2", "%1 days, %2 in total", "%1 hari, total %2"}},
        {"durHM",        {"%1 小時 %2 分", "%1 h %2 min", "%1 j %2 mnt"}},
        {"durM",         {"%1 分", "%1 min", "%1 mnt"}},
        {"durS",         {"%1 秒", "%1 s", "%1 dtk"}},

        // ---- 設定視窗 ----
        {"settingsTitle",{"設定", "Settings", "Pengaturan"}},
        {"language",     {"語言：", "Language:", "Bahasa:"}},
        {"langSystem",   {"跟隨系統", "Follow system", "Ikuti sistem"}},
        {"close",        {"關閉", "Close", "Tutup"}},
    };
    return t;
}

inline QString tr(const char *key) {
    const auto it = table().constFind(QString::fromLatin1(key));
    if (it == table().constEnd()) return QString::fromLatin1(key);   // 找不到就直接顯示 key，方便除錯
    return (*it)[current()];
}

} // namespace I18n

// 全域的簡短寫法（用函式不用巨集，避免跟 Qt 標頭檔裡的名稱衝突）
inline QString TR(const char *key) { return I18n::tr(key); }

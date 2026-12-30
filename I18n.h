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
                          "Buka pengatur waktu mini di atas jendela lain (klik dua kali untuk kembali)"}},
        {"menuSystem",   {"跟隨系統", "Follow system", "Ikuti sistem"}},
        {"menuLight",    {"淺色", "Light", "Terang"}},
        {"menuDark",     {"深色", "Dark", "Gelap"}},

        {"noTask",       {"無任務", "No task", "Tidak ada tugas"}},
        // ---- 休息計時 ----
        {"breakStart",   {"☕ 休息 %1 分鐘", "☕ Take a %1 min break", "☕ Istirahat %1 menit"}},
        {"breakEnd",     {"結束休息", "End break", "Akhiri istirahat"}},
        {"resting",      {"休息中", "On a break", "Sedang istirahat"}},
        {"restUntil",    {"休息到 %1", "Break until %1", "Istirahat sampai %1"}},
        {"breakOver",    {"休息結束，繼續加油", "Break's over. Ready to go?", "Waktu istirahat selesai"}},
        {"breakField",   {"休息時間", "Break length", "Durasi istirahat"}},
        {"breakOff",     {"關閉", "Off", "Nonaktif"}},
        // ---- 共讀房間 ----
        {"room",         {"👥 房間", "👥 Room", "👥 Ruang"}},
        {"roomTip",      {"共讀房間：和組員互相看到專注狀態", "Study room: see each other's focus status",
                          "Ruang belajar: saling melihat status fokus"}},
        {"roomTitle",    {"共讀房間", "Study room", "Ruang belajar"}},
        {"roomCreate",   {"建立房間", "Create room", "Buat ruang"}},
        {"roomJoin",     {"加入房間", "Join room", "Gabung ruang"}},
        {"roomShareCode",{"把代碼傳給組員", "Share this code with your group", "Bagikan kode ini kepada kelompok Anda"}},
        {"roomCodeField",{"房間代碼", "Room code", "Kode ruang"}},
        {"copy",         {"複製", "Copy", "Salin"}},
        {"copied",       {"已複製", "Copied", "Tersalin"}},
        {"roomEnter",    {"進入房間", "Enter room", "Masuk ruang"}},
        {"roomJoinBtn",  {"加入", "Join", "Gabung"}},
        {"roomConnecting",{"連線中…", "Connecting…", "Menghubungkan…"}},
        {"roomErrNotFound",{"找不到房間 %1，請確認在同一個 Wi‑Fi", "Room %1 not found. Make sure you're on the same Wi‑Fi.",
                          "Ruang %1 tidak ditemukan. Pastikan Anda berada di Wi‑Fi yang sama."}},
        {"roomErrFull",  {"房間已滿（8/8）", "The room is full (8/8)", "Ruang sudah penuh (8/8)"}},
        {"roomErrNet",   {"無法建立連線，請檢查網路或防火牆", "Could not connect. Check the network or firewall.",
                          "Tidak dapat terhubung. Periksa jaringan atau firewall."}},
        {"roomSub",      {"代碼 %1 · %2/%3 人", "Code %1 · %2/%3", "Kode %1 · %2/%3 orang"}},
        {"roomStats",    {"專注 %1 · 逾時 %2 · 暫停 %3", "Focus %1 · Over %2 · Paused %3", "Fokus %1 · Lewat %2 · Jeda %3"}},
        {"me",           {"我", "me", "saya"}},
        {"offline",      {"離線", "Offline", "Offline"}},
        {"idle",         {"未開始", "Not started", "Belum mulai"}},
        {"roomHide",     {"收起", "Hide", "Sembunyikan"}},
        {"roomLeave",    {"離開房間", "Leave room", "Keluar dari ruang"}},
        {"leaveHostNote",{"你是房主，離開後房間會關閉，其他人也會一起離開。", "You're the host. Leaving closes the room for everyone.",
                          "Anda adalah pembuat ruang. Jika Anda keluar, ruang akan ditutup untuk semua anggota."}},
        {"leaveGuestNote",{"離開後就不會再看到大家的狀態。", "You won't see the others' status after leaving.",
                          "Setelah keluar, Anda tidak akan melihat status anggota lain."}},
        {"leave",        {"離開", "Leave", "Keluar"}},
        {"pokeTip",      {"戳一下提醒他", "Nudge", "Ingatkan"}},
        {"pokeSent",     {"已提醒（30 秒後可以再戳）", "Sent (you can nudge again in 30 s)", "Terkirim (dapat diingatkan lagi setelah 30 detik)"}},
        {"pokedBy",      {"%1 戳了你一下", "%1 nudged you", "%1 mengingatkan Anda"}},
        {"roomClosed",   {"房間已關閉", "The room was closed", "Ruang telah ditutup"}},
        {"nickTitle",    {"你的暱稱", "Your nickname", "Nama panggilan Anda"}},
        {"nickNote",     {"房間裡的人會看到這個名字", "Others in the room will see this name", "Anggota ruang akan melihat nama ini"}},
        {"next",         {"下一步", "Next", "Lanjut"}},
        {"nickField",    {"房間暱稱", "Room nickname", "Nama panggilan"}},
        {"notifyField",  {"Windows 通知", "Windows notifications", "Notifikasi Windows"}},
        {"overNotify",   {"「%1」已超過預估時間", "“%1” is over the estimated time", "“%1” telah melewati perkiraan waktu"}},
        {"trayShow",     {"顯示 FOCUS-1", "Show FOCUS-1", "Tampilkan FOCUS-1"}},
        {"trayQuit",     {"結束", "Quit", "Keluar"}},
        {"endAt",        {"預計 %1 完成", "Done by %1", "Perkiraan selesai %1"}},
        {"overBy",       {"已超過 %1 分鐘 · 現在 %2", "%1 min over · now %2", "Lewat %1 menit · sekarang %2"}},
        {"overJust",     {"剛超過 · 現在 %1", "Just over · now %1", "Baru saja lewat · sekarang %1"}},

        // ---- 計時按鈕 ----
        {"pauseTip",     {"開始／暫停", "Start / Pause", "Mulai / Jeda"}},
        {"doneTip",      {"完成並記錄時間", "Finish and record the time", "Selesai dan catat waktu"}},

        // ---- 任務清單 ----
        {"newTask",      {"+ 新增任務", "+ New task", "+ Tugas baru"}},
        {"checkTip",     {"勾選表示完成，再按一次可取消", "Check to finish, click again to undo",
                          "Centang untuk selesai, klik lagi untuk membatalkan"}},
        {"spinTip",      {"可直接輸入分鐘數", "Type the minutes directly", "Masukkan jumlah menit secara langsung"}},
        {"deleteTip",    {"刪除任務", "Delete task", "Hapus tugas"}},
        {"markDone",     {"標記完成", "Mark as done", "Tandai selesai"}},
        {"undoDone",     {"取消完成", "Mark as not done", "Batalkan selesai"}},
        {"deleteTask",   {"刪除任務", "Delete task", "Hapus tugas"}},
        {"moveUp",       {"上移", "Move up", "Pindahkan ke atas"}},
        {"moveDown",     {"下移", "Move down", "Pindahkan ke bawah"}},
        {"dragTip",      {"按住拖曳可以調整順序", "Drag to reorder", "Seret untuk mengubah urutan"}},
        {"doneNoTime",   {"已完成（未計時）", "Done (not timed)", "Selesai (tanpa waktu)"}},
        {"doneResult",   {"預估 %1 分 → 實際 %2 分（%3%4）", "Est. %1 min → actual %2 min (%3%4)",
                          "Perkiraan %1 mnt → aktual %2 mnt (%3%4)"}},

        // ---- 新增任務視窗 ----
        {"addTitle",     {"新增任務", "New task", "Tugas baru"}},
        {"taskName",     {"任務：", "Task:", "Tugas:"}},
        {"namePh",       {"例如：機統習題（打字會出現做過的任務）", "e.g. Statistics homework (past tasks pop up as you type)",
                          "contoh: Tugas Statistika (tugas sebelumnya akan muncul saat mengetik)"}},
        {"detail",       {"這次要做：", "This time:", "Bagian ini:"}},
        {"detailPh",     {"例如：Ch5 習題 1–10（可不填）", "e.g. Ch5 exercises 1–10 (optional)",
                          "contoh: Bab 5 soal 1–10 (opsional)"}},
        {"myEstimate",   {"我預估：", "My estimate:", "Perkiraan saya:"}},
        {"difficulty",   {"難度：", "Difficulty:", "Tingkat:"}},
        {"diffEasy",     {"簡單", "Easy", "Mudah"}},
        {"diffNormal",   {"普通", "Normal", "Sedang"}},
        {"diffHard",     {"困難", "Hard", "Sulit"}},
        {"sugTitle",     {"建議 %1 分", "Suggested: %1 min", "Saran: %1 mnt"}},
        {"sugRange",     {"（%1–%2 分）", " (%1–%2 min)", " (%1–%2 mnt)"}},
        {"lineUser",     {"你的預估 %1 分 × %2 %3 = %4 分", "Your estimate %1 min × %2 %3 = %4 min",
                          "Perkiraan Anda %1 mnt × %2 %3 = %4 mnt"}},
        {"learned",      {"（倍率從你的紀錄學來）", " (rate learned from your records)", " (rasio dipelajari dari catatan Anda)"}},
        {"lineHistory",  {"過去 %1 筆「%2」換算成%3 = %4 分", "%1 past record(s) of “%2” scaled to %3 = %4 min",
                          "%1 catatan “%2” disesuaikan ke %3 = %4 mnt"}},
        {"lineWeight",   {"依紀錄數加權：紀錄 %1%、你的預估 %2%", "Weighted by record count: records %1%, your estimate %2%",
                          "Bobot berdasarkan jumlah catatan: catatan %1%, perkiraan Anda %2%"}},
        {"lineNoHistory",{"還沒有這個任務的紀錄，先依難度調整你的預估", "No records for this task yet — adjusted by difficulty only",
                          "Belum ada catatan untuk tugas ini — hanya disesuaikan berdasarkan tingkat kesulitan"}},
        {"useSuggest",   {"使用 %1 分", "Use %1 min", "Menggunakan %1 mnt"}},
        {"keepMine",     {"維持我的 %1 分", "Keep my %1 min", "Mempertahankan %1 mnt"}},
        {"colDiff",      {"難度", "Difficulty", "Tingkat"}},
        {"timesDone",    {"%1 次", "%1×", "%1×"}},
        {"estimate",     {"預估時間：", "Estimate:", "Perkiraan:"}},
        {"minSuffix",    {" 分鐘", " min", " menit"}},
        {"add",          {"新增", "Add", "Tambah"}},
        {"cancel",       {"取消", "Cancel", "Batal"}},

        // ---- 刪除確認 ----
        {"delConfirm",   {"確定要刪除「%1」嗎？", "Delete \"%1\"?", "Hapus \"%1\"?"}},
        {"delRunning",   {"這個任務正在計時，刪除後計時會停止，時間不會被記錄。",
                          "This task is being timed. Deleting it stops the timer and the time won't be recorded.",
                          "Waktu tugas ini sedang dihitung. Jika dihapus, pengatur waktu akan berhenti dan waktunya tidak akan dicatat."}},
        {"delete",       {"刪除", "Delete", "Hapus"}},
        {"delNote",      {"刪除後無法復原，這項任務會從清單移除。",
                          "This can't be undone. The task will be removed from the list.",
                          "Tidak bisa dibatalkan. Tugas akan dihapus dari daftar."}},
        {"quoteName",    {"「%1」", "“%1”", "“%1”"}},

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
                          "Belum ada riwayat. Tugas yang diselesaikan dengan pengatur waktu akan ditampilkan di sini."}},
        {"historyTip",   {"在紀錄或日期上按右鍵（或選取後按 Delete）可以刪除",
                          "Right-click a record or date (or select it and press Delete) to delete it",
                          "Klik kanan pada catatan atau tanggal (atau pilih lalu tekan Delete) untuk menghapus"}},
        {"delRecord",    {"刪除這筆紀錄", "Delete this record", "Hapus catatan ini"}},
        {"delDay",       {"刪除這一天的紀錄（%1 筆）", "Delete this day's records (%1)", "Hapus catatan pada tanggal ini (%1)"}},
        {"delRecordTitle",{"刪除紀錄", "Delete record", "Hapus catatan"}},
        {"delDayTitle",  {"刪除整天紀錄", "Delete day", "Hapus catatan satu hari"}},
        {"delRecordNote",{"這筆紀錄會從歷史紀錄和智慧預估中移除，無法復原。",
                          "This record will be removed from history and smart estimates. This can't be undone.",
                          "Catatan ini akan dihapus dari riwayat dan perkiraan pintar. Tindakan ini tidak dapat dibatalkan."}},
        {"delDayNote",   {"這一天的 %1 筆紀錄都會刪除，無法復原。",
                          "All %1 records from this day will be deleted. This can't be undone.",
                          "Seluruh %1 catatan pada tanggal ini akan dihapus. Tindakan ini tidak dapat dibatalkan."}},
        {"historySummary",{"共 %1 天，累計 %2", "%1 days, %2 in total", "%1 hari, total %2"}},
        {"durHM",        {"%1 小時 %2 分", "%1 h %2 min", "%1 j %2 mnt"}},
        {"durM",         {"%1 分", "%1 min", "%1 mnt"}},
        {"durS",         {"%1 秒", "%1 s", "%1 dtk"}},

        // ---- 新版視窗 ----
        {"taskField",    {"任務", "Task", "Tugas"}},
        {"detailField",  {"這次要做", "This time", "Bagian ini"}},
        {"myEstField",   {"我預估", "My estimate", "Perkiraan saya"}},
        {"diffField",    {"難度", "Difficulty", "Tingkat"}},
        {"minWord",      {"分", "min", "mnt"}},
        {"minUnit",      {"%1 分", "%1 min", "%1 mnt"}},
        {"rangeShort",   {"（%1–%2）", "(%1–%2)", "(%1–%2)"}},
        {"smartSuggest", {"智慧建議", "Smart estimate", "Perkiraan pintar"}},
        {"howCalc",      {"怎麼算的", "How it's calculated", "Cara hitung"}},
        {"useSuggestShort", {"使用建議", "Use suggestion", "Menggunakan saran"}},
        {"keepMineShort",{"維持我的", "Keep mine", "Mempertahankan perkiraan sebelumnya"}},
        {"general",      {"一般", "General", "Umum"}},
        {"appearanceSec",{"外觀", "Appearance", "Tampilan"}},
        {"dataSec",      {"資料", "Data", "Data"}},
        {"languageField",{"語言", "Language", "Bahasa"}},
        {"uiSize",       {"介面大小", "Interface size", "Ukuran tampilan"}},
        {"sizeStandard", {"標準（跟隨 Windows）", "Standard (system)", "Standar (sistem)"}},
        {"restartNote",  {"重新開啟後生效", "Takes effect after restart", "Berlaku setelah aplikasi dimulai ulang"}},
        {"restartNow",   {"立即重新開啟", "Restart now", "Mulai ulang sekarang"}},
        {"themeSystemShort", {"跟隨系統", "System", "Sistem"}},
        {"demoField",    {"示範資料", "Demo data", "Data contoh"}},
        {"demoNoteShort",{"本學期 9 科、36 筆範例。關掉只刪範例，不影響自己的紀錄。",
                          "36 samples from 9 courses. Turning it off removes only the samples.",
                          "36 contoh dari 9 mata kuliah. Jika dinonaktifkan, hanya data contoh yang dihapus."}},
        {"clearAll",     {"清除所有紀錄", "Clear all records", "Hapus semua catatan"}},
        {"clearBtn",     {"清除…", "Clear…", "Hapus…"}},
        {"clearNote",    {"所有歷史紀錄（包含範例）都會刪除，無法復原。",
                          "All history, including samples, will be deleted. This can't be undone.",
                          "Semua riwayat, termasuk contoh, akan dihapus. Tidak bisa dibatalkan."}},
        {"clear",        {"清除", "Clear", "Hapus"}},
        {"done",         {"完成", "Done", "Selesai"}},
        {"version",      {"FOCUS-1 v1.0 · 第 4 組", "FOCUS-1 v1.0 · Group 4", "FOCUS-1 v1.0 · Kelompok 4"}},
        // ---- 設定視窗 ----
        {"settingsTitle",{"設定", "Settings", "Pengaturan"}},
        {"language",     {"語言：", "Language:", "Bahasa:"}},
        {"demoData",     {"示範資料：", "Demo data:", "Data contoh:"}},
        {"demoCheck",    {"載入本學期範例紀錄", "Load this semester's sample records", "Muat catatan contoh semester ini"}},
        {"demoNote",     {"9 科、36 筆讀書紀錄，可用來看歷史紀錄和智慧預估。關掉時只會刪除範例，不影響你自己的紀錄。",
                          "36 study records across 9 courses, for trying History and smart estimates. Turning it off removes only the samples, never your own records.",
                          "36 catatan belajar dari 9 mata kuliah untuk mencoba Riwayat dan perkiraan pintar. Jika dinonaktifkan, hanya data contoh yang dihapus, bukan catatan Anda."}},
        {"appearance",   {"外觀：", "Appearance:", "Tampilan:"}},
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

#pragma once
#include <QString>
#include <QDateTime>
#include <QList>

// 歷史紀錄：每完成一個有計時的任務，就存一筆到 SQLite
// 資料庫放在使用者的應用程式資料夾（例如 Windows 的 AppData），關掉程式也不會消失
namespace History {

struct Record {
    QString name;          // 任務（類別），例如「機統習題」
    QString detail;        // 這次做的部分，例如「Ch5 習題 1–10」
    int difficulty = 2;    // 難度：1 簡單、2 普通、3 困難
    int estimate = 0;      // 最後採用的預估秒數
    int userEstimate = 0;  // 使用者自己估的秒數（0 = 沒有存）
    int suggested = 0;     // 系統建議的秒數（0 = 沒有建議）
    int actual = 0;        // 實際秒數
    QDateTime finishedAt = {};  // 完成時間
    bool sample = false;   // 是不是示範資料（關掉示範時只刪這些）
    int id = -1;           // 資料庫編號，-1 = 還沒存

    QString displayName() const { return detail.isEmpty() ? name : name + " · " + detail; }
};

struct NameCount { QString name; int count = 0; };   // 任務名稱、做過幾次

bool open();                                // 程式啟動時開啟（沒有就建立）
int  add(const Record &r);                  // 新增一筆（沒給完成時間就填現在），回傳編號
void remove(const QList<int> &ids);         // 刪除一筆或多筆
QList<Record> all();                        // 全部紀錄，新的在前
QList<Record> byName(const QString &name);  // 同一個任務的紀錄，舊的在前
QList<NameCount> taskNames();               // 做過的任務名稱，最近用過的在前
void clearAll();                            // 刪除全部紀錄

// 示範資料（本學期各科的範例紀錄，在設定裡開關）
void loadSampleData();
void clearSampleData();                     // 只刪示範資料，不動自己的紀錄
bool hasSampleData();

} // namespace History

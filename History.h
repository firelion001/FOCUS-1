#pragma once
#include <QString>
#include <QDateTime>
#include <QList>

// 歷史紀錄：每完成一個有計時的任務，就存一筆到 SQLite
// 資料庫放在使用者的應用程式資料夾（例如 Windows 的 AppData），關掉程式也不會消失
namespace History {

struct Record {
    int id = -1;
    QString name;          // 任務名稱
    int estimate = 0;      // 預估秒數
    int actual = 0;        // 實際秒數
    QDateTime finishedAt;  // 完成時間
};

bool open();                                              // 程式啟動時開啟（沒有就建立）
int  add(const QString &name, int estimate, int actual);  // 新增一筆，回傳 id
void remove(int id);                                      // 刪除一筆（取消完成時用）
QList<Record> all();                                      // 全部紀錄，新的在前

} // namespace History

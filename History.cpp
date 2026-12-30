#include "History.h"
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QStandardPaths>
#include <QDir>
#include <QVariant>
#include <QDebug>

namespace History {

bool open() {
    // 資料庫檔案位置：…/AppData/Roaming/Group4/FOCUS-1/focus1.db（Windows）
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);

    QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE");
    db.setDatabaseName(dir + "/focus1.db");
    if (!db.open()) {
        qWarning() << "無法開啟資料庫：" << db.lastError().text();
        return false;
    }

    // 第一次執行時建立資料表
    QSqlQuery q;
    q.exec("CREATE TABLE IF NOT EXISTS records ("
           "  id          INTEGER PRIMARY KEY AUTOINCREMENT,"
           "  name        TEXT    NOT NULL,"
           "  estimate    INTEGER NOT NULL,"    // 秒
           "  actual      INTEGER NOT NULL,"    // 秒
           "  finished_at TEXT    NOT NULL"     // ISO 格式，例如 2026-12-12T10:58:00
           ")");
    return true;
}

int add(const QString &name, int estimate, int actual) {
    QSqlQuery q;
    // 用 ? 佔位再綁定值，任務名稱裡有引號也不會出錯（也能防 SQL injection）
    q.prepare("INSERT INTO records (name, estimate, actual, finished_at) VALUES (?, ?, ?, ?)");
    q.addBindValue(name);
    q.addBindValue(estimate);
    q.addBindValue(actual);
    q.addBindValue(QDateTime::currentDateTime().toString(Qt::ISODate));
    if (!q.exec()) {
        qWarning() << "寫入紀錄失敗：" << q.lastError().text();
        return -1;
    }
    return q.lastInsertId().toInt();
}

void remove(int id) {
    if (id < 0) return;
    QSqlQuery q;
    q.prepare("DELETE FROM records WHERE id = ?");
    q.addBindValue(id);
    q.exec();
}

QList<Record> all() {
    QList<Record> list;
    QSqlQuery q("SELECT id, name, estimate, actual, finished_at FROM records "
                "ORDER BY finished_at DESC");
    while (q.next()) {
        Record r;
        r.id = q.value(0).toInt();
        r.name = q.value(1).toString();
        r.estimate = q.value(2).toInt();
        r.actual = q.value(3).toInt();
        r.finishedAt = QDateTime::fromString(q.value(4).toString(), Qt::ISODate);
        list << r;
    }
    return list;
}

} // namespace History

#include "History.h"
#include <QtSql>

namespace History {

// 執行一句 SQL。值用 ? 佔位再填入，任務名稱裡有引號也不會出錯（也能防 SQL injection）
static QSqlQuery run(const QString &sql, const QVariantList &values = {}) {
    QSqlQuery q;
    q.prepare(sql);
    for (const QVariant &v : values) q.addBindValue(v);
    if (!q.exec()) qWarning() << "SQL 執行失敗：" << q.lastError().text();
    return q;
}

// 查詢紀錄；where 可以加條件和排序
static QList<Record> select(const QString &where, const QVariantList &values = {}) {
    QList<Record> list;
    QSqlQuery q = run("SELECT name, detail, difficulty, estimate, user_estimate, suggested, actual, "
                      "finished_at, sample, id FROM records " + where, values);
    while (q.next())
        list << Record{q.value(0).toString(), q.value(1).toString(), q.value(2).toInt(), q.value(3).toInt(),
                       q.value(4).toInt(), q.value(5).toInt(), q.value(6).toInt(),
                       QDateTime::fromString(q.value(7).toString(), Qt::ISODate), q.value(8).toBool(), q.value(9).toInt()};
    return list;
}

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

    run("CREATE TABLE IF NOT EXISTS records (id INTEGER PRIMARY KEY AUTOINCREMENT, name TEXT NOT NULL, "
        "estimate INTEGER NOT NULL, actual INTEGER NOT NULL, finished_at TEXT NOT NULL)");   // 時間單位是秒
    // 後來才加的欄位；已經有的話會失敗，直接忽略，所以舊版的資料庫也能用
    for (const char *column : {"detail TEXT NOT NULL DEFAULT ''", "difficulty INTEGER NOT NULL DEFAULT 2",
                               "user_estimate INTEGER NOT NULL DEFAULT 0", "suggested INTEGER NOT NULL DEFAULT 0",
                               "sample INTEGER NOT NULL DEFAULT 0"})
        QSqlQuery().exec(QString("ALTER TABLE records ADD COLUMN ") + column);
    return true;
}

int add(const Record &r) {
    const QDateTime when = r.finishedAt.isValid() ? r.finishedAt : QDateTime::currentDateTime();
    QSqlQuery q = run("INSERT INTO records (name, detail, difficulty, estimate, user_estimate, suggested, actual, "
                      "finished_at, sample) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)",
                      {r.name.trimmed(),
                       "" + r.detail.trimmed(),          // 沒填時要存空字串；存 NULL 會被資料表拒絕
                       r.difficulty, r.estimate, r.userEstimate, r.suggested, r.actual,
                       when.toString(Qt::ISODate), r.sample ? 1 : 0});
    return q.lastError().isValid() ? -1 : q.lastInsertId().toInt();
}

void remove(const QList<int> &ids) {
    QSqlDatabase db = QSqlDatabase::database();
    db.transaction();                                    // 一次刪完，比一筆一筆快
    for (int id : ids) run("DELETE FROM records WHERE id = ?", {id});
    db.commit();
}

QList<Record> all() { return select("ORDER BY finished_at DESC"); }

// COLLATE NOCASE：英文大小寫視為相同（"Qt 專題" = "QT 專題"）
QList<Record> byName(const QString &name) {
    return select("WHERE name = ? COLLATE NOCASE ORDER BY finished_at ASC", {name.trimmed()});
}

QList<NameCount> taskNames() {
    QList<NameCount> list;
    QSqlQuery q = run("SELECT name, COUNT(*), MAX(finished_at) AS last FROM records "
                      "GROUP BY name COLLATE NOCASE ORDER BY last DESC");
    while (q.next()) list << NameCount{q.value(0).toString(), q.value(1).toInt()};
    return list;
}

void clearAll()        { run("DELETE FROM records"); }
void clearSampleData() { run("DELETE FROM records WHERE sample = 1"); }
bool hasSampleData()   { return run("SELECT 1 FROM records WHERE sample = 1 LIMIT 1").next(); }

} // namespace History

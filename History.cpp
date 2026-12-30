#include "History.h"
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QStandardPaths>
#include <QDir>
#include <QVariant>
#include <QDebug>

namespace History {

static Record readRecord(const QSqlQuery &q) {
    Record r;
    r.id = q.value(0).toInt();
    r.name = q.value(1).toString();
    r.detail = q.value(2).toString();
    r.estimate = q.value(3).toInt();
    r.actual = q.value(4).toInt();
    r.finishedAt = QDateTime::fromString(q.value(5).toString(), Qt::ISODate);
    r.difficulty = q.value(6).toInt();
    r.userEstimate = q.value(7).toInt();
    r.suggested = q.value(8).toInt();
    r.sample = q.value(9).toBool();
    return r;
}

static const char *Columns = "id, name, detail, estimate, actual, finished_at, difficulty, user_estimate, suggested, sample";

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
           "  detail      TEXT    NOT NULL DEFAULT '',"
           "  estimate    INTEGER NOT NULL,"    // 秒
           "  actual      INTEGER NOT NULL,"    // 秒
           "  finished_at TEXT    NOT NULL,"    // ISO 格式，例如 2026-12-12T10:58:00
           "  difficulty    INTEGER NOT NULL DEFAULT 2,"   // 1 簡單、2 普通、3 困難
           "  user_estimate INTEGER NOT NULL DEFAULT 0,"   // 使用者自己估的秒數
           "  suggested     INTEGER NOT NULL DEFAULT 0,"   // 系統建議的秒數
           "  sample        INTEGER NOT NULL DEFAULT 0"    // 1 = 示範資料
           ")");

    // 舊版資料庫缺少的欄位 → 補上（已經有的話這幾行會失敗，直接忽略）
    q.exec("ALTER TABLE records ADD COLUMN detail TEXT NOT NULL DEFAULT ''");
    q.exec("ALTER TABLE records ADD COLUMN difficulty INTEGER NOT NULL DEFAULT 2");
    q.exec("ALTER TABLE records ADD COLUMN user_estimate INTEGER NOT NULL DEFAULT 0");
    q.exec("ALTER TABLE records ADD COLUMN suggested INTEGER NOT NULL DEFAULT 0");
    q.exec("ALTER TABLE records ADD COLUMN sample INTEGER NOT NULL DEFAULT 0");
    return true;
}

int add(const Record &r) {
    QSqlQuery q;
    // 用 ? 佔位再綁定值，任務名稱裡有引號也不會出錯（也能防 SQL injection）
    q.prepare("INSERT INTO records (name, detail, estimate, actual, finished_at, "
              "difficulty, user_estimate, suggested, sample) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)");
    q.addBindValue(r.name.trimmed());
    // 「這次要做」沒填時要存空字串；QString() 會變成 NULL，被資料表的 NOT NULL 擋掉，整筆紀錄就不見了
    const QString detail = r.detail.trimmed();
    q.addBindValue(detail.isNull() ? QString("") : detail);
    q.addBindValue(r.estimate);
    q.addBindValue(r.actual);
    const QDateTime when = r.finishedAt.isValid() ? r.finishedAt : QDateTime::currentDateTime();
    q.addBindValue(when.toString(Qt::ISODate));
    q.addBindValue(r.difficulty);
    q.addBindValue(r.userEstimate);
    q.addBindValue(r.suggested);
    q.addBindValue(r.sample ? 1 : 0);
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
    QSqlQuery q(QString("SELECT %1 FROM records ORDER BY finished_at DESC").arg(Columns));
    while (q.next()) list << readRecord(q);
    return list;
}

QList<Record> byName(const QString &name) {
    QList<Record> list;
    QSqlQuery q;
    // COLLATE NOCASE：英文大小寫視為相同（"Qt 專題" = "QT 專題"）
    q.prepare(QString("SELECT %1 FROM records WHERE name = ? COLLATE NOCASE "
                      "ORDER BY finished_at ASC").arg(Columns));
    q.addBindValue(name.trimmed());
    q.exec();
    while (q.next()) list << readRecord(q);
    return list;
}

QList<NameCount> taskNames() {
    QList<NameCount> list;
    QSqlQuery q("SELECT name, COUNT(*) AS c, MAX(finished_at) AS last FROM records "
                "GROUP BY name COLLATE NOCASE ORDER BY last DESC");
    while (q.next()) list << NameCount{q.value(0).toString(), q.value(1).toInt()};
    return list;
}

} // namespace History

// ======================= 示範資料 =======================
namespace History {

void clearSampleData() {
    QSqlQuery q;
    q.exec("DELETE FROM records WHERE sample = 1");
}

bool hasSampleData() {
    QSqlQuery q("SELECT COUNT(*) FROM records WHERE sample = 1");
    return q.next() && q.value(0).toInt() > 0;
}

void clearAll() {
    QSqlQuery q;
    q.exec("DELETE FROM records");
}

void removeMany(const QList<int> &ids) {
    QSqlDatabase db = QSqlDatabase::database();
    db.transaction();                                    // 一次刪完，中途出錯就全部不刪
    QSqlQuery q;
    q.prepare("DELETE FROM records WHERE id = ?");
    for (int id : ids) {
        q.addBindValue(id);
        q.exec();
    }
    db.commit();
}

} // namespace History

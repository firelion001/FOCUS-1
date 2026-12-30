#include "Estimator.h"
#include "History.h"
#include <QSet>
#include <QRegularExpression>
#include <algorithm>
#include <cmath>

// ---------- 名稱相似度 ----------

// 名稱正規化：去空白、轉小寫、數字換成 #（「Ch4」和「Ch5」會被當成同一類）
static QString normalize(const QString &s) {
    QString t = s.toLower();
    t.remove(QRegularExpression("\\s+"));
    t.replace(QRegularExpression("\\d+"), "#");
    return t;
}

// 拆成「兩個字一組」：「機統習題」→ {機統, 統習, 習題}
static QSet<QString> bigrams(const QString &s) {
    QSet<QString> set;
    const QString t = normalize(s);
    if (t.size() == 1) set.insert(t);
    for (int i = 0; i + 1 < t.size(); ++i) set.insert(t.mid(i, 2));
    return set;
}

double Estimator::similarity(const QString &a, const QString &b) {
    const QSet<QString> A = bigrams(a), B = bigrams(b);
    if (A.isEmpty() || B.isEmpty()) return 0.0;
    const int inter = QSet<QString>(A).intersect(B).size();
    const int uni = QSet<QString>(A).unite(B).size();
    return double(inter) / uni;          // 交集 ÷ 聯集
}

// ---------- 小工具 ----------

static double median(QList<double> v) {
    std::sort(v.begin(), v.end());
    const int n = v.size();
    return (n % 2) ? v[n / 2] : (v[n / 2 - 1] + v[n / 2]) / 2.0;
}

// 第 p 百分位（p = 0～1）
static double percentile(QList<double> v, double p) {
    std::sort(v.begin(), v.end());
    const double pos = p * (v.size() - 1);
    const int lo = int(std::floor(pos)), hi = int(std::ceil(pos));
    return v[lo] + (v[hi] - v[lo]) * (pos - lo);
}

// 使用者「自己」估的時間：新紀錄有存 user_estimate，舊紀錄沒有就用 estimate
static int ownEstimate(const History::Record &r) {
    return r.userEstimate > 0 ? r.userEstimate : r.estimate;
}

// ---------- 難度倍率 ----------

double Estimator::difficultyMultiplier(int difficulty, bool *learned) {
    static const double Defaults[] = {0.8, 1.0, 1.3};   // 簡單、普通、困難
    difficulty = qBound(1, difficulty, 3);
    if (learned) *learned = false;

    // 這個難度最近 20 筆的「實際 ÷ 自己的預估」
    QList<double> ratios;
    for (const auto &r : History::all()) {               // 新的在前
        if (r.difficulty != difficulty || ownEstimate(r) <= 0) continue;
        const double ratio = double(r.actual) / ownEstimate(r);
        if (ratio < 0.3 || ratio > 3.0) continue;        // 太誇張的不算
        ratios << ratio;
        if (ratios.size() >= 20) break;
    }
    if (ratios.size() < LearnMin) return Defaults[difficulty - 1];

    if (learned) *learned = true;
    // 用中位數而不是平均，才不會被一兩次極端值影響
    return std::clamp(median(ratios), 0.5, 2.0);
}

// ---------- 主要的建議計算 ----------

Suggestion Estimator::suggest(const QString &name, int userSeconds, int difficulty) {
    Suggestion s;
    if (userSeconds <= 0) return s;
    difficulty = qBound(1, difficulty, 3);

    // ---- 1. 用難度調整使用者的預估 ----
    s.has = true;
    s.userSeconds = userSeconds;
    s.multiplier = difficultyMultiplier(difficulty, &s.multiplierLearned);
    s.adjustedUser = int(std::lround(userSeconds * s.multiplier));
    s.seconds = s.adjustedUser;                          // 沒有紀錄時就是這個

    const QString key = name.trimmed();
    if (key.isEmpty()) return s;

    // ---- 2. 找同一個任務的紀錄 ----
    QList<History::Record> recs = History::byName(key);
    s.basedOn = key;
    if (recs.isEmpty()) {
        // 沒有完全一樣的 → 找名稱最像的任務
        double best = 0;
        QString bestName;
        for (const auto &nc : History::taskNames()) {
            const double sim = similarity(key, nc.name);
            if (sim > best) { best = sim; bestName = nc.name; }
        }
        if (best < SimilarThreshold) return s;          // 沒有夠像的 → 只用自己的預估
        recs = History::byName(bestName);
        s.basedOn = bestName;
        s.fromSimilar = true;
    }
    if (recs.size() > MaxSamples) recs = recs.mid(recs.size() - MaxSamples);   // 只看最近 10 筆

    // 排除異常值：實際 ÷ 預估 不在 0.5～2 之間（例如中途被叫走、忘記按完成）
    QList<History::Record> kept;
    for (const auto &r : recs) {
        if (r.estimate <= 0) continue;
        const double ratio = double(r.actual) / r.estimate;
        if (ratio >= 0.5 && ratio <= 2.0) kept << r;
    }
    if (kept.isEmpty()) return s;

    // 每筆換算成「這次的難度」：以前普通做 46 分，這次困難 → 46 × (困難倍率 ÷ 普通倍率)
    const double mult[4] = {1.0, difficultyMultiplier(1), difficultyMultiplier(2), difficultyMultiplier(3)};
    QList<double> scaled;
    for (const auto &r : kept)
        scaled << r.actual * s.multiplier / mult[qBound(1, r.difficulty, 3)];

    // EWMA：由舊到新，新值 = α × 這次 + (1 − α) × 前一個值
    double h = scaled.first();
    for (int i = 1; i < scaled.size(); ++i)
        h = Alpha * scaled[i] + (1 - Alpha) * h;

    // ---- 3. 依紀錄筆數加權 ----
    s.samples = kept.size();
    s.historySeconds = int(std::lround(h));
    s.weight = s.samples / (s.samples + TrustK);
    const double result = s.weight * h + (1 - s.weight) * s.adjustedUser;
    s.seconds = int(std::lround(result));

    // 範圍：紀錄 3 筆以上，用換算後實際時間的第 25～75 百分位，按比例套到建議值上
    if (s.samples >= 3 && h > 0) {
        s.low  = int(std::lround(result * percentile(scaled, 0.25) / h));
        s.high = int(std::lround(result * percentile(scaled, 0.75) / h));
        s.low  = std::min(s.low, s.seconds);
        s.high = std::max(s.high, s.seconds);
        s.hasRange = true;
    }
    return s;
}

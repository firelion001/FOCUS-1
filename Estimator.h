#pragma once
#include <QString>

// 智慧預估：只負責計算，不碰畫面，方便測試
//
// 輸入：任務名稱、使用者自己的預估、難度（1 簡單、2 普通、3 困難）
// 計算：
//   1. 用難度倍率調整使用者的預估              U = 你的預估 × 難度倍率
//      （倍率預設 0.8 / 1.0 / 1.3；某個難度累積 3 筆紀錄後，改用自己資料學出來的倍率）
//   2. 找同一個任務的紀錄，排除異常值，把每筆換算成這次的難度，再做 EWMA   → H
//   3. 依紀錄筆數 n 加權：w = n ÷ (n + 3)       建議 = w × H + (1 − w) × U
struct Suggestion {
    bool has = false;          // 有沒有建議（有填自己的預估就會有）
    int seconds = 0;           // 最後的建議時間
    int low = 0, high = 0;     // 範圍（紀錄 3 筆以上才有）
    bool hasRange = false;

    int userSeconds = 0;       // 使用者原本的預估
    double multiplier = 1.0;   // 這次難度的倍率
    bool multiplierLearned = false;  // 倍率是不是從自己的紀錄學來的
    int adjustedUser = 0;      // U：難度調整後的預估

    int historySeconds = 0;    // H：紀錄換算成這次難度後的時間
    int samples = 0;           // 用了幾筆紀錄
    double weight = 0.0;       // w：紀錄佔的比重（0～1）
    QString basedOn;           // 根據哪個任務名稱的紀錄
    bool fromSimilar = false;  // 是不是用「相似名稱」找到的
};

class Estimator {
public:
    static Suggestion suggest(const QString &name, int userSeconds, int difficulty);

    // 難度倍率；learned 會告訴你是不是從紀錄學來的
    static double difficultyMultiplier(int difficulty, bool *learned = nullptr);

    // 兩個任務名稱有多像（0～1）：把名稱拆成「兩個字一組」，算重疊比例（Jaccard）
    static double similarity(const QString &a, const QString &b);

    static constexpr double Alpha = 0.3;           // EWMA 權重：越新的紀錄影響越大
    static constexpr double TrustK = 3.0;          // 紀錄 3 筆時，紀錄和自己的預估各佔一半
    static constexpr double SimilarThreshold = 0.5;
    static constexpr int MaxSamples = 10;          // 最多看最近 10 筆
    static constexpr int LearnMin = 3;             // 某難度累積幾筆才開始學倍率
};

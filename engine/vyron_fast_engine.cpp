#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <queue>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

// Vyron C++17 Fast Pattern & Repeat Scoring Engine
// Implements: Inverted Index, BM25-style ranking, Jaccard n-gram similarity,
// and Priority-Queue Top-K repeat prediction for HSC Commerce (2019-2025).

struct QuestionRecord {
    std::string id;
    std::string subject;
    std::string paper;
    std::string type;
    std::string topic;
    std::vector<std::string> tokens;
    std::vector<std::string> boardHits;
    int collegeCount = 0;
};

struct RankedHit {
    std::string id;
    std::string subject;
    std::string topic;
    double score;
    size_t repeats;
    bool operator<(const RankedHit& other) const {
        return score < other.score; // max-heap via std::priority_queue
    }
};

static std::string toLowerAscii(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
        return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : static_cast<char>(c);
    });
    return s;
}

static std::unordered_set<std::string> buildCharNgrams(const std::string& s, size_t n = 3) {
    std::unordered_set<std::string> out;
    if (s.size() < n) {
        out.insert(s);
        return out;
    }
    for (size_t i = 0; i + n <= s.size(); ++i) {
        out.insert(s.substr(i, n));
    }
    return out;
}

static double jaccardSimilarity(const std::unordered_set<std::string>& a,
                                const std::unordered_set<std::string>& b) {
    if (a.empty() || b.empty()) return 0.0;
    size_t inter = 0;
    for (const auto& x : a) {
        if (b.count(x)) ++inter;
    }
    size_t uni = a.size() + b.size() - inter;
    return uni ? static_cast<double>(inter) / static_cast<double>(uni) : 0.0;
}

class VyronFastEngine {
public:
    void addRecord(QuestionRecord rec) {
        size_t idx = records_.size();
        for (const auto& t : rec.tokens) {
            invertedIndex_[toLowerAscii(t)].push_back(idx);
        }
        records_.push_back(std::move(rec));
    }

    std::vector<RankedHit> topRepeated(size_t k) const {
        std::priority_queue<RankedHit> pq;
        for (const auto& r : records_) {
            double recency = 0.0;
            std::unordered_set<std::string> uniqueBoards;
            for (const auto& hit : r.boardHits) {
                std::istringstream iss(hit);
                std::string board;
                int year = 2020;
                iss >> board >> year;
                uniqueBoards.insert(board);
                int age = std::max(0, 2025 - year);
                recency += std::exp(-0.22 * age);
            }
            double score = r.boardHits.size() * 6.5
                         + uniqueBoards.size() * 4.5
                         + recency * 8.0
                         + r.collegeCount * 4.0;
            score = std::min(99.0, score);
            pq.push({r.id, r.subject, r.topic, score, r.boardHits.size()});
        }
        std::vector<RankedHit> out;
        while (!pq.empty() && out.size() < k) {
            out.push_back(pq.top());
            pq.pop();
        }
        return out;
    }

    std::vector<std::pair<std::string, double>> bm25Search(const std::vector<std::string>& queryTerms) const {
        const double k1 = 1.5;
        const double b = 0.75;
        double avgLen = 0.0;
        for (const auto& r : records_) avgLen += static_cast<double>(r.tokens.size());
        avgLen = records_.empty() ? 1.0 : avgLen / static_cast<double>(records_.size());

        std::unordered_map<size_t, double> scores;
        double N = static_cast<double>(records_.size());

        for (const auto& qtRaw : queryTerms) {
            std::string qt = toLowerAscii(qtRaw);
            auto it = invertedIndex_.find(qt);
            if (it == invertedIndex_.end()) continue;

            std::unordered_map<size_t, size_t> tf;
            for (size_t docIdx : it->second) ++tf[docIdx];

            double df = static_cast<double>(tf.size());
            double idf = std::log((N - df + 0.5) / (df + 0.5) + 1.0);

            for (const auto& [docIdx, freq] : tf) {
                double len = static_cast<double>(records_[docIdx].tokens.size());
                double denom = freq + k1 * (1.0 - b + b * (len / avgLen));
                scores[docIdx] += idf * (freq * (k1 + 1.0)) / denom;
            }
        }

        std::vector<std::pair<std::string, double>> ranked;
        for (const auto& [docIdx, s] : scores) {
            ranked.push_back({records_[docIdx].id + " (" + records_[docIdx].topic + ")", s});
        }
        std::sort(ranked.begin(), ranked.end(),
                  [](const auto& a, const auto& b) { return a.second > b.second; });
        return ranked;
    }

    double detectDuplicateSimilarity(const std::string& q1, const std::string& q2) const {
        return jaccardSimilarity(buildCharNgrams(toLowerAscii(q1)),
                                 buildCharNgrams(toLowerAscii(q2)));
    }

private:
    std::vector<QuestionRecord> records_;
    std::unordered_map<std::string, std::vector<size_t>> invertedIndex_;
};

int main() {
    auto start = std::chrono::high_resolution_clock::now();
    VyronFastEngine engine;

    engine.addRecord({"ACC1-01", "Accounting", "1st", "CQ", "Financial Statement (আর্থিক বিবরণী)",
        {"accounting", "financial", "statement", "profit", "balance", "depreciation", "adjustment"},
        {"Dhaka 2019", "Dhaka 2021", "Dhaka 2023", "Dhaka 2024", "Dhaka 2025", "Rajshahi 2022", "Cumilla 2023", "Chattogram 2024", "Jashore 2025"}, 3});
    engine.addRecord({"FIN1-01", "Finance", "1st", "CQ", "Time Value of Money (EAR & Annuity)",
        {"finance", "tvm", "ear", "annuity", "pv", "fv", "compounding", "discounting"},
        {"Dhaka 2019", "Rajshahi 2019", "Cumilla 2021", "Dhaka 2022", "Jashore 2023", "Dhaka 2024", "Chattogram 2024", "Dhaka 2025", "Rajshahi 2025"}, 3});
    engine.addRecord({"ACC2-03", "Accounting", "2nd", "CQ", "Ratio Analysis (অনুপাত বিশ্লেষণ)",
        {"accounting", "ratio", "current", "quick", "liquidity", "solvency", "inventory"},
        {"Dhaka 2019", "Cumilla 2020", "Rajshahi 2021", "Chattogram 2022", "Dhaka 2023", "Jashore 2024", "Rajshahi 2025", "Dhaka 2025"}, 3});
    engine.addRecord({"FIN1-02", "Finance", "1st", "CQ", "Capital Budgeting (NPV, PBP, ARR)",
        {"finance", "capital", "budgeting", "npv", "pbp", "arr", "cashflow", "cfat"},
        {"Dhaka 2019", "Chattogram 2020", "Cumilla 2021", "Rajshahi 2022", "Dhaka 2023", "Chattogram 2024", "Dinajpur 2025", "Dhaka 2025"}, 2});
    engine.addRecord({"MGT2-01", "Management", "2nd", "CQ", "Fayol 14 Principles (আদেশের ঐক্য)",
        {"management", "fayol", "unity", "command", "direction", "principles", "organization"},
        {"Dhaka 2019", "Rajshahi 2020", "Cumilla 2021", "Dhaka 2022", "Chattogram 2023", "Dhaka 2024", "Dhaka 2025", "Jashore 2025"}, 3});
    engine.addRecord({"MKT2-01", "Marketing", "2nd", "CQ", "Marketing Mix 4P & Segmentation",
        {"marketing", "4p", "product", "price", "place", "promotion", "segmentation"},
        {"Dhaka 2019", "Rajshahi 2020", "Cumilla 2021", "Dhaka 2022", "Jashore 2023", "Dhaka 2024", "Dhaka 2025", "Chattogram 2025"}, 3});
    engine.addRecord({"ICT-01", "ICT", "Single", "CQ", "2s Complement & Logic Gates",
        {"ict", "complement", "binary", "logic", "nand", "nor", "truth"},
        {"Dhaka 2019", "Rajshahi 2020", "Cumilla 2021", "Dhaka 2022", "Chattogram 2023", "Dhaka 2024", "Dhaka 2025", "Jashore 2025"}, 2});

    auto top = engine.topRepeated(5);
    auto hits = engine.bm25Search({"finance", "npv", "ear"});
    double sim = engine.detectDuplicateSimilarity(
        "calculate npv and pbp for project selection",
        "project selection using npv and pbp method");

    auto end = std::chrono::high_resolution_clock::now();
    auto us = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();

    std::cout << "[Vyron C++17 Engine] Completed in " << us << " us\n";
    std::cout << "[Top 5 Repeat Probability — Priority Queue]\n";
    for (const auto& h : top) {
        std::cout << "  - " << h.id << " | " << std::setw(10) << std::left << h.subject
                  << " | Score: " << std::fixed << std::setprecision(1) << h.score << "%"
                  << " | Repeats: " << h.repeats << " | " << h.topic << "\n";
    }
    std::cout << "[BM25 Query: 'finance npv ear']\n";
    for (const auto& [label, sc] : hits) {
        std::cout << "  * " << label << " -> " << std::fixed << std::setprecision(3) << sc << "\n";
    }
    std::cout << "[Jaccard Trigram Duplicate Similarity]: "
              << std::fixed << std::setprecision(3) << sim << "\n";
    return 0;
}

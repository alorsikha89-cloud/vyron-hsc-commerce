#!/usr/bin/env python3
"""
Vyron Python Pattern & Repeat Analyzer Engine
Analyzes HSC Business Studies (Commerce) board + top college questions (2019-2025).
Features:
  - Unicode-safe Bangla + English tokenizer
  - TF-IDF vectorization & Cosine Similarity for paraphrased repeat clustering
  - Weighted Repeat Probability Score (frequency + recency decay + board spread + college lag)
  - Outputs analysis_report.json for the Vyron Web UI & Android APK
"""

from __future__ import annotations
import json
import math
import re
from collections import Counter, defaultdict
from pathlib import Path

BASE_DIR = Path(__file__).resolve().parent.parent
DATA_PATH = BASE_DIR / "data" / "commerce_questions.json"
OUT_PATH = BASE_DIR / "data" / "analysis_report.json"

TOKEN_RE = re.compile(r"[\u0980-\u09FFa-zA-Z0-9=]+")
YEAR_RE = re.compile(r"(20\d{2})")
STOPWORDS = {
    "ও", "এবং", "করে", "করা", "হয়", "হয়", "তার", "কোন", "কি", "কী", "থেকে",
    "হতে", "জন্য", "সাথে", "নিচের", "কোনটি", "তা", "এর", "এই", "একটি", "দ্বারা",
    "of", "the", "and", "to", "in", "for", "with", "on", "is", "are", "be",
}


def tokenize(text: str) -> list[str]:
    tokens = [t.lower() for t in TOKEN_RE.findall(text)]
    return [t for t in tokens if len(t) > 1 and t not in STOPWORDS]


def compute_tfidf(docs: list[list[str]]) -> list[dict[str, float]]:
    n = len(docs)
    df: Counter[str] = Counter()
    for doc in docs:
        for term in set(doc):
            df[term] += 1

    vectors: list[dict[str, float]] = []
    for doc in docs:
        tf = Counter(doc)
        total = max(len(doc), 1)
        vec = {
            term: (count / total) * (math.log((1 + n) / (1 + df[term])) + 1.0)
            for term, count in tf.items()
        }
        vectors.append(vec)
    return vectors


def cosine_sim(v1: dict[str, float], v2: dict[str, float]) -> float:
    if not v1 or not v2:
        return 0.0
    common = set(v1) & set(v2)
    dot = sum(v1[k] * v2[k] for k in common)
    n1 = math.sqrt(sum(v * v for v in v1.values()))
    n2 = math.sqrt(sum(v * v for v in v2.values()))
    return dot / (n1 * n2) if n1 and n2 else 0.0


def extract_years_and_boards(entries: list[str]) -> tuple[list[int], set[str]]:
    years: list[int] = []
    boards: set[str] = set()
    for item in entries:
        parts = item.split()
        if parts:
            boards.add(parts[0])
        m = YEAR_RE.search(item)
        if m:
            years.append(int(m.group(1)))
    return years, boards


def score_repeat_probability(q: dict, max_year: int = 2025) -> dict:
    entries = q.get("boards_repeated", [])
    years, boards = extract_years_and_boards(entries)
    freq = len(entries)
    board_spread = len(boards)
    college_hits = len(q.get("college_refs", []))

    # Exponential recency weight: recent boards carry more predictive signal
    recency_weight = sum(math.exp(-0.22 * max(0, max_year - y)) for y in years)
    recent_2y = sum(1 for y in years if y >= max_year - 1)

    # Calibrated score across frequency (0-36), board spread (0-21), recency (0-25), college lag (0-10), recent bonus (0-5)
    raw_score = (
        min(freq, 10) * 3.6
        + min(board_spread, 9) * 2.4
        + min(recency_weight, 6.0) * 4.1
        + min(college_hits, 4) * 2.4
        + (4.0 if recent_2y >= 2 else 0.0)
    )
    probability = min(97, max(48, round(raw_score)))

    if probability >= 76:
        tier = "CRITICAL"
    elif probability >= 62:
        tier = "HIGH"
    else:
        tier = "MEDIUM"

    return {
        "repeat_count": freq,
        "board_count": board_spread,
        "college_count": college_hits,
        "recent_2y_hits": recent_2y,
        "repeat_score": probability,
        "tier": tier,
        "boards": sorted(boards),
        "years": sorted(set(years)),
    }


def analyze() -> dict:
    data = json.loads(DATA_PATH.read_text(encoding="utf-8"))
    questions = data["questions"]

    docs = [
        tokenize(f"{q['topic']} {q['prompt']} {' '.join(q.get('keywords', []))} {q['chapter']}")
        for q in questions
    ]
    tfidf_vecs = compute_tfidf(docs)

    # Pairwise semantic similarity to link related/paraphrased patterns
    enriched = []
    subject_totals: dict[str, list[int]] = defaultdict(list)
    board_freq: Counter[str] = Counter()
    year_freq: Counter[int] = Counter()

    for idx, q in enumerate(questions):
        stats = score_repeat_probability(q)
        related = []
        for j in range(len(questions)):
            if idx == j:
                continue
            sim = cosine_sim(tfidf_vecs[idx], tfidf_vecs[j])
            if sim >= 0.08:
                related.append({"id": questions[j]["id"], "similarity": round(sim, 3)})
        related.sort(key=lambda x: x["similarity"], reverse=True)

        for item in q.get("boards_repeated", []):
            parts = item.split()
            if parts:
                board_freq[parts[0]] += 1
            m = YEAR_RE.search(item)
            if m:
                year_freq[int(m.group(1))] += 1

        subject_totals[q["subject"]].append(stats["repeat_score"])
        enriched.append({
            "id": q["id"],
            "subject": q["subject"],
            "subject_bn": q["subject_bn"],
            "paper": q["paper"],
            "paper_bn": q.get("paper_bn", q["paper"]),
            "book_name": q.get("book_name", q["subject_bn"]),
            "type": q["type"],
            "type_bn": q.get("type_bn", q["type"]),
            "topic": q["topic"],
            "chapter": q["chapter"],
            **stats,
            "related_patterns": related[:3],
        })

    enriched.sort(key=lambda x: (x["repeat_score"], x["repeat_count"]), reverse=True)

    subject_summary = {
        subj: {
            "question_clusters": len(scores),
            "avg_repeat_score": round(sum(scores) / len(scores), 1),
            "max_repeat_score": max(scores),
        }
        for subj, scores in subject_totals.items()
    }

    report = {
        "engine": "vyron_analyzer.py (TF-IDF + Cosine Similarity + Recency Decay)",
        "total_clusters": len(questions),
        "total_board_appearances": sum(board_freq.values()),
        "board_distribution": dict(board_freq.most_common()),
        "year_distribution": {str(k): year_freq[k] for k in sorted(year_freq)},
        "subject_summary": subject_summary,
        "top_repeated": enriched,
    }

    OUT_PATH.write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding="utf-8")
    return report


if __name__ == "__main__":
    result = analyze()
    print(f"[Vyron Python Engine] Analyzed {result['total_clusters']} clusters, "
          f"{result['total_board_appearances']} board appearances (2019-2025).")
    print("[Top 5 High-Repeat Topics]")
    for row in result["top_repeated"][:5]:
        print(f"  - {row['id']} | {row['subject']} ({row['paper']}) | "
              f"Score: {row['repeat_score']}% [{row['tier']}] | "
              f"Repeats: {row['repeat_count']} | {row['topic']}")

# Vyron — HSC Commerce Study AI

Offline & online HSC Business Studies (Commerce) study assistant for Bangladesh boards (2019–2025).

## Features
- **Chat AI** (Bangla / Banglish / English) with instant offline knowledge + optional OpenAI-compatible online API
- **Repeat Radar** — 2019–2025 board + top college question repeat scoring (`33` clusters, `221` board appearances)
- **Question Bank** — CQ & MCQ solutions, board/year filters, bookmarking, and offline custom question entry
- **Syllabus & Sources** — NCTB, Dhaka Education Board, Education Boards Bangladesh, DSHE, BOU, Somadhan, Satt Academy, Proyash Question Bank, HSC Test Paper Supplement
- **Daily 7:00 Alarm** — Native Android `AlarmManager` + `BOOT_COMPLETED` persistence (works offline after restart)
- **Python & C++17 Engines**
  - `engine/vyron_analyzer.py` — TF-IDF, Cosine Similarity, recency-weighted repeat scoring
  - `engine/vyron_fast_engine.cpp` — Inverted Index, BM25 ranking, Jaccard trigram similarity

## Download APK (v1.2.0)
Direct download: [Vyron-v1.2.apk](https://raw.githubusercontent.com/alorsikha89-cloud/vyron-hsc-commerce/main/releases/Vyron-v1.2.apk)
- Package: `com.vyron.study` (`versionCode 3`, `versionName 1.2.0`)
- Android: `7.0+` (`minSdkVersion 24`, `targetSdkVersion 34`)
- Signature: APK Signature Scheme `v2` + `v3` verified (same key as v1.1 for smooth upgrade)
- Live AI Chat: **Google Gemini**, **OpenAI / ChatGPT**, **Anthropic Claude**, **OpenRouter/Groq/Custom**, plus context-aware **Offline Smart Engine**
- Clean Metadata: Every question & repeat card clearly separates **বই (Book)**, **পত্র (Paper)**, **অধ্যায় (Chapter)**, and **ধরন (CQ/MCQ)**

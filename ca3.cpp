// ca3.cpp - CA3 revision rules. No drawing (see ca3.h).

#include "ca3.h"
#include "progress.h"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <random>
#include <set>
#include <sstream>

std::string ca3_normalise(const std::string &text)
{
    std::string out;
    for (char c : text) {
        if (std::isspace((unsigned char)c) || c == '{' || c == '}' || c == ',' || c == '"' || c == '\'') continue;
        out += (char)std::tolower((unsigned char)c);
    }
    return out;
}

bool ca3_is_correct(const Question &q, const std::string &typed, int chosen)
{
    if (q.kind == QuestionKind::Type) {
        std::string t = ca3_normalise(typed);
        if (t.empty()) return false;
        for (const std::string &a : q.accepted)
            if (ca3_normalise(a) == t) return true;
        return false;
    }
    return chosen == q.answer;
}

std::string ca3_answer_text(const Question &q)
{
    if (q.kind == QuestionKind::Type) return q.accepted.empty() ? "" : q.accepted[0];
    if (q.kind == QuestionKind::Line) return "line " + std::to_string(q.answer);
    if (q.answer >= 1 && q.answer <= (int)q.options.size()) return q.options[q.answer - 1];
    return "";
}

bool ca3_load(const std::string &dir, std::vector<Question> &pool, std::string &error)
{
    pool.clear();
    std::ifstream list(dir + "/sections.txt");
    if (!list) { error = "can't open " + dir + "/sections.txt"; return false; }
    std::string line, problems;
    while (std::getline(list, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;
        Quiz quiz;
        std::string err;
        if (!load_quiz(dir + "/" + line, quiz, err)) { problems += (problems.empty() ? "" : "; ") + err; continue; }
        for (const Question &q : quiz.questions) pool.push_back(q);
    }
    if (pool.empty()) { error = problems.empty() ? "no CA3 questions found" : problems; return false; }
    error = problems;   // some files may have failed: the rest still work
    return true;
}

std::vector<std::string> ca3_sections(const std::vector<Question> &pool)
{
    std::vector<std::string> names;
    for (const Question &q : pool)
        if (std::find(names.begin(), names.end(), q.section) == names.end()) names.push_back(q.section);
    return names;
}

void ca3_start(Ca3Session &s, const std::vector<Question> &pool, Ca3Mode mode, unsigned seed)
{
    s = Ca3Session();
    s.mode = mode;
    std::mt19937 rng(seed);

    if (mode == Ca3Mode::Mock || mode == Ca3Mode::Practice) {
        // One shuffled pile per section, dealt out a card at a time so every section is asked
        std::vector<std::string> names = ca3_sections(pool);
        std::vector<std::vector<const Question *>> piles(names.size());
        for (const Question &q : pool)
            piles[std::find(names.begin(), names.end(), q.section) - names.begin()].push_back(&q);
        for (auto &pile : piles) std::shuffle(pile.begin(), pile.end(), rng);
        std::vector<const Question *> picked;
        for (size_t round = 0; picked.size() < (size_t)CA3_MOCK_QUESTIONS; round++) {
            bool any = false;
            for (auto &pile : piles) {
                if (round < pile.size() && picked.size() < (size_t)CA3_MOCK_QUESTIONS) { picked.push_back(pile[round]); any = true; }
            }
            if (!any) break;
        }
        std::shuffle(picked.begin(), picked.end(), rng);
        for (const Question *q : picked) s.questions.push_back(*q);
    } else {
        bool wantBugs = (mode == Ca3Mode::Bugs);
        std::vector<const Question *> matching;
        for (const Question &q : pool)
            if ((q.kind == QuestionKind::Line) == wantBugs) matching.push_back(&q);
        std::shuffle(matching.begin(), matching.end(), rng);
        for (size_t i = 0; i < matching.size() && i < (size_t)CA3_PRACTICE_QUESTIONS; i++) s.questions.push_back(*matching[i]);
    }
    s.answers.assign(s.questions.size(), Ca3Answer());
}

bool ca3_finished(const Ca3Session &s)
{
    return s.index >= (int)s.questions.size();
}

const Question *ca3_current(const Ca3Session &s)
{
    if (ca3_finished(s)) return nullptr;
    return &s.questions[s.index];
}

bool ca3_answer(Ca3Session &s, const std::string &typed, int chosen)
{
    const Question *q = ca3_current(s);
    if (q == nullptr || s.answered) return false;
    Ca3Answer &a = s.answers[s.index];
    a.typed = typed;
    a.chosen = chosen;
    a.given = true;
    a.correct = ca3_is_correct(*q, typed, chosen);
    s.answered = true;
    return a.correct;
}

bool ca3_skip(Ca3Session &s)
{
    if (ca3_current(s) == nullptr || s.answered) return false;
    s.answered = true;   // answers[index] stays blank and wrong
    return true;
}

void ca3_next(Ca3Session &s)
{
    if (!s.answered) return;
    s.index++;
    s.answered = false;
}

int ca3_score(const Ca3Session &s)
{
    int n = 0;
    for (const Ca3Answer &a : s.answers) if (a.correct) n++;
    return n;
}

std::vector<std::pair<std::string, std::pair<int, int>>> ca3_by_section(const Ca3Session &s, const std::vector<std::string> &order)
{
    std::vector<std::pair<std::string, std::pair<int, int>>> out;
    for (const std::string &name : order) {
        int right = 0, asked = 0;
        for (size_t i = 0; i < s.questions.size(); i++) {
            if (s.questions[i].section != name) continue;
            asked++;
            if (s.answers[i].correct) right++;
        }
        if (asked > 0) out.push_back({ name, { right, asked } });
    }
    return out;
}

bool ca3_record_mock(Progress &p, int score)
{
    p.ca3Attempts++;
    if (score > p.ca3Best) { p.ca3Best = score; return true; }
    return false;
}

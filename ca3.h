// ca3.h - CA3 revision: Noel's written class exam (short answers, read the code).
//
// The questions are content/ca3/*.txt (listed in content/ca3/sections.txt), in the
// same format as the quizzes plus one more kind, "type": you type the answer and
// it's checked against ANSWERS (see README.md, "The CA3 revision set").
//
// This file is the rules only (loading, picking a set, marking), no drawing:
// screen_ca3.cpp draws it, and the tests run it without a window.

#pragma once
#include <map>
#include <string>
#include <vector>
#include "content.h"

struct Progress;

enum class Ca3Mode { Trace, Bugs, Mock, Practice };   // Practice = the mock's mix, but with the answer shown after each question

const int CA3_MOCK_QUESTIONS = 15;      // the real exam: 10 to 15 questions
const int CA3_PRACTICE_QUESTIONS = 10;  // a Trace it or Find the bug round

struct Ca3Answer {
    std::string typed;     // Type questions: what was typed
    int chosen = 0;        // Choice: the option, Line: the line (1 = first)
    bool given = false;    // false if it was skipped
    bool correct = false;
};

struct Ca3Session {
    Ca3Mode mode = Ca3Mode::Mock;
    std::vector<Question> questions;
    std::vector<Ca3Answer> answers;   // answers[i] belongs to questions[i], once answered
    int index = 0;                    // the question on screen
    bool answered = false;            // practice rounds: showing feedback for questions[index]
};

// Lower case, with spaces, line breaks, braces, commas and quotes taken out, so
// "7, 5, 3" and "{7 5 3}" both match "753".
std::string ca3_normalise(const std::string &text);

// Is this the right answer? Type questions use typed, the others use chosen.
bool ca3_is_correct(const Question &q, const std::string &typed, int chosen);

// Loads every file listed in <dir>/sections.txt into one pool.
bool ca3_load(const std::string &dir, std::vector<Question> &pool, std::string &error);

// The set names in the order the files list them (e.g. "Lab 1", "Classes").
std::vector<std::string> ca3_sections(const std::vector<Question> &pool);

// Start a round. Mock picks 15 questions spread evenly over the sections. The
// practice rounds pick 10 of one kind (Trace it: read the code and answer;
// Find the bug: click the wrong line). The seed decides the picks.
void ca3_start(Ca3Session &s, const std::vector<Question> &pool, Ca3Mode mode, unsigned seed);

const Question *ca3_current(const Ca3Session &s);            // nullptr once every question is done
bool ca3_answer(Ca3Session &s, const std::string &typed, int chosen);   // marks it; true if right
bool ca3_skip(Ca3Session &s);                                // counts as wrong
void ca3_next(Ca3Session &s);                                // move on after answering
bool ca3_finished(const Ca3Session &s);

int ca3_score(const Ca3Session &s);
// (right, asked) for each section, in the pool's order
std::vector<std::pair<std::string, std::pair<int, int>>> ca3_by_section(const Ca3Session &s, const std::vector<std::string> &order);

// A finished mock exam: keeps the best mark. Returns true if it's a new best.
bool ca3_record_mock(Progress &p, int score);

// What the right answer looks like on screen ("741", "line 3", or the option's text)
std::string ca3_answer_text(const Question &q);

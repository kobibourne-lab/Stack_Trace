// screen_ca3.cpp - CA3 revision: Noel's written class exam (short answers, read the code).
//
// A menu with three ways to practise, then a round of questions:
//   Mock exam      15 questions spread over Lab 1, Lab 2, Classes and Templates & STL.
//                  No feedback until the end, like the real thing; then a mark out of 15.
//   Practice exam  the same 15, but the answer is shown after each question.
//   Trace it       10 "what does this print / contain" questions, with feedback each time.
//   Find the bug   10 "click the wrong line" questions, with feedback each time.
// Questions are typed answers, options, or a line to click (see ca3.h and content/ca3/).
// The rules are in ca3.cpp; this file only draws them.

#include "app.h"
#include "theme.h"
#include "ui.h"
#include "fx.h"
#include "sfx.h"
#include <cmath>
#include <ctime>

static const float LEFT_W = 660;

static Color mix(Color a, Color b, float k)
{
    return { (unsigned char)(a.r + (b.r - a.r) * k), (unsigned char)(a.g + (b.g - a.g) * k), (unsigned char)(a.b + (b.b - a.b) * k), 255 };
}

static std::string clock_text(double seconds)
{
    int s = (int)seconds;
    return std::to_string(s / 60) + ":" + (s % 60 < 10 ? "0" : "") + std::to_string(s % 60);
}

static void begin_round(App &app, Ca3Mode mode)
{
    ca3_start(app.ca3, app.ca3Pool, mode, (unsigned)std::time(nullptr));
    app.ca3View = 1;
    app.ca3Typed.clear();
    app.ca3Started = GetTime();
    app.ca3NewBest = false;
    mal_react(app.mal, MalMood::Happy, 1.2f);
}

static void finish_round(App &app)
{
    app.ca3View = 2;
    app.ca3Took = GetTime() - app.ca3Started;
    int score = ca3_score(app.ca3), total = (int)app.ca3.questions.size();
    if (app.ca3.mode == Ca3Mode::Mock) {
        app.ca3NewBest = ca3_record_mock(app.progress, score);
        save_progress(app);
    }
    if (total > 0 && score == total) { mal_react(app.mal, MalMood::Cheer, 0); sfx_play(Sfx::LevelUp); fx_burst({ 200, 200 }, 50, COL_GREEN, COL_AMBER); }
    else mal_react(app.mal, MalMood::Happy, 1.6f);
}

// Mark the answer. The mock exam moves straight on (no feedback until the end).
static void submit(App &app, const std::string &typed, int chosen, Vector2 at)
{
    bool right = ca3_answer(app.ca3, typed, chosen);
    app.ca3Typed.clear();
    if (app.ca3.mode == Ca3Mode::Mock) {
        ca3_next(app.ca3);
        if (ca3_finished(app.ca3)) finish_round(app);
        return;
    }
    if (right) { sfx_play(Sfx::Correct); fx_burst(at, 22, COL_GREEN, COL_AMBER); mal_react(app.mal, MalMood::Happy, 1.4f); }
    else { sfx_play(Sfx::Wrong); fx_shake(0.4f); mal_react(app.mal, MalMood::Sad, 1.6f); }
}

// A choice button. In review it shows which was right and which was picked.
static bool option_button(const std::string &label, int number, Rectangle r, bool locked, int rightOne, int picked)
{
    bool hover = !locked && CheckCollisionPointRec(GetMousePosition(), r);
    bool isRight = locked && number == rightOne;
    bool isWrong = locked && number == picked && number != rightOne;
    Color border = COL_LINE, fill = COL_SURFACE, text = COL_TEXT;
    if (isRight) { border = COL_GREEN; text = COL_GREEN; fill = mix(COL_SURFACE, COL_GREEN, 0.16f); }
    else if (isWrong) { border = COL_CORAL; text = COL_CORAL; fill = mix(COL_SURFACE, COL_CORAL, 0.16f); }
    else if (locked) text = COL_MUTED;
    else if (hover) { fill = COL_SURFACE_2; border = COL_TEXT_SOFT; ui_want_hand(); }
    ui_panel(r, fill, border, (isRight || isWrong) ? 2.0f : 1.0f);
    ui_text(std::to_string(number), r.x + 16, r.y + (r.height - 18) / 2, 15, isRight ? COL_GREEN : isWrong ? COL_CORAL : COL_MUTED, FontKind::MonoBold);
    ui_text_wrapped(label, r.x + 46, r.y + 10, r.width - 60, 16, text, FontKind::Mono);
    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

// The question on the left (tag, prompt, code) and the way to answer it on the right.
// answered: feedback is showing (or it's the review): nothing more can be clicked.
// given: what was answered, for the highlights (nullptr while it's still open).
static void draw_question(App &app, const Question &q, bool answered, const Ca3Answer *given, bool interactive)
{
    float top = HEADER_H + 24, x = MARGIN, y = top;
    float tagW = ui_text_width(q.mode, 13, FontKind::Mono) + 24;
    ui_panel({ x, y, tagW, 28 }, COL_TEXT, COL_TEXT, 0);
    ui_text(q.mode, x + 12, y + 6, 13, COL_BG, FontKind::Mono);
    ui_text(q.section, x + tagW + 12, y + 7, 13, COL_MUTED, FontKind::Mono);
    y += 44;
    y += ui_text_wrapped(q.prompt, x, y, LEFT_W, 21, COL_TEXT, FontKind::UiBold) + 12;

    if (!q.code.empty()) {
        const float lineH = 16 * 1.55f;
        float codeH = q.code.size() * lineH + 20;
        bool clickable = interactive && !answered && q.kind == QuestionKind::Line;
        int highlight = 0;
        Color hc = COL_GREEN;
        if (answered && q.kind == QuestionKind::Line) {
            bool right = given != nullptr && given->correct;
            highlight = right ? q.answer : (given != nullptr && given->chosen > 0 ? given->chosen : q.answer);
            hc = (given != nullptr && !given->correct) ? COL_CORAL : COL_GREEN;
        }
        float codeY = y;
        int clicked = ui_code(q.code, { x, y, LEFT_W, codeH }, highlight, hc, clickable);
        if (clicked > 0) submit(app, "", clicked, { x + LEFT_W * 0.45f, codeY + 10 + (clicked - 0.5f) * lineH });
        y += codeH + 8;
        if (clickable) ui_text("Click the line you think is wrong.", x, y, 13, COL_MUTED);
    }

    float rx = x + LEFT_W + 24, rw = SCREEN_W - MARGIN - rx, ry = top;
    if (q.kind == QuestionKind::Choice) {
        for (int i = 0; i < (int)q.options.size(); i++) {
            float h = fmaxf(48.0f, ui_text_wrapped_height(q.options[i], rw - 60, 16, FontKind::Mono) + 22);
            Rectangle r = { rx, ry, rw, h };
            bool locked = !interactive || answered;
            if (option_button(q.options[i], i + 1, r, locked, q.answer, given ? given->chosen : 0))
                submit(app, "", i + 1, { r.x + r.width / 2, r.y + h / 2 });
            if (interactive && !answered && i < 9 && IsKeyPressed(KEY_ONE + i)) submit(app, "", i + 1, { r.x + r.width / 2, r.y + h / 2 });
            ry += h + 10;
        }
    } else if (q.kind == QuestionKind::Type) {
        ui_text("YOUR ANSWER", rx, ry, 13, COL_MUTED, FontKind::Mono);
        ry += 22;
        Rectangle box = { rx, ry, rw, 54 };
        bool right = given != nullptr && given->correct;
        Color border = !answered ? COL_BLUE : (right ? COL_GREEN : COL_CORAL);
        ui_panel(box, mix(COL_SURFACE, border, answered ? 0.14f : 0.0f), border, 2);
        std::string shown = answered ? (given && given->given ? given->typed : "(skipped)") : app.ca3Typed;
        ui_text(shown, box.x + 16, box.y + 14, 22, answered ? border : COL_TEXT, FontKind::MonoBold);
        if (!answered && interactive && fmodf((float)GetTime(), 1.0f) < 0.55f) {
            float cx = box.x + 16 + ui_text_width(shown, 22, FontKind::MonoBold) + 2;
            DrawRectangle((int)cx, (int)box.y + 12, 2, 30, COL_TEXT);
        }
        ry += 70;
        if (!answered && interactive) {
            ui_text("Type it, then press ENTER.", rx, ry, 14, COL_MUTED);
            ry += 24;
            ui_text("Spaces, commas and { } don't matter.", rx, ry, 13, COL_MUTED);
            ry += 30;
            for (int c = GetCharPressed(); c > 0; c = GetCharPressed())
                if (c >= 32 && c < 127 && app.ca3Typed.size() < 48) app.ca3Typed += (char)c;
            if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && !app.ca3Typed.empty()) app.ca3Typed.pop_back();
            if ((IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) && !app.ca3Typed.empty())
                submit(app, app.ca3Typed, 0, { box.x + box.width / 2, box.y + 27 });
        }
    }
    if (interactive && !answered) {
        // Mal waits; a skip button for the ones you can't do
        mal_set_base(app.mal, MalMood::Idle);
        mal_draw(app.mal, { rx + 50, ry + 120 }, 72);
        std::string hint = app.ca3.mode == Ca3Mode::Mock ? "Exam conditions: no feedback until the end. Stuck? Skip it and move on."
                                                           : "Take your time. You'll see why after you answer.";
        mal_say(hint, rx + 110, ry + 22, rw - 110, { rx + 82, ry + 60 });
        if (ui_button("Skip", { rx + rw - 110, ry + 150, 110, 40 }, ButtonStyle::Outline, COL_MUTED)) {
            ca3_skip(app.ca3);
            app.ca3Typed.clear();
            if (app.ca3.mode == Ca3Mode::Mock) { ca3_next(app.ca3); if (ca3_finished(app.ca3)) finish_round(app); }
        }
    }
}

// Feedback box under the answer in the practice rounds, and in the review
static void draw_feedback(App &app, const Question &q, const Ca3Answer &a, float rx, float ry, float rw, bool review)
{
    Color vc = a.correct ? COL_GREEN : COL_CORAL;
    std::string verdict = a.correct ? "Correct!" : (a.given ? "Not quite" : "Skipped");
    if (!a.correct) verdict += ". The answer is " + ca3_answer_text(q);
    float textW = rw - 140;
    float textH = ui_text_wrapped_height(verdict, textW, 20, FontKind::UiBold) + ui_text_wrapped_height(q.explain, textW, 15) + 16;
    float boxH = fmaxf(textH + 90, 190);
    Rectangle box = { rx, ry, rw, boxH };
    ui_panel(box, mix(COL_SURFACE, vc, 0.1f), vc, 1.5f);
    mal_draw(app.mal, { box.x + 62, box.y + boxH - 22 }, 80);
    float h = ui_text_wrapped(verdict, rx + 120, box.y + 16, textW, 20, vc, FontKind::UiBold);
    ui_text_wrapped(q.explain, rx + 120, box.y + 24 + h, textW, 15, COL_TEXT_SOFT);
    (void)app; (void)review;
}

static void draw_round(App &app)
{
    Ca3Session &s = app.ca3;
    const Question *cur = ca3_current(s);
    if (cur == nullptr) { finish_round(app); return; }
    Question q = *cur;   // answering can change the session, so draw from a copy
    int total = (int)s.questions.size();

    // Progress and the clock, top right
    float bw = 200;
    Rectangle bar = { SCREEN_W - MARGIN - bw, 26, bw, 12 };
    DrawRectangleRounded(bar, 1, 8, COL_LINE_SOFT);
    float done = (float)(s.index + (s.answered ? 1 : 0)) / total;
    if (done > 0.01f) DrawRectangleRounded({ bar.x, bar.y, bar.width * done, bar.height }, 1, 8, COL_GREEN);
    std::string head = "Question " + std::to_string(s.index + 1) + " of " + std::to_string(total);
    ui_text(head, bar.x - 20 - ui_text_width(head, 15, FontKind::MonoBold), 24, 15, COL_TEXT, FontKind::MonoBold);
    ui_text(clock_text(GetTime() - app.ca3Started), bar.x - 20 - ui_text_width(head, 15, FontKind::MonoBold) - 70, 24, 15, COL_MUTED, FontKind::Mono);

    const Ca3Answer a = s.answers[s.index];
    draw_question(app, q, s.answered, &a, true);

    if (s.answered && s.mode != Ca3Mode::Mock) {
        float rx = MARGIN + LEFT_W + 24, rw = SCREEN_W - MARGIN - rx;
        float ry = HEADER_H + 24 + (q.kind == QuestionKind::Choice ? 4 * 60.0f : (q.kind == QuestionKind::Type ? 92.0f : 0.0f)) + 16;
        if (ry > SCREEN_H - FOOTER_H - 260) ry = SCREEN_H - FOOTER_H - 260;
        draw_feedback(app, q, a, rx, ry, rw, false);
        bool last = s.index + 1 >= total;
        std::string label = last ? "See results" : "Continue";
        float bwid = ui_text_width(label, 16, FontKind::UiBold) + 48;
        float by = ry + fmaxf(ui_text_wrapped_height(q.explain, rw - 140, 15) + 106, 190) + 12;
        if (ui_button(label, { rx + rw - bwid, by, bwid, 46 }, ButtonStyle::Primary, a.correct ? COL_GREEN : COL_CORAL)
            || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_RIGHT)) {
            ca3_next(s);
            if (ca3_finished(s)) finish_round(app);
        }
    }
}

static void draw_menu(App &app)
{
    float x = MARGIN, y = HEADER_H + 30;
    ui_text("CA3", x, y, 64, COL_PURPLE, FontKind::MonoBold);
    ui_text("Class exam revision", x + 190, y + 6, 28, COL_TEXT, FontKind::UiBold);
    ui_text("Wed 2 Dec, 10am  -  written, short answers, read the code  -  10 to 15 questions  -  15%", x + 190, y + 44, 15, COL_TEXT_SOFT, FontKind::Mono);
    y += 100;
    ui_text("Covers Lab 1, Lab 2, Classes and Templates & STL. The questions come from Noel's own examples and notes.", x, y, 15, COL_MUTED, FontKind::Mono);
    y += 40;

    if (app.ca3Pool.empty()) {
        ui_text("No CA3 questions loaded", x, y, 22, COL_CORAL, FontKind::UiBold);
        ui_text_wrapped(app.ca3Error, x, y + 36, 900, 15, COL_TEXT_SOFT, FontKind::Mono);
        return;
    }

    struct Card { const char *title, *line1, *line2; Ca3Mode mode; Color color; };
    Card cards[4] = {
        { "Mock exam", "15 questions from every section.", "No feedback until the end, then a mark out of 15.", Ca3Mode::Mock, COL_PURPLE },
        { "Practice exam", "15 questions from every section.", "You see the answer and why after each one.", Ca3Mode::Practice, COL_GREEN },
        { "Trace it", "10 questions: what does this print,", "or what is in the array afterwards?", Ca3Mode::Trace, COL_BLUE },
        { "Find the bug", "10 questions: click the line that's wrong,", "or that won't compile.", Ca3Mode::Bugs, COL_AMBER },
    };
    for (int i = 0; i < 4; i++) {
        Rectangle r = { x, y + i * 96.0f, 700, 86 };
        bool hover = CheckCollisionPointRec(GetMousePosition(), r);
        if (hover) ui_want_hand();
        ui_panel(r, hover ? COL_SURFACE_2 : COL_SURFACE, cards[i].color, hover ? 2.0f : 1.0f);
        ui_text(cards[i].title, r.x + 24, r.y + 10, 26, cards[i].color, FontKind::UiBold);
        ui_text(cards[i].line1, r.x + 24, r.y + 44, 15, COL_TEXT_SOFT, FontKind::Mono);
        ui_text(cards[i].line2, r.x + 24, r.y + 63, 15, COL_TEXT_SOFT, FontKind::Mono);
        ui_text(std::to_string(i + 1), r.x + r.width - 44, r.y + 26, 30, COL_MUTED, FontKind::MonoBold);
        if ((hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) || IsKeyPressed(KEY_ONE + i)) { begin_round(app, cards[i].mode); return; }
    }

    // The question bank and your best mock mark, on the right
    float rx = x + 740, rw = SCREEN_W - MARGIN - rx;
    ui_text("QUESTION BANK", rx, y, 13, COL_MUTED, FontKind::Mono);
    float sy = y + 26;
    for (const std::string &name : ca3_sections(app.ca3Pool)) {
        int n = 0, bugs = 0;
        for (const Question &q : app.ca3Pool) if (q.section == name) { n++; if (q.kind == QuestionKind::Line) bugs++; }
        ui_text(name, rx, sy, 17, COL_TEXT, FontKind::UiBold);
        std::string count = std::to_string(n) + " questions";
        ui_text(count, rx + rw - ui_text_width(count, 14, FontKind::Mono), sy + 2, 14, COL_MUTED, FontKind::Mono);
        sy += 30;
    }
    sy += 16;
    if (app.progress.ca3Attempts > 0) {
        ui_text("BEST MOCK EXAM", rx, sy, 13, COL_MUTED, FontKind::Mono);
        ui_text(std::to_string(app.progress.ca3Best) + " / " + std::to_string(CA3_MOCK_QUESTIONS), rx, sy + 22, 40, COL_GREEN, FontKind::MonoBold);
        ui_text(std::to_string(app.progress.ca3Attempts) + (app.progress.ca3Attempts == 1 ? " attempt" : " attempts"), rx, sy + 74, 14, COL_MUTED, FontKind::Mono);
    } else {
        ui_text("No mock exam finished yet.", rx, sy, 15, COL_MUTED, FontKind::Mono);
    }
    mal_set_base(app.mal, MalMood::Idle);
    mal_draw(app.mal, { rx + rw - 70, SCREEN_H - FOOTER_H - 30.0f }, 110);
    if (!app.ca3Error.empty())
        ui_text("Some files didn't load: " + app.ca3Error, x, SCREEN_H - FOOTER_H - 6, 11, COL_CORAL, FontKind::Mono);
}

static void draw_results(App &app)
{
    Ca3Session &s = app.ca3;
    int total = (int)s.questions.size(), score = ca3_score(s);
    float x = MARGIN, y = HEADER_H + 36;
    bool good = total > 0 && score * 4 >= total * 3;   // three quarters or better
    ui_text(std::to_string(score), x, y, 96, good ? COL_GREEN : COL_AMBER, FontKind::MonoBold);
    float bx = x + ui_text_width(std::to_string(score), 96, FontKind::MonoBold);
    ui_text(" / " + std::to_string(total), bx, y + 44, 44, COL_MUTED, FontKind::MonoBold);
    const char *name = s.mode == Ca3Mode::Mock ? "Mock exam" : s.mode == Ca3Mode::Practice ? "Practice exam" : (s.mode == Ca3Mode::Trace ? "Trace it" : "Find the bug");
    ui_text(name, x + 300, y + 4, 28, COL_TEXT, FontKind::UiBold);
    std::string line = score == total ? "Full marks!" : (good ? "Strong. Check the ones you missed." : "Keep going: review what you missed.");
    ui_text(line, x + 300, y + 44, 17, good ? COL_GREEN : COL_AMBER);
    ui_text("took " + clock_text(app.ca3Took), x + 300, y + 74, 15, COL_MUTED, FontKind::Mono);
    if (s.mode == Ca3Mode::Mock)
        ui_text(app.ca3NewBest ? "New best mock mark!" : "Best so far: " + std::to_string(app.progress.ca3Best) + " / " + std::to_string(CA3_MOCK_QUESTIONS),
                x + 300, y + 96, 15, app.ca3NewBest ? COL_GREEN : COL_MUTED, FontKind::Mono);
    y += 150;

    // How each section went
    ui_text("BY SECTION", x, y, 13, COL_MUTED, FontKind::Mono);
    y += 26;
    for (auto &sec : ca3_by_section(s, ca3_sections(app.ca3Pool))) {
        ui_text(sec.first, x, y, 17, COL_TEXT, FontKind::UiBold);
        float frac = (float)sec.second.first / sec.second.second;
        Rectangle track = { x + 220, y + 5, 240, 12 };
        DrawRectangleRounded(track, 1, 8, COL_LINE_SOFT);
        if (frac > 0.01f) DrawRectangleRounded({ track.x, track.y, track.width * frac, track.height }, 1, 8, frac >= 0.75f ? COL_GREEN : (frac >= 0.5f ? COL_AMBER : COL_CORAL));
        ui_text(std::to_string(sec.second.first) + " / " + std::to_string(sec.second.second), x + 476, y, 16, COL_TEXT_SOFT, FontKind::Mono);
        y += 30;
    }
    y += 20;

    // The ones to revise
    std::vector<int> missed;
    for (int i = 0; i < total; i++) if (!s.answers[i].correct) missed.push_back(i);
    if (!missed.empty()) {
        ui_text("TO REVISE", x, y, 13, COL_AMBER, FontKind::Mono);
        y += 24;
        int shown = 0;
        for (int i : missed) {
            if (shown++ >= 6) { ui_text("...and " + std::to_string(missed.size() - 6) + " more (see Review answers)", x, y, 14, COL_MUTED, FontKind::Mono); y += 24; break; }
            ui_text("Q" + std::to_string(i + 1), x, y, 15, COL_TEXT, FontKind::MonoBold);
            std::string p = s.questions[i].prompt;
            if (p.size() > 70) p = p.substr(0, 67) + "...";
            ui_text(s.questions[i].section + ": " + p, x + 50, y, 14, COL_TEXT_SOFT, FontKind::Mono);
            y += 24;
        }
    }

    float by = SCREEN_H - FOOTER_H - 66;
    if (ui_button("Review answers", { x, by, 190, 50 }, ButtonStyle::Primary, COL_BLUE) || IsKeyPressed(KEY_V)) { app.ca3View = 3; app.ca3Review = 0; return; }
    if (ui_button("Try again", { x + 206, by, 150, 50 }, ButtonStyle::Outline, COL_TEXT) || IsKeyPressed(KEY_R)) { begin_round(app, s.mode); return; }
    if (ui_button("CA3 menu", { x + 372, by, 150, 50 }, ButtonStyle::Outline, COL_TEXT) || IsKeyPressed(KEY_ENTER)) { app.ca3View = 0; return; }
    mal_draw(app.mal, { 1060, SCREEN_H - FOOTER_H - 60.0f }, 130);
}

static void draw_review(App &app)
{
    Ca3Session &s = app.ca3;
    int total = (int)s.questions.size();
    if (app.ca3Review < 0) app.ca3Review = 0;
    if (app.ca3Review >= total) app.ca3Review = total - 1;
    if (IsKeyPressed(KEY_RIGHT) && app.ca3Review + 1 < total) app.ca3Review++;
    if (IsKeyPressed(KEY_LEFT) && app.ca3Review > 0) app.ca3Review--;
    Question q = s.questions[app.ca3Review];
    Ca3Answer a = s.answers[app.ca3Review];

    std::string head = "Review " + std::to_string(app.ca3Review + 1) + " of " + std::to_string(total);
    ui_text(head, SCREEN_W - MARGIN - ui_text_width(head, 16, FontKind::MonoBold), 24, 16, COL_TEXT, FontKind::MonoBold);
    draw_question(app, q, true, &a, false);

    float rx = MARGIN + LEFT_W + 24, rw = SCREEN_W - MARGIN - rx;
    float ry = HEADER_H + 24 + (q.kind == QuestionKind::Choice ? 4 * 60.0f : (q.kind == QuestionKind::Type ? 92.0f : 0.0f)) + 16;
    if (ry > SCREEN_H - FOOTER_H - 260) ry = SCREEN_H - FOOTER_H - 260;
    draw_feedback(app, q, a, rx, ry, rw, true);
    float by = SCREEN_H - FOOTER_H - 60;
    if (ui_button("Back", { MARGIN, by, 110, 44 }, ButtonStyle::Outline, COL_TEXT)) { app.ca3View = 2; return; }
    if (ui_button("Previous", { rx, by, 120, 44 }, app.ca3Review > 0 ? ButtonStyle::Outline : ButtonStyle::Disabled, COL_TEXT) && app.ca3Review > 0) app.ca3Review--;
    if (ui_button("Next", { rx + 132, by, 120, 44 }, app.ca3Review + 1 < total ? ButtonStyle::Primary : ButtonStyle::Disabled, COL_BLUE) && app.ca3Review + 1 < total) app.ca3Review++;
}

void screen_ca3(App &app)
{
    if (IsKeyPressed(KEY_ESCAPE)) {
        if (app.ca3View == 0) app.screen = Screen::ExamPrep;
        else if (app.ca3View == 3) app.ca3View = 2;
        else app.ca3View = 0;   // leave a round: it isn't saved, the mock exam only counts when finished
        app.ca3Typed.clear();
        return;
    }
    ui_header("CA3 revision  >  Class exam, Wed 2 Dec");
    // The header button is for the menu and the results; a round and the review have their own buttons and keys
    if ((app.ca3View == 0 || app.ca3View == 2)
        && ui_button(app.ca3View == 0 ? "Back to Exam prep" : "CA3 menu", { SCREEN_W - MARGIN - 190, 12, 190, 40 }, ButtonStyle::Outline, COL_TEXT)) {
        if (app.ca3View == 0) app.screen = Screen::ExamPrep; else app.ca3View = 0;
        return;
    }
    switch (app.ca3View) {
        case 0: draw_menu(app); ui_footer_hints({ "1 2 3 4 choose", "ESC Exam prep" }); break;
        case 1: draw_round(app); ui_footer_hints({ "ENTER answer / continue", "1-4 choose", "ESC leave the round" }); break;
        case 2: draw_results(app); ui_footer_hints({ "V review", "R try again", "ENTER CA3 menu" }); break;
        default: draw_review(app); ui_footer_hints({ "LEFT RIGHT questions", "ESC results" }); break;
    }
}

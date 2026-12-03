// Mimo · (c) 2026 Emilly Budri · MIT License · https://github.com/emillybudri/mimo
#include "../app.h"

#include <algorithm>
#include <cmath>

namespace {

constexpr float kP = 18.f, kHeader = 60.f, kRow = 32.f;
constexpr int kMaxRows = 30;

enum : UINT { kToggle = kWidgetCommand, kEdit, kCopy, kUp, kDown, kDelete, kAdd, kClearDone, kRename, kClearAll };
enum class Part { None, Add, Title, Circle, Text, Remove };

struct Task {
    bool done = false;
    std::wstring text;
};

class Tasks final : public Widget {
public:
    void Load(const Ini& ini) override {
        width_ = std::clamp(static_cast<float>(ini.Number(id, L"Largura", 340)), 220.f, 900.f);
        title_ = ini.Get(id, L"Titulo", T(L"Tarefas", L"Tasks"));
        tasks_.clear();
        std::wstring text;
        if (ReadText(app::DataPath(*this, L"tarefas.txt"), text)) {
            for (auto line : Lines(text)) {
                if (Trim(line).empty() || static_cast<int>(tasks_.size()) >= kMaxRows) continue;
                Task t;
                if (line.size() >= 2 && (line[0] == L'0' || line[0] == L'1') && line[1] == L'\t') {
                    t.done = line[0] == L'1';
                    line.erase(0, 2);
                }
                t.text = line;
                tasks_.push_back(t);
            }
        }
        if (tasks_.empty()) tasks_.push_back({});
    }

    D2D1_SIZE_F Size() override { return {width_, kHeader + kRow * static_cast<float>(tasks_.size()) + 12.f}; }

    void Draw(Canvas& c) override {
        D2D1_SIZE_F size = Size();
        c.Panel(size.width, size.height);
        c.FillRound(D2D1::RectF(kP, 16, kP + 30, 46), 9, c.theme.surface);
        c.Line(kP + 8, 31, kP + 13, 36, c.theme.accent, 2.4f);
        c.Line(kP + 13, 36, kP + 22, 25, c.theme.accent, 2.4f);

        TextStyle title;
        title.size = 16.f;
        title.weight = DWRITE_FONT_WEIGHT_SEMI_BOLD;
        title.middle = true;
        if (!(Editing(*this) && editRow_ < 0)) c.Text(title_, D2D1::RectF(kP + 42, 16, width_ - 100, 46), title, c.theme.text);

        int done = static_cast<int>(std::count_if(tasks_.begin(), tasks_.end(), [](const Task& t) { return t.done && !t.text.empty(); }));
        int total = static_cast<int>(std::count_if(tasks_.begin(), tasks_.end(), [](const Task& t) { return !t.text.empty(); }));
        TextStyle count;
        count.size = 12.f;
        count.align = Align::Right;
        count.middle = true;
        if (total) c.Text(Format(L"%d/%d", done, total), D2D1::RectF(width_ - 120, 16, width_ - kP - 34, 46), count, c.theme.muted);
        float ax = width_ - kP - 13;
        if (hoverPart_ == Part::Add) c.FillCircle(ax, 31, 14, c.theme.surface);
        c.Line(ax - 6, 31, ax + 6, 31, c.theme.accent, 2.2f);
        c.Line(ax, 25, ax, 37, c.theme.accent, 2.2f);

        TextStyle item;
        item.size = 14.f;
        item.middle = true;
        for (int i = 0; i < static_cast<int>(tasks_.size()); i++) {
            const Task& t = tasks_[i];
            float y = RowY(i);
            bool editing = Editing(*this) && editRow_ == i;
            bool hot = hoverRow_ == i && !editing && !dragging_;
            if (hot) c.FillRound(D2D1::RectF(kP - 6, y + 1, width_ - kP + 6, y + kRow - 1), 10, c.theme.surface);
            float cx = kP + 9, cy = y + kRow / 2;
            if (t.done && !t.text.empty()) {
                c.FillCircle(cx, cy, 8, c.theme.accent);
                D2D1_COLOR_F ink = c.theme.bg.a > 0.5f ? c.theme.bg : D2D1::ColorF(0xFFFFFF);
                ink.a = 1.f;
                c.Line(cx - 3.5f, cy, cx - 1, cy + 2.8f, ink, 1.8f);
                c.Line(cx - 1, cy + 2.8f, cx + 3.8f, cy - 2.8f, ink, 1.8f);
            } else {
                c.StrokeCircle(cx, cy, 7.5f, hot && hoverPart_ == Part::Circle ? c.theme.accent : c.theme.muted, 1.8f);
            }
            if (editing) continue;
            float tx = kP + 28, right = width_ - kP - (hot ? 26.f : 0.f);
            D2D1_RECT_F r = D2D1::RectF(tx, y, right, y + kRow);
            if (t.text.empty()) {
                if (hot) c.Text(T(L"Escreva uma tarefa…", L"Write a task…"), r, item, WithAlpha(c.theme.muted, 0.7f));
            } else {
                c.Text(t.text, r, item, t.done ? c.theme.muted : c.theme.text);
                if (t.done) {
                    float w = std::min(c.Measure(t.text, item).width, right - tx);
                    c.Line(tx, y + kRow / 2 + 1, tx + w, y + kRow / 2 + 1, WithAlpha(c.theme.muted, 0.8f), 1.2f);
                }
            }
            if (hot && !t.text.empty()) {
                float rx = width_ - kP - 8;
                D2D1_COLOR_F col = hoverPart_ == Part::Remove ? c.theme.accent : c.theme.muted;
                c.Line(rx - 4.5f, cy - 4.5f, rx + 4.5f, cy + 4.5f, col, 1.8f);
                c.Line(rx + 4.5f, cy - 4.5f, rx - 4.5f, cy + 4.5f, col, 1.8f);
            }
        }
        if (dragging_ && dropRow_ >= 0 && dropRow_ != pressRow_) {
            float y = RowY(dropRow_) + (dropRow_ > pressRow_ ? kRow : 0.f);
            c.Line(kP, y, width_ - kP, y, c.theme.accent, 2.f);
        }
    }

    void Mouse(UINT msg, float mx, float my) override {
        int row = -1;
        Part part = HitTest(mx, my, row);
        switch (msg) {
        case WM_MOUSEMOVE:
            if (pressPart_ == Part::Text && !dragging_ && std::fabs(my - pressY_) > 6.f) dragging_ = true;
            if (dragging_) {
                int target = std::clamp(static_cast<int>(std::floor((my - kHeader) / kRow)), 0, static_cast<int>(tasks_.size()) - 1);
                if (target != dropRow_) {
                    dropRow_ = target;
                    app::Redraw(*this);
                }
                return;
            }
            if (row != hoverRow_ || part != hoverPart_) {
                hoverRow_ = row;
                hoverPart_ = part;
                app::Redraw(*this);
            }
            return;
        case WM_LBUTTONDOWN:
            pressPart_ = part;
            pressRow_ = row;
            pressY_ = my;
            dragging_ = false;
            dropRow_ = -1;
            return;
        case WM_LBUTTONUP: {
            Part pressed = pressPart_;
            int from = pressRow_;
            bool dragged = dragging_;
            pressPart_ = Part::None;
            dragging_ = false;
            if (dragged) {
                if (dropRow_ >= 0 && dropRow_ != from) {
                    Task t = tasks_[from];
                    tasks_.erase(tasks_.begin() + from);
                    tasks_.insert(tasks_.begin() + dropRow_, t);
                    Save();
                }
                dropRow_ = -1;
                app::Redraw(*this);
                return;
            }
            if (part != pressed || row != from) return;
            if (part == Part::Add) AddTask();
            else if (part == Part::Title) EditTitle();
            else if (part == Part::Remove) RemoveRow(row);
            else if (part == Part::Circle && !tasks_[row].text.empty()) Toggle(row);
            else if (part == Part::Circle || part == Part::Text) BeginEdit(row);
            return;
        }
        case WM_RBUTTONUP: menuRow_ = row; return;
        }
    }

    void MouseLeave() override {
        if (hoverRow_ < 0 && hoverPart_ == Part::None) return;
        hoverRow_ = -1;
        hoverPart_ = Part::None;
        app::Redraw(*this);
    }

    void Menu(HMENU m) override {
        int r = menuRow_;
        menuRow_ = -1;
        targetRow_ = r;
        int n = static_cast<int>(tasks_.size());
        if (r >= 0 && r < n) {
            bool has = !tasks_[r].text.empty();
            if (has) AppendMenuW(m, MF_STRING, kToggle, tasks_[r].done ? T(L"Desmarcar", L"Mark as not done") : T(L"Concluir", L"Mark as done"));
            AppendMenuW(m, MF_STRING, kEdit, has ? T(L"Editar", L"Edit") : T(L"Escrever tarefa", L"Write task"));
            if (has) AppendMenuW(m, MF_STRING, kCopy, T(L"Copiar texto", L"Copy text"));
            AppendMenuW(m, MF_STRING | (r > 0 ? 0 : MF_GRAYED), kUp, T(L"Mover para cima", L"Move up"));
            AppendMenuW(m, MF_STRING | (r < n - 1 ? 0 : MF_GRAYED), kDown, T(L"Mover para baixo", L"Move down"));
            AppendMenuW(m, MF_STRING, kDelete, T(L"Excluir", L"Delete"));
            AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
        }
        AppendMenuW(m, MF_STRING | (n < kMaxRows ? 0 : MF_GRAYED), kAdd, T(L"Adicionar tarefa", L"Add task"));
        AppendMenuW(m, MF_STRING, kClearDone, T(L"Remover concluídas", L"Remove completed"));
        AppendMenuW(m, MF_STRING, kRename, T(L"Renomear lista", L"Rename list"));
        AppendMenuW(m, MF_STRING, kClearAll, T(L"Apagar todas…", L"Clear all…"));
    }

    bool Command(UINT cmd) override {
        int r = targetRow_, n = static_cast<int>(tasks_.size());
        bool valid = r >= 0 && r < n;
        switch (cmd) {
        case kToggle:
            if (valid) Toggle(r);
            return false;
        case kEdit:
            if (valid) BeginEdit(r);
            return false;
        case kCopy:
            if (valid) CopyToClipboard(hwnd, tasks_[r].text);
            return false;
        case kUp:
            if (valid && r > 0) Swap(r, r - 1);
            return true;
        case kDown:
            if (valid && r < n - 1) Swap(r, r + 1);
            return true;
        case kDelete:
            if (valid) RemoveRow(r);
            return false;
        case kAdd: AddTask(); return false;
        case kClearDone:
            tasks_.erase(std::remove_if(tasks_.begin(), tasks_.end(), [](const Task& t) { return t.done; }), tasks_.end());
            if (tasks_.empty()) tasks_.push_back({});
            Save();
            return true;
        case kRename: EditTitle(); return false;
        case kClearAll:
            if (MessageBoxW(hwnd, T(L"Apagar todas as tarefas desta lista?", L"Clear every task in this list?"), title_.c_str(),
                            MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) == IDYES) {
                tasks_.assign(1, {});
                Save();
            }
            return true;
        }
        return false;
    }

private:
    static float RowY(int i) { return kHeader + kRow * static_cast<float>(i); }

    Part HitTest(float mx, float my, int& row) const {
        row = -1;
        if (my < kHeader - 4) {
            if (mx > width_ - kP - 30 && my > 14 && my < 48) return Part::Add;
            if (mx > kP + 36 && mx < width_ - 100 && my > 14 && my < 48) return Part::Title;
            return Part::None;
        }
        int r = static_cast<int>(std::floor((my - kHeader) / kRow));
        if (r < 0 || r >= static_cast<int>(tasks_.size()) || mx < kP - 6 || mx > width_ - kP + 6) return Part::None;
        row = r;
        if (mx > width_ - kP - 20 && !tasks_[r].text.empty()) return Part::Remove;
        if (mx < kP + 22) return Part::Circle;
        return Part::Text;
    }

    void Save() {
        std::wstring out;
        for (const auto& t : tasks_) {
            if (t.text.empty()) continue;
            out += (t.done ? L"1\t" : L"0\t") + t.text + L"\r\n";
        }
        WriteTextAtomic(app::DataPath(*this, L"tarefas.txt"), out);
    }

    void Toggle(int r) {
        tasks_[r].done = !tasks_[r].done;
        Save();
        app::Redraw(*this);
    }

    void Swap(int a, int b) {
        std::swap(tasks_[a], tasks_[b]);
        Save();
    }

    void RemoveRow(int r) {
        tasks_.erase(tasks_.begin() + r);
        if (tasks_.empty()) tasks_.push_back({});
        hoverRow_ = -1;
        Save();
        app::Redraw(*this);
    }

    void AddTask() {
        int target = -1;
        for (int i = 0; i < static_cast<int>(tasks_.size()); i++)
            if (tasks_[i].text.empty()) {
                target = i;
                break;
            }
        if (target < 0 && static_cast<int>(tasks_.size()) < kMaxRows) {
            tasks_.push_back({});
            target = static_cast<int>(tasks_.size()) - 1;
            app::Redraw(*this);
        }
        if (target >= 0) BeginEdit(target);
    }

    void BeginEdit(int row) {
        editRow_ = row;
        float y = RowY(row);
        app::Redraw(*this);
        OpenEditor(*this, D2D1::RectF(kP + 22, y + 2, width_ - kP + 4, y + kRow - 2), tasks_[row].text, false, 14.f,
                   [this, row](EditResult result, const std::wstring& text) {
                       editRow_ = -1;
                       if (result != EditResult::Cancel && row < static_cast<int>(tasks_.size())) {
                           tasks_[row].text = Trim(text);
                           if (tasks_[row].text.empty()) tasks_[row].done = false;
                       }
                       if (result == EditResult::Next) {
                           int next = row + 1;
                           if (next >= static_cast<int>(tasks_.size()) && next < kMaxRows) tasks_.push_back({});
                           Save();
                           app::Redraw(*this);
                           if (next < static_cast<int>(tasks_.size())) BeginEdit(next);
                           return;
                       }
                       Save();
                       app::Redraw(*this);
                   });
    }

    void EditTitle() {
        editRow_ = -1;
        app::Redraw(*this);
        OpenEditor(*this, D2D1::RectF(kP + 36, 16, width_ - 100, 46), title_, false, 16.f,
                   [this](EditResult result, const std::wstring& text) {
                       std::wstring t = Trim(text);
                       if (result != EditResult::Cancel && !t.empty() && t != title_) {
                           title_ = t;
                           app::SetOption(*this, L"Titulo", title_);
                       }
                       app::Redraw(*this);
                   });
    }

    std::vector<Task> tasks_;
    std::wstring title_;
    float width_ = 340.f;
    int hoverRow_ = -1, menuRow_ = -1, targetRow_ = -1, editRow_ = -1, pressRow_ = -1, dropRow_ = -1;
    Part hoverPart_ = Part::None, pressPart_ = Part::None;
    float pressY_ = 0.f;
    bool dragging_ = false;
};

}

std::unique_ptr<Widget> MakeTasks() { return std::make_unique<Tasks>(); }

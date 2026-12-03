#include "app.h"

std::unique_ptr<Widget> MakeClock();
std::unique_ptr<Widget> MakeAnalogClock();
std::unique_ptr<Widget> MakeCalendar();
std::unique_ptr<Widget> MakeTasks();
std::unique_ptr<Widget> MakeNote();

const std::vector<WidgetType>& WidgetTypes() {
    static const std::vector<WidgetType> types = {
        {L"relogio", L"clock", L"Relógio", L"Clock", MakeClock},
        {L"analogico", L"analog", L"Relógio de ponteiros", L"Analog clock", MakeAnalogClock},
        {L"calendario", L"calendar", L"Calendário", L"Calendar", MakeCalendar},
        {L"tarefas", L"tasks", L"Tarefas", L"Tasks", MakeTasks},
        {L"nota", L"note", L"Nota", L"Note", MakeNote},
    };
    return types;
}

const WidgetType* FindWidgetType(const std::wstring& key) {
    std::wstring k = Lower(Trim(key));
    for (const auto& t : WidgetTypes())
        if (k == t.key || k == t.alias) return &t;
    return nullptr;
}

// Mimo · (c) 2026 Emilly Budri · MIT License · https://github.com/emillybudri/mimo
#include "app.h"

std::unique_ptr<Widget> MakeClock();
std::unique_ptr<Widget> MakeAnalogClock();
std::unique_ptr<Widget> MakeCalendar();
std::unique_ptr<Widget> MakeTasks();
std::unique_ptr<Widget> MakeNote();
std::unique_ptr<Widget> MakeSystemMonitor();
std::unique_ptr<Widget> MakeNetwork();
std::unique_ptr<Widget> MakeCountdown();
std::unique_ptr<Widget> MakeQuotes();
std::unique_ptr<Widget> MakeLauncher();
std::unique_ptr<Widget> MakePicture();

const std::vector<WidgetType>& WidgetTypes() {
    static const std::vector<WidgetType> types = {
        {L"relogio", L"clock", L"Relógio", L"Clock", MakeClock},
        {L"analogico", L"analog", L"Relógio de ponteiros", L"Analog clock", MakeAnalogClock},
        {L"calendario", L"calendar", L"Calendário", L"Calendar", MakeCalendar},
        {L"tarefas", L"tasks", L"Tarefas", L"Tasks", MakeTasks},
        {L"nota", L"note", L"Nota", L"Note", MakeNote},
        {L"sistema", L"system", L"Sistema", L"System", MakeSystemMonitor},
        {L"rede", L"network", L"Rede", L"Network", MakeNetwork},
        {L"contagem", L"countdown", L"Contagem regressiva", L"Countdown", MakeCountdown},
        {L"frases", L"quotes", L"Frases", L"Quotes", MakeQuotes},
        {L"atalhos", L"launcher", L"Atalhos", L"Shortcuts", MakeLauncher},
        {L"foto", L"picture", L"Foto", L"Photo", MakePicture},
    };
    return types;
}

const WidgetType* FindWidgetType(const std::wstring& key) {
    std::wstring k = Lower(Trim(key));
    for (const auto& t : WidgetTypes())
        if (k == t.key || k == t.alias) return &t;
    return nullptr;
}

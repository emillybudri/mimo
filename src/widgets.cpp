#include "app.h"

std::unique_ptr<Widget> MakeClock();

const std::vector<WidgetType>& WidgetTypes() {
    static const std::vector<WidgetType> types = {
        {L"relogio", L"clock", L"Relógio", L"Clock", MakeClock},
    };
    return types;
}

const WidgetType* FindWidgetType(const std::wstring& key) {
    std::wstring k = Lower(Trim(key));
    for (const auto& t : WidgetTypes())
        if (k == t.key || k == t.alias) return &t;
    return nullptr;
}

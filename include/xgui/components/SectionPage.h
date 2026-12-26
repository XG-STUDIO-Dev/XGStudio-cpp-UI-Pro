// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "xgui/Control.h"
#include "xgui/components/ScrollView.h"

#include <functional>
#include <string>
#include <vector>

namespace xgui {

class VirtualStack;

class SectionPage : public ScrollView {
public:
    // 名字不叫 Section：宿主里往往已经有一个 Section() 辅助函数，
    // 建个同名类会把函数名整片遮住（类型名优先于函数名）。
    struct Entry {
        std::wstring title;  // 段标题，空表示没有标题行
        std::wstring note;  // 标题下的小字说明，空表示省略
        float estimate = 96.f;  // 没实测前的估值，只影响滚动条长度
        std::function<Control*()> build;
    };

    SectionPage();
    ~SectionPage() override;

    void SetSections(std::vector<Entry> secs);
    int SectionCount() const { return (int)sections_.size(); }

    void SetGap(float g);

    int LiveCount() const;
    int FirstVisible() const;
    int LastVisible() const;
    void ScrollToSection(int index);

    VirtualStack* Stack() const { return stack_; }

private:
    std::vector<Entry> sections_;
    VirtualStack* stack_ = nullptr;
    float gap_ = 12.f;
};

}

#pragma once
#include "../../TextModule.h"

class BowIndicator : public TextModule {
public:
    BowIndicator();
    ~BowIndicator();

private:
    ValueType visual = BoolValue(false);
    ValueType horizontal = BoolValue(false);
    ValueType hideWhenCharged = BoolValue(false);
    ValueType indicatorSize = FloatValue(120.f);
    ValueType indicatorWidth = FloatValue(30.f);
    ValueType indicatorCol = ColorValue({ 0.043f, 0.059f, 0.078f, 0.8f });
    ValueType indicatorCol2 = ColorValue({ 0.557f, 0.847f, 0.973f, 1.f });
    ValueType indicatorRad = FloatValue(0.f);
    ValueType padding = FloatValue(6.f);

    void render(DrawUtil& dc, bool isDefault, bool inEditor) override;
    std::wstringstream text(bool isDefault, bool inEditor) override;

    std::optional<float> getBowCharge(SDK::ItemStack*);
};

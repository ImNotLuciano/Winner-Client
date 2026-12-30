#include "pch.h"
#include "HUDModule.h"
#include <client/Latite.h>
#include "client/render/WinnerTheme.h"

void HUDModule::renderSelected(DrawUtil& ctx) {
    auto accent = d2d::Color(Latite::get().getAccentColor().getMainColor());
    ctx.fillRoundedRectangle(this->getRect(), accent.asAlpha(0.18f), 10.f);
    ctx.drawRoundedRectangle(this->getRect(), accent, 10.f, 1.5f, DrawUtil::OutlinePosition::Inside);
}

void HUDModule::renderFrame(DrawUtil& ctx) {
    winner::surface(ctx, this->getRect(), winner::bg(0.55f), 10.f, 0.18f);
}

void HUDModule::renderPost(DrawUtil& ctx) {
    ctx.drawText(getRect(), this->getDisplayName(), winner::text(),
                 Renderer::FontSelection::PrimaryRegular, 16.f);
}

void HUDModule::afterLoadConfig() {
    loadStoredPosition();
}

void HUDModule::loadStoredPosition() {
    auto ss = SDK::ClientInstance::get()->getGuiData()->screenSize;
    auto& sp = std::get<Vec2Value>(this->storedPos);
    setPos({ sp.x * ss.x, sp.y * ss.y });
}

void HUDModule::storePos(Vec2 const& ss) {
    auto& vec = std::get<Vec2Value>(storedPos);
    vec.x = rect.left / ss.x;
    vec.y = rect.top / ss.y;
}

d2d::Rect HUDModule::getRect() {
    return { rect.left, rect.top, rect.left + ((rect.getWidth()) * getScale()),
             rect.top + ((rect.getHeight()) * getScale()) };
}

void HUDModule::loadConfig(SettingGroup& resolvedGroup) {
    Module::loadConfig(resolvedGroup);
}

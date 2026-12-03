#include "main_screen.h"

#include "app_context.h"
#include "screens.h"

#include <memory>

int main(){
    using namespace ftxui;
    std::system("clear");

    AppContext ctx;

    std::vector<std::unique_ptr<AppScreen>> screens;
    auto start_menu_screen = std::make_unique<StartMenuScreen>(ctx);
    StartMenuScreen& start_menu_ref = *start_menu_screen;
    screens.push_back(std::move(start_menu_screen));
    screens.push_back(std::make_unique<LoginScreen>(ctx));
    screens.push_back(std::make_unique<RegisterScreen>(ctx));
    screens.push_back(std::make_unique<InformationScreen>(ctx));
    screens.push_back(std::make_unique<MainMenuScreen>(ctx, start_menu_ref));
    screens.push_back(std::make_unique<RegCardScreen>(ctx));
    screens.push_back(std::make_unique<CardInsertScreen>(ctx));
    screens.push_back(std::make_unique<TopupWithdrawScreen>(ctx));
    screens.push_back(std::make_unique<HistoryScreen>(ctx));

    std::vector<Component> tabs;
    for (const auto& screen : screens) {
        tabs.push_back(screen->renderer());
    }

    auto main_tabs = Container::Tab(tabs, &ctx.active_screen);

    ctx.screen.Loop(main_tabs);
    std::system("clear");
    return 0;
}

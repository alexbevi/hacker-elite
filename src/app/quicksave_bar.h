// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/catalog_login_options.h"
#include "ui/message_box.h"
#include <functional>
#include <span>

namespace HackerElite {
class QuicksaveBar {
public:
    static constexpr std::string_view operation = "quicksaves";
    enum class Placement { Desktop, Recovery };
    enum class Operation { Load, Save, Delete };
    struct Request {
        Operation operation;
        unsigned slot;
        std::optional<QuicksaveInfo> expected;
    };
    struct Dialog {
        CatalogSelection title, body;
        std::vector<MessageBox::Choice> choices;
        void show(MessageBox &messages, std::uint32_t now);
    };
    struct RecoverySlot {
        unsigned slot;
        QuicksaveInfo info;
    };
    QuicksaveBar(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                 MessageBox &messages, Placement placement);
    ~QuicksaveBar();
    QuicksaveBar(const QuicksaveBar &) = delete;
    QuicksaveBar &operator=(const QuicksaveBar &) = delete;
    void setSlots(const QuicksaveSlots &slots);
    bool composed() const { return bool(_display); }
    const ContentSet &content() const;
    std::span<const std::shared_ptr<Button>> registrations() const;
    void reload(const ContentSet &content, std::uint32_t now, const std::function<void()> &reloadPage = {});
    void reloadWithSlots(const ContentSet &content, std::uint32_t now, const QuicksaveSlots *slots,
                         const std::function<void()> &reloadPage);
    std::optional<unsigned> takeRequest();
    void select(unsigned slot, const std::optional<QuicksaveInfo> &info, std::uint32_t now);
    std::optional<Request> takeOperation();
    std::optional<Dialog> confirmation(unsigned slot, std::uint32_t date);
    std::optional<RecoverySlot> takeRecoveryRequest();
    void draw();

private:
    struct Display;
    std::optional<Dialog> prompt(unsigned slot, const std::optional<QuicksaveInfo> &info,
                                 std::optional<std::uint32_t> savedDate);
    void replace(const ContentSet &content, const QuicksaveSlots &slots, std::uint32_t now,
                 const std::function<void()> &reloadPage = {});
    SDL_Renderer &_renderer;
    const CatalogLoginData &_shared;
    ButtonManager &_buttons;
    MessageBox &_messages;
    Placement _placement;
    std::shared_ptr<Display> _display;
};
}

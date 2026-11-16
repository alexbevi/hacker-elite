// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/login_retirement.h"

#include <algorithm>
#include <iterator>
#include <utility>

namespace HackerElite {
namespace {
using RetirementMessage = std::pair<CatalogSelection, CatalogSelection>;
}

struct LoginRetirement::State : std::enable_shared_from_this<State> {
    State(const IcuData &runtime, const CatalogSet &selection, std::string language, ButtonManager &controls,
          MessageBox &dialogs, LoginRoster &rows, const ProfileDirectory *directory,
          const ProfileRetirement *files)
        : data(runtime), catalogs(&selection), locale(std::move(language)), buttons(&controls), messages(&dialogs),
          roster(&rows), profiles(directory), storage(files), name(controls.get("userid_name")) {
        const auto text = [&](const char *id) { return catalogs->lookup(locale, std::string("org.hackerelite.base:") + id); };
        failure = {text("ui.action.failed.title"), text("ui.action.failed.body")};
        unavailable = {text("ui.retirement.unavailable.title"), text("ui.retirement.unavailable.body")};
        title = text("login.retire.title");
    }
    IcuData data;
    const CatalogSet *catalogs;
    std::string locale;
    ButtonManager *buttons;
    MessageBox *messages;
    LoginRoster *roster;
    const ProfileDirectory *profiles;
    const ProfileRetirement *storage;
    RetirementMessage failure, unavailable;
    CatalogSelection title;
    std::weak_ptr<Button> name, ownedDialog;
    std::optional<std::string> error;
    std::optional<RetirementResult> result;
    bool cancelled = false, failed = false;

    void closeOwned() {
        if (const auto title = ownedDialog.lock(); title && buttons->contains(title)) messages->close();
        ownedDialog.reset();
    }
    void respond() {
        const auto title = ownedDialog.lock();
        if (!title || !buttons->contains(title)) return;
        closeOwned();
        invoke(true);
    }
    void show(const CatalogSelection &heading, const CatalogSelection &body, bool confirmation = false) {
        const auto weak = weak_from_this();
        const auto now = static_cast<std::uint32_t>(SDL_GetTicks());
        const bool opened = confirmation
            ? messages->showYesNo(heading, body, now, [weak] { if (const auto state = weak.lock()) state->respond(); })
            : messages->showError(heading, body, now);
        if (!opened) throw std::runtime_error("Retirement message box is already visible");
        ownedDialog = buttons->get("msgbox_title");
    }
    void activate(const TextBuffer &valid) {
        const auto &offsets = valid.byteOffsets();
        const auto end = std::upper_bound(offsets.begin(), offsets.end(), 255u);
        const auto prompt = valid.text().substr(0, *std::prev(end));
        bool found = false;
        if (!prompt.empty()) {
            const auto listing = profiles ? profiles->list() : ProfileListing{};
            if (listing.error) throw std::runtime_error("Retirement roster scan failed");
            found = std::any_of(listing.entries.begin(), listing.entries.end(), [&](const auto &entry) { return entry.name == prompt; });
        }
        if (found && (!profiles || !storage)) {
            show(unavailable.first, unavailable.second);
            return;
        }
        const auto body = catalogs->format(locale, found ? "org.hackerelite.base:login.retire.confirm"
                                                       : "org.hackerelite.base:login.retire.impossible", {{"agent", prompt}});
        show(title, body, found);
    }
    void invoke(bool confirmation = false) {
        if (cancelled || failed) return;
        const auto field = name.lock();
        if (!field || !buttons->contains(field)) return;
        try {
            const TextBuffer valid(data, field->caption);
            if (!confirmation) activate(valid);
            else if (!valid.text().empty()) {
                // Yes uses the full current Name, without repeating prompt membership.
                if (storage) result = storage->retire(valid.text());
                else result = RetirementResult{RetirementStage::Validate, std::make_error_code(std::errc::operation_not_permitted), {}, {}, {}};
                roster->refresh(profiles ? profiles->list() : ProfileListing{});
            }
        } catch (const std::exception &diagnostic) {
            failed = true; error = diagnostic.what();
            messages->showError(failure.first, failure.second, static_cast<std::uint32_t>(SDL_GetTicks()));
        }
    }
};

LoginRetirement::LoginRetirement(const IcuData &data, const CatalogSet &catalogs, std::string locale,
                                 ButtonManager &buttons, MessageBox &messages, LoginRoster &roster,
                                 const ProfileDirectory *profiles, const ProfileRetirement *storage) {
    const auto icon = buttons.get("retireagent"), label = buttons.get("retireagent_text");
    if (!icon || !label || !buttons.get("userid_name")) throw std::invalid_argument("Retirement requires registered controls");
    _state = std::make_shared<State>(data, catalogs, std::move(locale), buttons, messages, roster, profiles, storage);
    const std::weak_ptr<State> weak = _state;
    const auto callback = [weak](Button &) { if (const auto state = weak.lock()) state->invoke(); };
    icon->on(PointerAction::Up, callback); label->on(PointerAction::Up, callback);
}
LoginRetirement::~LoginRetirement() { cancel(); }
void LoginRetirement::cancel() { _state->cancelled = true; _state->closeOwned(); }
std::optional<std::string> LoginRetirement::takeError() { return std::exchange(_state->error, {}); }
std::optional<RetirementResult> LoginRetirement::takeResult() { return std::exchange(_state->result, {}); }

} // namespace HackerElite

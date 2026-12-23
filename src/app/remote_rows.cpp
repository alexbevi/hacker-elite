// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/remote_rows.h"
#include "game/game_date_text.h"
#include <algorithm>
#include <charconv>

namespace HackerElite {
RemoteSnapshot::RemoteSnapshot(std::string_view source, RemoteOperation operation, const SessionState &state,
                               const RemoteSnapshot *previous) {
    if (source != "campaign.versions" || operation != RemoteOperation::ReadCampaignVersions ||
        !state.hasCampaignVersionReport())
        throw std::invalid_argument("Snapshot unavailable for this operation");
    if (previous) {
        _versions = previous->_versions;
        return;
    }
    for (const auto &row : state.campaignVersionReport)
        _versions.push_back({row.label, state.campaignProgramVersion(row.program)});
}

ViewList::Model RemoteSnapshot::model(const ViewSource &view) const {
    ViewList::Model model{
        int(_versions.size()), false, false, [](int) { return false; },
        [this, &view](int i, std::string_view field) {
            if (field != "label") throw std::runtime_error("Unknown program text field");
            return formatSessionTextSelection(view.content, view.locale, _versions.at(i - 1).label);
        }};
    model.decimal = [this](int i, std::string_view field) {
        if (field != "version") throw std::runtime_error("Unknown program decimal field");
        return _versions.at(i - 1).value;
    };
    model.layout = ViewList::Layout::Form;
    return model;
}

RemoteRows::RemoteRows(std::string_view collection, RemoteOperation operation, const GameSession &session,
                       const ViewSource &view)
    : _session(session), _view(view) {
    if (collection != "news" || operation != RemoteOperation::ReadNews)
        throw std::invalid_argument("Collection unavailable for this operation");
}

int RemoteRows::count() const {
    const auto &news = _session.state()->news;
    return news ? static_cast<int>(news->size()) : -1;
}

bool RemoteRows::changed() const {
    if (count() != _observedCount) return true;
    const auto &news = _session.state()->news;
    const auto &observed = _rejected ? *_rejected : _visible;
    return std::ranges::any_of(observed, [&](const auto &entry) {
        return news->at(entry.first - 1) != entry.second;
    });
}

void RemoteRows::rejectRefresh(const ViewList &list) {
    _observedCount = count();
    auto &observed = _rejected.emplace();
    for (int index = list.offset() + 1; index <= _observedCount && list.slot(index); ++index)
        observed.emplace(index, _session.state()->news->at(index - 1));
}

CatalogSelection RemoteRows::caption(const SessionNewsText &value) const {
    if (const auto *recipe = std::get_if<SessionText>(&value))
        return formatSessionTextSelection(_view.content, _view.locale, *recipe);
    return {{std::get<std::string>(value), _view.locale, false}, {}, {}};
}

std::optional<CatalogSelection> RemoteRows::cell(const SessionNews &story, std::string_view field) const {
    if (field == "date")
        return formatGameDate(_view.content.catalogs(), _view.locale, GameDate(story.date)).shortText;
    if (field == "headline") return caption(story.headline);
    if (field == "details") {
        if (!story.details) return {};
        return caption(*story.details);
    }
    throw std::runtime_error("Unknown report field");
}

void RemoteRows::compose(ViewList &list, const std::string &state, const std::string &address, std::uint32_t now,
                         std::optional<std::string_view> selection) {
    std::optional<SessionNews> choice;
    if (selection) {
        int index = 0;
        const auto end = selection->data() + selection->size();
        const auto result = std::from_chars(selection->data(), end, index);
        if (result.ec != std::errc{} || result.ptr != end || !_visible.contains(index))
            throw std::runtime_error("Row is not visible");
        choice = _visible.at(index);
    }

    const auto &selected = choice ? choice : _selected;
    const auto &news = _session.state()->news;
    Snapshot displayed;
    const ViewList::Model model{
        count(), bool(selected), bool(choice),
        [&](int index) { return selected && *selected == news->at(index - 1); },
        [&](int index, std::string_view field) {
            if (index == 0) {
                if (!selected) throw std::runtime_error("No selected row");
                return cell(*selected, field);
            }
            auto row = displayed.try_emplace(index, news->at(index - 1)).first;
            return cell(row->second, field);
        }};
    list.compose(state, address, model, now);
    if (choice) _selected = std::move(choice);
    _visible = std::move(displayed);
    _observedCount = model.count;
    _rejected.reset();
}
} // namespace HackerElite

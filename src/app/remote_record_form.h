// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/view_form.h"
#include "game/game_session.h"

namespace HackerElite {
class RemoteRecordForm {
public:
    static bool supports(std::string_view collection);
    using Current = std::function<bool()>;

    RemoteRecordForm(SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons,
                     MessageBox &messages, GameSession &session, std::string_view collection,
                     std::uint32_t *scanClock, const RemoteRecordForm *previous);
    void configure(std::string_view page, ViewForm::Model &form, ViewList::Model &layout);
    void prepare(ViewForm &form, std::string_view page, const ViewForm *previous);
    void update(ViewForm &form, std::uint32_t now, const Current &current);
    void apply(ViewForm &form, const ViewCommand &command, std::uint32_t now, const Current &current);
    bool scanning() const;
    bool available() const;

private:
    enum class Kind { Criminal, Academic, SocialSecurity };
    static Kind kind(std::string_view collection);
    struct Display;
    struct ScanPosition {
        std::size_t ordinal = 0;
        bool scanning = false;
    };
    struct Preview;
    static ScanPosition selectRecord(const ViewForm &form, const RecordBank &bank, ScanPosition cursor,
                                     std::string_view query);
    static std::optional<ViewCommand> request(const ViewForm &form, std::string action,
                                              std::vector<ScriptValue> args = {},
                                              std::vector<ScriptHostFunction> bindings = {});
    const RecordBank &bank() const;
    std::optional<RecordId> selectedRecord() const;
    void selectPresentation(const ViewForm &form);
    std::unique_ptr<ImageTexture> photo(const ViewForm &form, std::int32_t index) const;
    CatalogSelection caption(const ViewForm &form, const std::string &value) const;
    Preview preview(ViewForm &form, const SessionState &state, RecordId id);
    void publish(ViewForm &form, Preview &preview) noexcept;
    void feedback(const ViewForm &form, std::string_view key, std::uint32_t now,
                  const std::function<void()> &publish = {}, std::optional<std::uint32_t> deadline = {});
    void authoriseArrest(ViewForm &form, RecordId record, std::uint32_t now, const Current &current);
    void change(ViewForm &form, RecordId record, CriminalEditAction action,
                std::uint32_t now, const Current &current);

    void commitPerson(ViewForm &form, RecordId record, std::uint32_t now, const Current &current);

    SDL_Renderer &_renderer;
    ViewSource _source;
    ButtonManager &_buttons;
    MessageBox &_messages;
    GameSession &_session;
    PublicServerControls _feedback;
    Kind _kind;
    std::uint32_t *_scanClock;
    std::string _address, _query;
    RecordBank _captured;
    ScanPosition _cursor;
    std::uint32_t _scanTick = 0, _scanDelay = 0;
    std::shared_ptr<Display> _display;
    bool _failed = false;
};
} // namespace HackerElite

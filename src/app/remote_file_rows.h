// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/remote_computer.h"
#include "app/view_list.h"
#include "ui/file_server_rows.h"

namespace HackerElite {
class RemoteFileRows {
public:
    RemoteFileRows(GameSession &session, const ContentSet &siteContent, const SessionAuthentication *pending, const RetainedLanMenuChoice *choice);
    RemoteFileRows(const RemoteFileRows &previous, const FileBank &bank);
    bool canClose() const { return _site != RemoteComputerKind::FileServer; }
    int count() const { return static_cast<int>(_rows.size()); }
    std::string_view address() const { return _address; }
    const FileBank &bank() const { return _bank; }
    const FileBank &read(const SessionState &world) const;
    void compose(ViewList &view, const ViewSource &source, const std::string &page,
                 int offset, std::uint32_t now) const;
    std::optional<FileSelection> selection(const ViewList &view, int slot, bool changed) const;

private:
    const FileInstance &file(int index) const;
    std::int64_t number(int index, std::string_view field) const;

    RemoteComputerKind _site;
    std::string _address, _route, _company;
    FileBank _bank;
    std::vector<FileServerRow> _rows;
};
} // namespace HackerElite

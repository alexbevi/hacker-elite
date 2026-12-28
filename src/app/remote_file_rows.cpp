// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/remote_file_rows.h"

namespace HackerElite {
RemoteFileRows::RemoteFileRows(GameSession &session, const SessionAuthentication *pending,
                               const RetainedLanMenuChoice *choice) {
    const auto permitted = choice ? !pending && session.permitsRetainedLanEntry(*choice, RemoteOperation::ListFiles) :
        pending ? session.permitsRemote(*pending, RemoteOperation::ListFiles) : session.permitsRemote(RemoteOperation::ListFiles);
    if (!permitted) throw std::logic_error("File server requires current remote access");
    const auto &world = *session.state();
    const auto site = connectedRemoteComputerKind(session, world);
    if (!site) throw std::logic_error("Remote computer has no supported file-server screen");
    switch (*site) {
    case RemoteComputerKind::CompanyInternal:
    case RemoteComputerKind::FileServer:
    case RemoteComputerKind::Mainframe:
    case RemoteComputerKind::PlotPersonal:
        _company = world.findComputer(world.route.back())->company;
        break;
    case RemoteComputerKind::TestMachine:
    case RemoteComputerKind::LanMainServer:
        break;
    case RemoteComputerKind::Uplink:
        if (!pending && !choice) break;
        [[fallthrough]];
    default:
        throw std::logic_error("Remote computer has no supported file-server screen");
    }
    _site = *site;
    _route = world.route.back();
    _address = world.computerAddressAt(_route);
    _bank = read(world);
    _rows = fileServerRows(_bank);
}

RemoteFileRows::RemoteFileRows(const RemoteFileRows &previous, const FileBank &bank)
    : _site(previous._site), _address(previous._address), _route(previous._route),
      _company(previous._company), _bank(bank), _rows(fileServerRows(_bank)) {}

const FileBank &RemoteFileRows::read(const SessionState &world) const {
    const auto *host = world.findHost(_address);
    if (!host || !host->files) throw std::logic_error("Remote file bank is unavailable");
    return *host->files;
}

const FileInstance &RemoteFileRows::file(int index) const {
    const auto *entry = _bank.atMemory(_rows.at(index - 1).memoryStart);
    if (!entry) throw std::runtime_error("Expected an occupied file row");
    return *entry;
}

std::int64_t RemoteFileRows::number(int index, std::string_view field) const {
    if (field == "size") return _rows.at(index - 1).size;
    const auto &data = file(index).data;
    if (field == "encrypted") return data.encrypted;
    if (field == "compressed") return data.compressed;
    throw std::runtime_error("Unknown file field");
}

void RemoteFileRows::compose(ViewList &view, const ViewSource &source, const std::string &page,
                             int offset, std::uint32_t now) const {
    ViewList::Model model{
        count(), false, false,
        [&](int index) { return _rows.at(index - 1).file.has_value(); },
        [&](int index, std::string_view field) -> CatalogSelection {
            if (field != "name") throw std::runtime_error("Unknown file label");
            return {{file(index).data.title, source.locale, false}, {}, "hacker-elite"};
        },
        [&](int index, std::string_view field) { return number(index, field); },
        {remoteSiteName(_site), _company, std::int64_t(offset)}};
    model.layout = ViewList::Layout::Sparse;
    model.bindings.push_back(view.feedbackBinding());
    view.compose(page, _route, model, now);
}

std::optional<FileSelection> RemoteFileRows::selection(const ViewList &view, int slot, bool changed) const {
    if (slot < 1 || slot > view.capacity()) throw std::runtime_error("Invalid file slot");
    const auto index = view.offset() + slot - 1;
    if (changed || index >= count()) return {};
    const auto &row = _rows[index];
    const auto bounds = view.slotBounds(slot);
    return FileSelection{row.file, row.memoryStart, FileTargetPosition{bounds.x, bounds.y, bounds.h}, index};
}
} // namespace HackerElite

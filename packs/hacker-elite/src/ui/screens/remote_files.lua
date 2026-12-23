-- SPDX-License-Identifier: GPL-3.0-or-later
local remote, list = (...).remote, (...).remote_list
local key = remote.prefix .. "files."
local prefix = "fileserverscreen_"
local pages = { files = -1, company = 1, mainframe = 3, ["lan-main-server"] = 3 }
local aliases = {
  ["Uplink test data"] = "name.test-data",
  ["Random file"] = "name.random-file",
  ["Sample program"] = "name.sample-program",
}

local function headings(site, name)
  if site == "plot-personal" then
    local personal = "hacker-elite:public-service.plot-personal."
    host.string_arg("owner", name)
    return host.format(personal .. "title"), personal .. "topic.files.title"
  end
  if site == "test" then return key .. "title", key .. "subtitle" end
  local company = site == "company" or site == "mainframe" or site == "lan-main-server"
  return remote.title(site, name), company and remote.prefix .. "company.files.subtitle" or key .. "subtitle"
end

local function header(id, label, x, width)
  host.text(prefix .. id, key .. "header." .. label, "column-header", x, 120, width, 15, "header", "")
end

local function layout(site, name, address)
  local title, subtitle = headings(site, name)
  host.text(prefix .. "maintitle", title, "title", 80, 60, 350, 25, "", "")
  host.text(prefix .. "subtitle", subtitle, "subtitle", 80, 80, 350, 20, "", "")
  header("filenametitle", "filename", 15, 144)
  header("sizetitle", "size", 162, 96)
  header("encryption", "encryption", 261, 76)
  header("compression", "compression", 340, 75)
  list.close(prefix .. "click " .. (pages[site] or 2) .. " " .. address, key .. "close.tooltip")
  host.list(prefix .. "file ", 15, 140, 400, 15, 14, list.capacity, "pick")
  host.row_tip(key .. "row.tooltip")
  host.fixed_window(list.capacity)
  host.scrollbar(prefix .. "scroll", 420, 140, 225, "scroll", "", "", "")
  host.feedback("denied", key .. "denied.title", key .. "denied.body")
end

local function filename(index, site)
  local name = host.cell(index, "name")
  local alias = site == "test" and aliases[host.caption(name)]
  return alias and key .. alias or name
end

local function level(value)
  if value == 0 then return "" end
  host.integer_arg("level", value)
  return host.format(key .. "level")
end

local function row(slot, index, site)
  local occupied = host.selected(index)
  if occupied then
    list.band(slot, index - 1)
  else
    host.band(slot, false, -1, -1, 0xffffff)
  end
  host.column_line(occupied and filename(index, site) or key .. "free-space", 0, 144)
  host.integer_arg("size", host.number(index, "size"))
  host.column_line(host.format(key .. "size"), 150, 96)
  host.column_line(occupied and level(host.number(index, "encrypted")) or "", 250, 76)
  host.column_line(occupied and level(host.number(index, "compressed")) or "", 330, 70)
end

local function open()
  return "files"
end

local function handle(state, action, can_close, index, count, current)
  return list.handle(state, action, can_close, index, count, current, current)
end

local function compose(state, address, initial, count, selected, changed, site, name, requested)
  if initial then layout(site, name, address) end
  local offset = math.max(0, math.min(requested, count - list.capacity))
  host.range(count, offset)
  if count >= list.capacity then host.show_scrollbar() end
  for slot = 1, math.min(list.capacity, count - offset) do
    row(slot, offset + slot, site)
  end
  return "list"
end

return { open = open, handle = handle, compose = compose }

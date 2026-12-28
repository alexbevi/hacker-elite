-- SPDX-License-Identifier: GPL-3.0-or-later
local logs = (...).log_description
local key = "hacker-elite:remote.logs."
local list = (...).remote_list
local capacity = list.capacity
local titles = {
  ["lan-log"] = "hacker-elite:remote.lan-log-server.title",
  ["lan-main"] = "hacker-elite:remote.lan-main-server.logs.title",
  uplink = "hacker-elite:remote.internal.title",
}
local subtitles = {
  statement = key .. "statement.subtitle",
  internic = "hacker-elite:public-service.internic.logs.subtitle",
}

local function layout(site, name)
  local title = titles[site]
  if not title then
    host.string_arg("name", name)
    title = host.format(key .. "title")
  end
  host.text("logscreen_maintitle", title, "title", 80, 60, 350, 25, "", "")
  host.text("logscreen_subtitle", subtitles[site] or key .. "subtitle", "subtitle", 80, 80, 350, 20, "", "")
  host.text("logscreen_datetitle", key .. "header.date", "clipped-button", 15, 120, 96, 15, "header", "")
  host.text("logscreen_actiontitle", key .. "header.action", "clipped-button", 115, 120, 300, 15, "header", "")
  list.close("logscreen_close", key .. "close.tooltip")
  host.list("logscreen_log ", 15, 140, 400, 15, 14, capacity, "pick")
  host.row_tip(key .. "row.tooltip")
  host.scrollbar("logscreen_scroll", 420, 140, 225, "scroll", key .. "scroll.up", key .. "scroll.track", key .. "scroll.down")
  host.feedback("denied", key .. "denied.title", key .. "denied.body")
  host.feedback("unsupported", key .. "denied.title", key .. "unsupported.body")
end

local function window(count, last, previous, base, offset, scroll)
  local maximum = math.max(0, count - capacity)
  if scroll >= 0 then
    offset = math.min(scroll, maximum)
    return last - offset, offset
  end
  if count == previous then return base, offset end
  if previous < capacity or count < capacity then return last, 0 end
  if offset > maximum then return last - maximum, maximum end
  -- Appending moves the tail without moving the entry under the pointer.
  return math.min(base, last), offset
end

local function row(slot, index, physical)
  list.band(slot, physical)
  if not host.selected(index) then return end
  local date = host.date(host.number(index, "date"), "hacker-elite:calendar.short")
  host.line(date, 0, 0, 96, 14, 255)
  host.line(logs.describe(index), 90, 0, 310, 14, 255)
end

local function open()
  return "logs"
end

local function handle(state, action, can_close, index, count, current, site)
  local parent = site == "statement" and "bank.customer-menu" or "logs.parent"
  return list.handle(state, action, can_close, index, count, current, true, parent)
end

local function compose(state, address, initial, count, selected, changed, site, name, last, previous, base, offset, scroll)
  if initial then layout(site, name) end
  base, offset = window(count, last, previous, base, offset, scroll)
  host.anchor(base)
  host.range(count, offset)
  if count >= capacity then host.show_scrollbar() end
  for slot = 1, math.min(capacity, count - offset) do
    row(slot, offset + slot, base - slot + 1)
  end
  return "list"
end

return { open = open, handle = handle, compose = compose }

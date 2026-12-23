-- SPDX-License-Identifier: GPL-3.0-or-later
local logs = (...).log_description
local key = "hacker-elite:remote.logs."
local capacity = 15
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
  host.image("logscreen_close", "close.tif", "close_h.tif", "close_c.tif", 421, 121, 13, 13, 100, "close", key .. "close.tooltip")
  host.blend_image()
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
  local left, right = 0x081400, 0x081450
  if physical % 2 == 1 then left, right = right, left end
  host.band(slot, false, left, right, 0xffffff)
  if not host.selected(index) then return end
  local date = host.date(host.number(index, "date"), "hacker-elite:calendar.short")
  host.line(date, 0, 0, 96, 14, 255)
  host.line(logs.describe(index), 90, 0, 310, 14, 255)
end

local function open()
  return "logs"
end

local function handle(state, action, can_close, index, count, current)
  if can_close and (action == "close" or (action == "escape" and current)) then
    host.command("close", "")
  elseif action == "scroll" and index >= 0 and index <= count - capacity then
    host.command("scroll", "")
  elseif action == "pick" and index >= 1 and index <= capacity then
    host.command("target", "")
  else
    return ""
  end
  return state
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

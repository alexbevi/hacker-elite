-- SPDX-License-Identifier: GPL-3.0-or-later
local remote = "hacker-elite:remote."
local security = remote .. "security."
local analysis = "hacker-elite:desktop.connection-analysis."
local devices = {"proxy", "firewall", "encrypter", "monitor"}
local rows_per_column = 22

local function title(site, name)
  if site == "company" then
    host.string_arg("company", name)
    return host.format(remote .. "company.title")
  end
  if site == "criminal" then
    host.string_arg("computer", name)
    return host.format(remote .. "criminal.title")
  end
  return remote .. "internal.title"
end

local function status(index)
  if host.number(index, "bypassed") == 1 then return security .. "bypassed" end
  if host.number(index, "enabled") == 1 then return security .. "enabled" end
  return security .. "disabled"
end

local function device(index, compact, editable)
  local row = index - 1
  local suffix = " " .. row
  local x = 80 + row // rows_per_column * 210
  local y = 124 + row % rows_per_column * 25
  local name_width = compact and 80 or 144
  local level_width = compact and 61 or 90
  local status_width = compact and 66 or 110

  local kind = devices[host.number(index, "type")] or "unknown"
  host.text("securityscreen_systemtitle" .. suffix, analysis .. kind, "clipped-text", x, y, name_width, 25, "", "")
  x = x + name_width
  host.integer_arg("level", host.number(index, "level"))
  host.text("securityscreen_systemlevel" .. suffix, host.format(security .. "level"), "clipped-text",
            x, y, level_width, 25, "", "")
  x = x + level_width
  local id = "securityscreen_systemstatus" .. suffix
  if editable then
    host.button_field(id, x, y, status_width, 25, tostring(index), security .. "toggle.tooltip")
  else
    host.text(id, status(index), "clipped-text", x, y, status_width, 25, "", "")
  end
end

local function layout(site, name, count, editable)
  host.text("securityscreen_maintitle", title(site, name), "title", 80, 60, 400, 25, "", "")
  host.text("securityscreen_subtitle", security .. "subtitle", "subtitle", 80, 80, 400, 20, "", "")
  if count == 0 then
    host.text("securityscreen_none", security .. "none", "clipped-text", 80, 125, 400, 20, "", "")
  end
  for i = 1, count do device(i, count > rows_per_column, editable) end

  local y = math.max(259, 136 + math.min(count, rows_per_column) * 25)
  host.text("securityscreen_close", security .. "close", "button", 330, y, 112, 20, "close", "")
end

local function open()
  return "security"
end

local function handle(state, action, running)
  if action == "close" or action == "escape" then
    host.command("close", "")
  else
    local index = tonumber(action)
    if not index or index < 1 or math.type(index) ~= "integer" then return "" end
    if running then host.command("toggle", tostring(index)) end
  end
  return state
end

local function compose(state, address, initial, count, selected, changed, site, name, editable, outcome)
  if initial then layout(site, name, count, editable) end
  if outcome == "denied" then
    host.alert(security .. "toggle.title", security .. "toggle.denied")
  elseif editable then
    for i = 1, count do
      host.caption("securityscreen_systemstatus " .. (i - 1), status(i), "", 0)
    end
  end
  return "form"
end

return { open = open, handle = handle, compose = compose }

-- SPDX-License-Identifier: GPL-3.0-or-later
local inventory = (...).installed_software
local key = "hacker-elite:desktop.software."
local categories = {
  { 1, "files" }, { 2, "drivers" }, { 3, "security" }, { 4, "crackers" },
  { 5, "bypassers" }, { 6, "lan" }, { 10, "other" },
}
local labels = {
  File_Copier = "file_copier", File_Deleter = "file_deleter", Tutorial = "tutorial",
  Proxy_Bypass = "proxy_bypass", Firewall_Bypass = "firewall_bypass", Monitor_Bypass = "monitor_bypass",
  Proxy_Disable = "proxy_disable", Firewall_Disable = "firewall_disable",
  LAN_Scan = "lan_scan", LAN_Probe = "lan_probe", LAN_Spoof = "lan_spoof", LAN_Force = "lan_force",
}
local category_ids = {}
for i = 1, #categories do
  local category = categories[i]
  category.id = "hud_swmenu " .. category[1]
  category_ids[category.id] = category[1]
end

local function open()
  return "menu"
end

local function compose(state, count)
  local available = inventory.available(count)
  if host.restore_path then host.restore_path(true) end
  host.menu(1)
  for i = 1, #categories do
    local category = categories[i]
    local number, label = category[1], key .. "category." .. category[2]
    local present = available[number] == true
    local step = #categories - i
    host.row(category.id, label, label .. ".tooltip", 3, 678, 100, 15, 678 - step * 17, step * 83,
             present and "browse" or "empty", "", present and number ~= 1, 255)
  end
  host.play("softwaremenu.wav", 100)
  return state
end

local function entries(count, level, prefix, width, hover, rows, x, y)
  host.menu(level)
  local step = 500 // math.max(1, #rows)
  local candidates = inventory.launch_candidates(count, rows)
  for i = 1, #rows do
    local index, offset = rows[i], i - 1
    local label = labels[host.title(index)]
    host.item_with_launch(index, candidates[i], label and key .. "program." .. label or "", key .. "version", 5, 30)
    host.row(prefix .. offset, "", key .. "run.tooltip", x, y, width, 15, y - offset * 17, step * offset,
             hover, "launch", true, 217)
  end
  host.play("softwaremenu.wav", 100)
end

local function browse(count, id, present, x, y)
  if not present then
    if host.size(2) > 0 then host.retain(1, "", false, 0, "") end
    host.menu(2)
  elseif host.selected(1) ~= id or host.size(2) == 0 then
    host.retain(1, id, true, 0, "")
    entries(count, 2, "hud_software ", 140, "watch", inventory.latest(count, category_ids[id]), x, y)
  else
    host.retain(2, "", false, 0, "")
  end
end

local function handle(state, count, action, id, x, y, width, title, version, current)
  if action == "outside" then return "close" end
  if action == "launch" then
    if host.row_installed() then
      if title == "Revelation" then host.play("revelation.wav", 25) end
      host.play("runsoftware.wav", 100)
      host.request_launch()
    end
    return "close"
  end
  if action == "browse" or action == "empty" then
    browse(count, id, action == "browse", x + width + 2, y)
  elseif action == "watch" and host.selected(2) ~= id then
    host.menu(3)
    host.retain(2, id, false, 1001, "versions")
  elseif action == "versions" and current then
    local copies = inventory.copies(count, title)
    if #copies > 1 then entries(count, 3, "hud_version ", 120, "", copies, x + width + 2, y) end
  end
  return state
end

local function launch_feedback(outcome)
  if outcome == "unavailable" then
    host.notice(key .. "unavailable.title", key .. "unavailable.body")
  end
  return nil
end

return { open = open, compose = compose, handle = handle, launch_feedback = launch_feedback }

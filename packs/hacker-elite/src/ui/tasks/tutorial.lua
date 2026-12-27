-- SPDX-License-Identifier: GPL-3.0-or-later

local namespace = "hacker-elite:tutorial."
local ui = namespace .. "ui."

local hint_controls = {
  hardware = "hud_hardware",
  memory = "hud_memory",
  status = "hud_status",
  finance = "hud_finance",
  compose = "hud_sendmail",
  software = "hud_software",
  date = "hud_date",
  location = "hud_location",
  pause = "hud_speed 0",
  ["normal-speed"] = "hud_speed 1",
  ["fast-speed"] = "hud_speed 2",
  ["fastest-speed"] = "hud_speed 3",
  ["first-task-priority"] = "svb_priority_mask 0",
  ["open-map"] = "worldmap_smallmap",
  ["close-map"] = "worldmap_close",
  ["first-mail"] = "hud_message 0",
  ["first-mission"] = "hud_mission 0",
  ["close-mission"] = "mission_close",
  disconnect = "worldmap_connect",
  ["third-task-increase"] = "svb_increase 2",
  ["mission-reply"] = "mission_reply",
  ["attach-file"] = "sendmail_file",
  ["send-mail"] = "sendmail_send",
}

local chapters = {
  {role = "desktop", key = "menu.one"},
  {role = "hack", key = "menu.two"},
  {role = "future", key = "menu.three", description_width = 150},
}

local durations = {
  ["desktop.memory.open"] = 1000,
  ["desktop.status.open"] = 1000,
  ["desktop.finance.open"] = 1000,
  ["desktop.finance.balance"] = 2000,
  ["desktop.location"] = 2000,
  ["desktop.map.open"] = 2000,
  ["desktop.mail.open"] = 2000,
  ["desktop.mail.open-generic"] = 2000,
  ["hack.connection.disconnect"] = 1000,
  ["hack.connection.opening"] = 2000,
  ["hack.software.open-menu"] = 1000,
  ["hack.route.disconnect"] = 1000,
  ["hack.route.map"] = 1000,
  ["hack.connection.bypass"] = 1000,
  ["hack.password.start"] = 1000,
  ["hack.files.copier-start"] = 1500,
  ["hack.files.target"] = 1500,
  ["hack.files.pickup"] = 1000,
  ["hack.files.store"] = 1500,
  ["hack.connection.leave"] = 1500,
  ["hack.mission.reply"] = 1000,
  ["hack.mission.send"] = 1000,
  ["hack.mission.complete"] = 1500,
  ["future.internal.login"] = 1000,
  ["future.missions.close"] = 1000,
  ["future.help.open"] = 1000,
  ["future.help.close"] = 1000,
  ["future.gateway.open"] = 1000,
}

local function compose(_, instance)
  local x, y = 200, 400
  local function control(role, id, dx, dy, w, h, label, action, tip)
    host.control(role, "tutorial_" .. id .. " " .. instance,
      x + dx, y + dy, w, h, ui .. label, action or "", tip and ui .. tip or "")
  end

  control("title", "title", 0, 0, 235, 13, "title", "focus", "title.tooltip")
  control("skip", "skip", 235, 0, 40, 13, "skip", "skip", "skip.tooltip")
  control("close", "close", 275, 0, 13, 13, "close", "close", "close.tooltip")
  control("body", "text", 0, 13, 288, 50, "starting")
  control("next", "next", 247, 47, 40, 15, "next", "next", "next.tooltip")
  host.follow_adjustment("body", 0, -1)
  host.follow_adjustment("next", -1, -1)
  for index, chapter in ipairs(chapters) do
    local id = "part" .. index
    local dy = 15 + (index - 1) * 16
    local tip = chapter.key .. ".tooltip"
    control(chapter.role, id .. "button " .. index, 10, dy, 80, 14, chapter.key, chapter.role, tip)
    local description = chapter.role .. "-description"
    control(description, id .. " " .. index, 90, dy, chapter.description_width or 190, 14,
      chapter.key .. ".description", chapter.role, tip)
    host.follow_adjustment(chapter.role, -1, -1)
    host.follow_adjustment(description, -1, -1)
  end

  host.panel(200, 0x081400, 0x08147c, 0x518ad7)
  host.close_images("close.tif", "close_h.tif", "close_c.tif", 85)
  host.hint("tutorial-body", "body", "")
  host.hint("welcome-continue", "route", "messagescreen_click 1")
  for hint, id in pairs(hint_controls) do
    host.hint(hint, "control", id)
  end
  return "window"
end

local function handle(_, lesson)
  local duration
  if lesson:sub(1, #namespace) == namespace then
    duration = durations[lesson:sub(#namespace + 1)]
  end
  host.reveal(duration or 3000)
  return "lesson"
end

return {
  open = function() return "tutorial-window" end,
  compose = compose,
  handle = handle,
}

-- SPDX-License-Identifier: GPL-3.0-or-later
local key = "hacker-elite:map.location."
local action = "location"
local localhost_id = "worldmap 127.0.0.1"

local function configure()
  host.hover(key .. "ip", "address", key .. "owner", "owner",
    0x081400, 0x08147c, 0x518ad7, 0xffffff, -15, 20)
  host.account_poll(5000)
end

local function color(index, display)
  if host.mail_link(index) or host.mission_link(index) then return 0x00ff00 end
  if display == 2 then return 0xff7f00 end
  return 0xffffff
end

local function outline(level)
  if level == 1 then return "solid" end
  if level > 1 then return "dashed" end
  return ""
end

local function present(first, last, temporary_count)
  for i = first, last do
    local display = host.display(i)
    if host.localhost(i) then
      host.marker_control(i, false, color(i, display), "", key .. "localhost", key .. "localhost-tooltip",
        "", "", localhost_id)
    else
      local visible = host.saved(i) and display > 0
      if visible or host.routed(i) then
        local id
        if visible then
          id = "worldmap " .. host.address(i)
        else
          id = "worldmaptempcon " .. temporary_count
          temporary_count = temporary_count + 1
        end
        host.marker_control(i, not visible, color(i, display), outline(host.access(i)), "", key .. "tooltip",
          "address", action, id)
      end
    end
  end
  return "form"
end

return { action = action, localhost_id = localhost_id, configure = configure, present = present }

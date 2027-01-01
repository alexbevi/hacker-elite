-- SPDX-License-Identifier: GPL-3.0-or-later
local function move(time, id, x)
  host.update(time, true)
  assert(host.at(id, x, 727), id)
end

local function arrival()
  assert(host.at("hud_message 0", 222, 727) and host.at("hud_mission 1", 222, 727))
  host.click("hud_message 0", 100)
  assert(host.opened("mission", 1, 2), "Newest overlapping control should win")
  host.rebase(200)
  move(700, "hud_message 0", 608)
  assert(host.at("hud_mission 0", 578, 727))
  move(1199, "hud_message 0", 993)
  move(1200, "hud_message 0", 994)
  assert(host.at("hud_message 1", 964, 727) and host.at("hud_mission 0", 934, 727))
  return nil
end

local function reflow()
  host.publish(1300, 1, 2)
  assert(not host.exists("hud_message 1") and host.at("hud_message 0", 994, 727))
  move(1450, "hud_mission 0", 949)
  host.publish(1500, 2, 2)
  assert(host.at("hud_mission 0", 954, 727), "In-flight movement was retargeted")
  move(1600, "hud_mission 0", 964)
  move(1750, "hud_mission 0", 949)
  move(1900, "hud_mission 0", 934)
  host.update(2500, true)
  return nil
end

local function replacement()
  host.update(100, false)
  assert(host.at("mission-0", 60, 708) and host.at("message-0", 72, 708))
  host.update(200, true)
  assert(host.at("mission-0", 80, 708) and host.at("message-0", 105, 708))
  assert(host.hover("mission-0", 201) == "Open selected notice")
  assert(string.sub(host.hover("message-0", 201), 1, 7) == "Inbox: ")
  host.click("message-0", 201)
  assert(not host.pending(), "Suppressed mail action fell back")
  host.click("mission-0", 202)
  assert(host.opened("mission", 0, 1))
  host.publish(900, 1, 0)
  assert(host.at("message-0", 105, 708) and not host.exists("mission-0"))
  host.update(1000, true)
  assert(host.at("message-0", 80, 708))
  return nil
end

return { arrival = arrival, reflow = reflow, replacement = replacement }

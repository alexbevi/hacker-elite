-- SPDX-License-Identifier: GPL-3.0-or-later
local prefix = "hacker-elite:public-service.lan-router.radio."
local steps = {down_coarse = -10, down_fine = -1, up_fine = 1, up_coarse = 10}
local delays = {700, 200, 100, 100, 100, 100, 100, 500, 200, 250, 250, 250, 250}

local function advance(waits)
  local delay = delays[waits + 1]
  if delay then
    host.command("after", tostring(delay))
  else
    host.command("reply", "")
  end
end

local function layout()
  host.shape("lan_radio_panel", "panel", 54, 211, 395, 157, "", "")
  host.field("lan_radio_frequency", 68, 225, 300, 26, "clipped-body")
  host.field("lan_radio_status", 68, 329, 362, 30, "clipped-body")
  local function button(name, x, y, width)
    host.text("lan_radio_" .. name, prefix .. name, "button", x, y, width, 25, name, "")
  end
  for i, name in ipairs({"down_coarse", "down_fine", "up_fine", "up_coarse"}) do
    button(name, 68 + (i - 1) * 92, 257, 80)
  end
  button("test", 68, 295, 180)
end

local function compose(state, address, initial, count, selected, changed, frequency, status)
  if initial then layout() end
  host.integer_arg("ghz", frequency // 10)
  host.integer_arg("tenth", frequency % 10)
  host.caption("lan_radio_frequency", host.format(prefix .. "frequency"), "", 0)
  host.caption("lan_radio_status", prefix .. status, "", 0)
  return "form"
end

local function handle(state, action, running, frequency, waits)
  local step = steps[action]
  if step then
    host.command("tune", tostring(math.max(1400, math.min(1809, frequency + step))))
  elseif action == "timer" or action == "test" or (action == "return" and running) then
    advance(waits)
  else
    return ""
  end
  return state
end

return {open = function() return "radio" end, compose = compose, handle = handle}

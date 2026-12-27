-- SPDX-License-Identifier: GPL-3.0-or-later

local key = "hacker-elite:gateway.devices.ui.destroy."

local function open()
  return "checking"
end

local function compose()
  host.control("title", 66, 20, 116, 15, "confirmation-view:title", "")
  host.control("confirm", 42, 20, 24, 15, key .. "yes", key .. "yes.tooltip")
  host.control("cancel", 182, 20, 24, 15, key .. "no", key .. "no.tooltip")
  host.reveal("review", "confirmation-view:armed", 90)
  host.reveal("absent", "confirmation-view:missing", 80)
  return "window"
end

local function handle(state, event)
  if event == "cancel" then
    host.command("close", "")
  elseif event == "device-unavailable" then
    host.reveal_title("absent")
    return "notice"
  elseif event == "confirm" then
    if state == "checking" then
      host.reveal_title("review")
      return "reviewing"
    elseif state == "reviewing" then
      host.command("replace", "")
    end
  end
  return state
end

return {open = open, compose = compose, handle = handle}

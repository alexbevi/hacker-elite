-- SPDX-License-Identifier: GPL-3.0-or-later

local key = "hacker-elite:gateway.devices.ui.destroy."

local function open()
  return "ready"
end

local function compose()
  host.control("title", 40, 20, 107, 15, key .. "title", "")
  host.control("confirm", 20, 20, 20, 15, key .. "yes", key .. "yes.tooltip")
  host.control("cancel", 147, 20, 20, 15, key .. "no", key .. "no.tooltip")
  host.reveal("armed", key .. "confirm", 50)
  host.reveal("missing", key .. "missing", 50)
  return "window"
end

local function handle(state, event)
  if event == "cancel" then
    host.command("close", "")
  elseif event == "device-unavailable" then
    host.reveal_title("missing")
    return "missing"
  elseif event == "confirm" then
    if state == "ready" then
      host.reveal_title("armed")
      return "armed"
    elseif state == "armed" then
      host.command("replace", "")
    elseif state == "missing" then
      host.command("close", "")
    end
  end
  return state
end

return {open = open, compose = compose, handle = handle}

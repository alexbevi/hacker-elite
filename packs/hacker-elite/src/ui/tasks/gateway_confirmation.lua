-- SPDX-License-Identifier: GPL-3.0-or-later

local key = "hacker-elite:gateway.devices.ui.destroy."

local function open()
  return "ready"
end

local function compose(_, instance)
  local title = "gatenuke_title " .. instance
  host.text(title, key .. "title", "button", 40, 20, 107, 15, "hover", "")
  host.text("gatenuke_yes " .. instance, key .. "yes", "button", 20, 20, 20, 15, "confirm", key .. "yes.tooltip")
  host.text("gatenuke_no " .. instance, key .. "no", "button", 147, 20, 20, 15, "cancel", key .. "no.tooltip")
  host.caption_reveal("armed", title, key .. "confirm", 50)
  host.caption_reveal("missing", title, key .. "missing", 50)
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

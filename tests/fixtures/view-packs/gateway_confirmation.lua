-- SPDX-License-Identifier: GPL-3.0-or-later

local key = "hacker-elite:gateway.devices.ui.destroy."

local function open()
  return "checking"
end

local function compose(_, instance)
  local title = "gatenuke_title " .. instance
  host.text(title, "confirmation-view:title", "button", 66, 20, 116, 15, "hover", "")
  host.text("gatenuke_yes " .. instance, key .. "yes", "button", 42, 20, 24, 15, "accept-gateway", key .. "yes.tooltip")
  host.text("gatenuke_no " .. instance, key .. "no", "button", 182, 20, 24, 15, "dismiss-gateway", key .. "no.tooltip")
  host.caption_reveal("review", title, "confirmation-view:armed", 90)
  host.caption_reveal("absent", title, "confirmation-view:missing", 80)
  return "window"
end

local function handle(state, event)
  if event == "dismiss-gateway" then
    host.command("close", "")
  elseif event == "device-unavailable" then
    host.reveal_title("absent")
    return "notice"
  elseif event == "accept-gateway" then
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

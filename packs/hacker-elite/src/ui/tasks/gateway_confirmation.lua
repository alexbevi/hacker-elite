-- SPDX-License-Identifier: GPL-3.0-or-later

local key = "hacker-elite:gateway.devices.ui.destroy."

local function open()
  return "confirmation"
end

local function compose()
  host.control("title", 40, 20, 107, 15, key .. "title", "")
  host.control("confirm", 20, 20, 20, 15, key .. "yes", key .. "yes.tooltip")
  host.control("cancel", 147, 20, 20, 15, key .. "no", key .. "no.tooltip")
  host.reveal("armed", key .. "confirm", 50)
  host.reveal("missing", key .. "missing", 50)
  return "window"
end

local function handle(state)
  return state
end

return {open = open, compose = compose, handle = handle}

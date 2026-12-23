-- SPDX-License-Identifier: GPL-3.0-or-later
local ui = "hacker-elite:remote.internal.versions."

local function version(index)
  if not host.decimal_arg("version", index, "version") then return ui .. "unknown" end
  return host.format(ui .. "value")
end

local function row(index, y)
  local id = "campaign-versions-row-" .. tostring(index - 1)
  host.text(id .. "-label", host.cell(index, "label"), "subtitle", 90, y, 155, 25, "", "")
  host.text(id, version(index), "subtitle", 260, y, 175, 25, "", "")
end

local function open()
  return "versions"
end

local function handle(state, action)
  if action ~= "close" and action ~= "escape" then return "" end
  host.command("close", "")
  return state
end

local function compose(state, address, initial, count)
  host.use_measured()
  host.text("campaign-versions-title", "hacker-elite:remote.internal.title", "title", 80, 60, 350, 25, "", "")
  host.text("campaign-versions-subtitle", ui .. "subtitle", "subtitle", 80, 93, 350, 20, "", "")

  local spacing = count > 2 and 26 or 56
  for index = 1, count do
    row(index, 145 + (index - 1) * spacing)
  end

  host.text("campaign-versions-message", ui .. "body", "body", 80, 251, 340, 95, "", "")
  host.reveal(2000)
  host.text("campaign-versions-close", ui .. "close", "button", 352, 374, 80, 20, "close", "")
  return "form"
end

return { open = open, handle = handle, compose = compose }

-- SPDX-License-Identifier: GPL-3.0-or-later
local remote = (...).remote
local form = remote.prefix .. "password."
local public = "hacker-elite:public-service."

local function heading(site, name)
  if site == "plot-personal" then
    host.string_arg("owner", name)
    return host.format(public .. site .. ".title"), form .. "subtitle"
  end
  if string.sub(site, 1, 4) == "lan-" then
    return remote.title(site, name), remote.prefix .. "lan-main-server.password.subtitle"
  end
  if site == "bank" then return remote.title(site, name), form .. "subtitle" end
  local subtitle = site == "protovision" and public .. site .. ".password.subtitle" or form .. "subtitle"
  return public .. site .. ".title", subtitle
end

local function panel(measured)
  if measured then
    host.fill("passwordscreen_panel", "PasswordBoxBackground", 150, 185, 300, 110, "", "")
    host.region("passwordscreen_message", 168, 185, 220, 110, "", "")
    host.text("passwordscreen_panel_heading", form .. "panel.heading", "subtitle", 160, 205, 280, 25, "", "")
  else
    local image = "passwordscreen.tif"
    host.image("passwordscreen_message", image, image, image, 168, 185, 220, 110, 100, "", "")
  end
  local field = "passwordscreen_password"
  host.region(field, 206, 251, 145, 14, "target", form .. "field.tooltip")
  host.input(field, 50)
end

local function shortcut()
  host.text("passwordscreen_codestitle", form .. "known.label", "clipped-text", 200, 310, 250, 15, "", "")
  host.text_arg("code", host.cell(1, "value"))
  host.text("passwordscreen_codes", host.format(form .. "known.value"), "clipped-text",
            200, 330, 250, 15, "prefill", form .. "known.tooltip")
end

local function open()
  return "password"
end

local function handle(state, action, running)
  if not running then return "" end
  if action == "poll" then
    host.command("submit", "")
  elseif action == "target" or action == "prefill" then
    host.command(action, "")
  else
    return ""
  end
  return state
end

local function compose(state, address, initial, count, selected, changed, site, name)
  if site == "plot-personal" or site == "introversion" or site == "protovision" then
    host.use_measured()
  end
  local measured = host.localized(form .. "panel.heading")
  local title, subtitle = heading(site, name)
  host.text("passwordscreen_maintitle", title, "title", 150, 120, 350, 25, "", "")
  host.text("passwordscreen_subtitle", subtitle, "subtitle", 150, 140, 350, 20, "", "")
  panel(measured)
  host.password_submission()
  if count > 0 then shortcut() end
  return "form"
end

return { open = open, handle = handle, compose = compose }

-- SPDX-License-Identifier: GPL-3.0-or-later
local remote = "hacker-elite:remote."
local form = remote .. "internal.userid."
local bank = "hacker-elite:public-service.bank."
local pace = 50
local shortcut = "useridscreen_code "

local function headings(site, name)
  local prefix = remote .. site .. "."
  local subtitle = prefix .. "userid.subtitle"
  if site == "bank" then
    host.string_arg("company", name)
    return host.format(bank .. "title"), bank .. "userid.subtitle"
  end
  if site == "company" or site == "mainframe" or site == "files" then
    if site == "files" then subtitle = prefix .. "subtitle" end
    host.string_arg("company", name)
    return host.format(remote .. "company.title"), subtitle
  end
  if site == "academic" or site == "criminal" then
    host.string_arg("computer", name)
    return host.format(prefix .. "title"), subtitle
  end
  if site == "test" then return remote .. "internal.title", subtitle end
  return prefix .. "title", subtitle
end

local function measured_panel()
  for _, key in ipairs({"panel.heading", "name.label", "code.label", "proceed"}) do
    if host.localized(form .. key) then return true end
  end
  return false
end

local function panel(measured)
  if measured then
    host.fill("userid_panel", "PasswordBoxBackground", 130, 155, 340, 120, "", "")
    host.region("useridscreen_image", 168, 155, 220, 120, "target", "")
    host.text("useridscreen_panel_heading", form .. "panel.heading", "subtitle", 140, 165, 320, 25, "", "")
    host.text("useridscreen_name_label", form .. "name.label", "local-text", 130, 210, 90, 15, "", "")
    host.text("useridscreen_code_label", form .. "code.label", "local-text", 130, 236, 90, 15, "", "")
  else
    host.image("useridscreen_image", "userid.tif", "userid.tif", "userid.tif", 168, 155, 220, 120, 100, "target", "")
  end
  host.region("useridscreen_name", 227, 210, 148, 15, "target", form .. "name.tooltip")
  host.region("useridscreen_code", 227, 236, 148, 15, "target", form .. "code.tooltip")
end

local function proceed(measured)
  local label = form .. "proceed"
  local tip = label .. ".tooltip"
  if measured then
    host.text("useridscreen_proceed", label, "button", 308, 280, 80, 15, "submit", tip)
  else
    host.image("useridscreen_proceed", "proceed.tif", "proceed_h.tif", "proceed_c.tif",
               308, 280, 80, 15, 100, "submit", tip)
    host.image_label(label)
  end
end

local function shortcuts(count)
  if count == 0 then return end
  host.text("useridscreen_codestitle", form .. "known-codes", "clipped-text", 200, 310, 250, 15, "", "")
  for i = 1, count do
    local id = shortcut .. (i - 1)
    host.shortcut(id, i, "admin", pace)
    host.text_arg("code", host.cell(i, "value"))
    host.text(id, host.format(form .. "known-code"), "clipped-text",
              200, 330 + (i - 1) * 15, 250, 15, id, form .. "known-code.tooltip")
  end
end

local function open()
  return "login"
end

local function handle(state, action)
  if action == "submit" or action == "target" then
    host.command(action, "")
  elseif string.sub(action, 1, #shortcut) == shortcut then
    host.command("prefill", action)
  else
    return ""
  end
  return state
end

local function compose(state, address, initial, count, selected, changed, site, name, denied)
  if initial then
    local measured = measured_panel()
    local title, subtitle = headings(site, name)
    host.text("useridscreen_maintitle", title, "title", 130, 90, 320, 25, "", "")
    host.text("useridscreen_subtitle", subtitle, "subtitle", 130, 110, 320, 20, "", "")
    panel(measured)
    host.field("useridscreen_message", 168, 280, 120, 15, "line")
    proceed(measured)
    host.inputs("useridscreen_name", "useridscreen_code", "useridscreen_proceed", pace)
    shortcuts(count)
  end

  local message = form .. "invalid"
  local length = host.measure_caption("useridscreen_message", message)
  if denied then host.caption("useridscreen_message", message, "", length * pace) end
  return "form"
end

return { open = open, handle = handle, compose = compose }

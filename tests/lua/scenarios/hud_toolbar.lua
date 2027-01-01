-- SPDX-License-Identifier: GPL-3.0-or-later
local finance, analysis, lan = "hud_finance", "hud_analyser", "hud_lanview"
local pane = "finance_title"
local pack, key = "toolbar-reload", "Ctrl+Alt+F5"

local function owned()
  host.mouse("okbutton 0 0 127.0.0.1", false)
  host.advance(700)
  host.mouse(finance, false)
  local title = host.control(pane)
  local old_finance, old_analysis, old_lan = host.control(finance), host.control(analysis), host.control(lan)

  local anchor = "toolbar-layer-anchor"
  host.reserve(anchor)
  host.raise(lan)
  assert(host.layer(finance) < host.layer(anchor) and host.layer(anchor) < host.layer(lan))

  host.select_manifest(pack, "invalid")
  host.key(key, false)
  assert(host.modal() and host.diagnostic() ~= "")
  assert(host.control(pane) == title and host.control(finance) == old_finance)
  assert(host.control(analysis) == old_analysis and host.control(lan) == old_lan)
  assert(not host.exists("shortcut") and not host.exists("inspect"))
  host.dismiss()

  host.select_manifest(pack, "replacement")
  host.mouse(finance, true)
  host.key(key, false)
  assert(host.diagnostic() == "" and host.control(pane) == title)
  assert(not host.exists(finance) and not host.exists(analysis) and not host.exists(lan))
  assert(host.exists("inspect") and host.exists("inspect_lan"))
  assert(host.layer("shortcut") < host.layer(anchor) and host.layer(anchor) < host.layer("inspect_lan"))
  local x, y = host.bounds("shortcut", "x"), host.bounds("shortcut", "y")
  assert(x == 141 and host.rgb(x + 1, y + 1) == 0x00dc00)
  host.mouse("shortcut", false)
  host.activate_retired(old_finance)
  assert(host.control(pane) == title and not host.exists("analysis_close"))

  host.select_manifest(pack, "hidden")
  host.key(key, false)
  assert(not host.exists("inspect") and not host.exists("inspect_lan"))
  assert(host.control(pane) == title and host.diagnostic() == "")

  host.select_manifest(pack, "replacement")
  host.key(key, false)
  assert(host.exists("inspect") and host.exists("inspect_lan") and host.control(pane) == title)
  host.mouse("shortcut", false)
  assert(host.exists("analysis_close") and not host.exists(pane) and not host.modal(), host.diagnostic())
  host.mouse("analysis_close", false)

  host.select_manifest(pack, "lab-status")
  host.key(key, false)
  assert(host.exists("lab_status") and host.exists("inspect") and host.exists("inspect_lan"), host.diagnostic())
  host.mouse("lab_status", false)
  local status, lab = host.control("status_title"), host.control("lab_status")
  host.select_manifest(pack, "hidden")
  host.key(key, false)
  local rejected = host.diagnostic()
  assert(host.modal() and host.contains(rejected, "Selected pack pane is absent from the toolbar"), rejected)
  assert(host.control("status_title") == status and host.control("lab_status") == lab)
  host.dismiss()
  host.mouse("lab_status", false)
  assert(not host.exists("status_title"))
  host.key(key, false)
  assert(not host.exists("lab_status") and host.diagnostic() == "")
  host.activate_retired(lab)
  assert(not host.exists("status_title"))
  return nil
end

local function unowned()
  host.mouse("okbutton 0 0 127.0.0.1", false)
  host.advance(700)
  host.select_manifest(pack, "lab-status")
  host.key(key, false)
  assert(host.diagnostic() == "" and not host.exists("lab_status"))
  host.select_manifest(pack, "replacement")
  host.key(key, false)
  assert(host.diagnostic() == "" and host.exists("shortcut"))
  assert(not host.exists("inspect") and not host.exists("inspect_lan"))
  host.mouse("shortcut", false)
  assert(host.exists(pane) and not host.modal())
  return nil
end

local function hidden_entry()
  assert(host.exists(finance) and not host.exists(analysis) and not host.exists(lan))
  return nil
end

local function analysis_alias()
  host.mouse("okbutton 0 0 127.0.0.1", false)
  host.advance(700)
  assert(not host.exists(analysis), "An unrelated upgrade opened the bundled analyser")

  host.select_manifest(pack, "analysis-alias")
  host.key(key, false)
  assert(host.diagnostic() == "" and host.exists("inspect") and not host.exists("inspect_lan"))
  host.mouse("inspect", false)
  local button, close = host.control("inspect"), host.control("analysis_close")

  host.select_manifest(pack, "analysis-invalid")
  host.key(key, false)
  assert(host.modal() and host.contains(host.diagnostic(), "Invalid Connection Analysis upgrade ID"))
  assert(host.control("inspect") == button and host.control("analysis_close") == close)
  host.dismiss()
  host.mouse("analysis_close", false)
  host.mouse("inspect", false)
  assert(host.exists("analysis_close") and host.diagnostic() == "", "Rejected reload changed pane admission")
  return nil
end

return { owned = owned, unowned = unowned, hidden_entry = hidden_entry, analysis_alias = analysis_alias }

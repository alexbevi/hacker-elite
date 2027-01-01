-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.scenario("layers_default", "en", "", "", "", 12345, false)
  host.scenario("layers_replacement", "en", "layer-replacement", "", "", 12345, false)
  host.scenario("layers_duplicate", "en", "layer-duplicate", "", "", 12345, false)
  host.scenario("layers_omitted", "en", "layer-omitted", "", "", 12345, false)
  host.scenario("layers_visible", "en", "layer-visible", "", "", 12345, false)
  host.scenario("layers_invalid_visible", "en", "layer-invalid-visible", "", "", 12345, false)
  host.scenario("layers_reload", "en", "", "", "layer-development", 12345, false)
  host.scenario("stacking_default", "en", "stacking-layout", "", "", 12345, false)
  host.scenario("stacking_replacement", "en", "stacking-layout", "stacking-layout-first", "", 12345, false)
  host.scenario("stacking_invalid", "en", "stacking-layout", "stacking-invalid", "", 12345, false)
  host.scenario("stacking_recovery", "en", "stacking-layout", "stacking-recovery", "", 12345, false)
  host.scenario("stacking_recovery_invalid", "en", "stacking-layout", "stacking-recovery-invalid", "", 12345, false)
  host.scenario("stacking_reload", "en", "stacking-layout", "", "stacking-development", 12345, false)
  host.scenario("stacking_task_event", "en", "stacking-layout", "", "stacking-task-development", 12345, false)
  host.scenario("stacking_foreground_reload", "en", "", "", "foreground-development", 12345, false)
  host.scenario("hud_reload_registration", "en", "", "", "hud-reload-development", 12345, false)
  host.scenario("hud_reload_visibility", "en", "", "", "hud-visibility-development", 12345, false)
  host.scenario("hud_update", "en", "", "", "hud-update-development", 12345, false)
  return nil
end

local function messageVisible()
  assert(host.show_message("hacker-elite:login.retire.title", "hacker-elite:ui.retirement.unavailable.body"))
  local x = host.bounds("msgbox_title", "x") + 2
  local y = host.bounds("msgbox_title", "y") + 2
  assert(host.frame_preserves_renderer())
  local with_message = host.rgb(x, y)
  host.dismiss()
  return with_message ~= host.rgb(x, y)
end

local shortcut = "Shift+Alt+F5"

local function reload_layers()
  host.mouse("worldmap_smallmap", false)
  local map = host.control("worldmap_largemap")
  local state = host.record()
  assert(messageVisible(), "Original layer order hid the message")

  host.write_lua_source("layout", [[
return { order = function() return nil end, visible = function(_, expanded_map)
  if expanded_map then return "messages expanded-map" end
  return "header messages"
end }
]])
  assert(messageVisible(), "Editing source changed the live policy without reload")
  host.write_lua_source("registration", [[
return { resolve = function(owner, operation, snapshot)
  if owner ~= "layers" then return owner end
  assert(operation == "hacker-elite:desktop-reload" and snapshot == "")
  return "layer-preview"
end }
]])
  host.write_lua_source("shortcuts", [[
local function empty() return "" end
local function handle(shift, control, alt, ...)
  for _, id in ipairs({...}) do
    assert(id ~= "layers", "Native layer registration survived the replacement")
    if not (shift or control or alt) and id == "layer-preview" then return id end
  end
  return ""
end
return { open = empty, compose = empty, handle = handle }
]])
  host.write_lua_source("trigger", [[return { key = function() return "F6" end }]])
  host.mouse("worldmap_largemap", true)
  host.key(shortcut, false)
  host.mouse("worldmap_largemap", false)
  assert(messageVisible(), "Layer reload ran during a held press")
  host.key(shortcut, true)
  assert(messageVisible(), "Layer reload accepted another window's shortcut")
  host.key(shortcut, false)
  assert(host.diagnostic() == "" and not messageVisible(), "Reload did not change the rendered layer order")
  assert(host.control("worldmap_largemap") == map and host.record() == state)

  host.write_lua_source("trigger", [[return { key = function() return "Invalid key name" end }]])
  host.key("F5", false)
  host.key(shortcut, false)
  assert(not host.modal() and not messageVisible(), "Retired key reloaded the layers")
  host.key("F6", true)
  assert(not host.modal(), "Replacement shortcut accepted another window's key")
  host.key("F6", false)
  assert(host.modal() and host.contains(host.diagnostic(), "Invalid Desktop reload key"))
  host.dismiss()
  assert(not messageVisible() and host.control("worldmap_largemap") == map and host.record() == state)
  host.write_lua_source("trigger", [[return { key = function() return "F6" end }]])

  host.write_lua_source("layout", [[
return { order = function() return nil end, visible = function(_, expanded_map)
  if expanded_map then return "messages messages" end
  return "messages"
end }
]])
  host.key("Shift+Alt+F6", false)
  assert(not host.modal() and not messageVisible(), "Retired modifier route reloaded the layers")
  host.key("F6", false)
  local diagnostic = host.diagnostic()
  assert(host.modal() and host.contains(diagnostic, "desktop.reload"), diagnostic)
  host.dismiss()
  assert(not messageVisible(), "Rejected layers displaced the active policy")
  assert(host.control("worldmap_largemap") == map and host.record() == state)
  host.write_lua_source("registration", [[return { resolve = function() return false end }]])
  host.key("F6", false)
  diagnostic = host.diagnostic()
  assert(host.modal() and host.contains(diagnostic, "Invalid or duplicate contextual reload registration"), diagnostic)
  host.dismiss()
  assert(not messageVisible() and host.control("worldmap_largemap") == map and host.record() == state,
    "Rejected registration displaced the active layers")
  host.mouse("worldmap_close", false)
  assert(messageVisible(), "Reloaded policy did not respond after the map closed")
  return nil
end

local category, close = "hud_swmenu 1", "stacking_close"

local function click(id) host.mouse(id, false) end

local function open_layout()
  host.activate("hud_hardware")
  host.point_at("hud_hardware")
  assert(host.exists("hw_showgateway"), "Hardware pane unavailable: " .. host.diagnostic())
  click("hw_showgateway")
  assert(host.exists(close))
end

local function assert_overlap(a, b)
  for _, axis in ipairs({"x", "y"}) do
    assert(host.bounds(a, axis) == host.bounds(b, axis), "Expected overlapping controls")
  end
end

local function open_overlaps()
  host.install("File_Copier", 1)
  open_layout()
  click("hud_software")
  host.tick(600)
  assert_overlap(category, close)
end

local function dismiss_overlapping_modal()
  assert(host.show_message("hacker-elite:login.retire.title", "hacker-elite:ui.retirement.unavailable.body"))
  local modal = "msgbox_close"
  assert_overlap(modal, "stacking_modal_overlap")
  host.point_at(modal)
  click(modal)
  assert(not host.modal())
end

local function stacking(name)
  local diagnostic = host.diagnostic()
  if name == "stacking_recovery_invalid" then
    assert(host.contains(diagnostic, "Invalid Desktop overlay recovery order"), diagnostic)
  elseif name == "stacking_invalid" or name == "stacking_recovery" then
    assert(host.contains(diagnostic, "Invalid Desktop overlay stacking order"), diagnostic)
  else
    assert(diagnostic == "", diagnostic)
  end

  open_overlaps()
  local old = host.control(close)
  dismiss_overlapping_modal()
  assert(host.control(close) == old)

  if name == "stacking_recovery_invalid" then
    assert(host.diagnostic() == "" and host.exists(category))
    return nil
  end

  host.point_at(category)
  if name == "stacking_replacement" or name == "stacking_recovery" then
    assert(not host.exists("hud_software 0"), "The launcher received the layout's motion")
    click(category)
    assert(not host.exists(close) and host.exists(category), "The layout did not receive the release")
    host.point_at(category)
    assert(host.exists("hud_software 0"), "Retiring the layout did not expose the launcher")
    open_layout()
    host.activate_retired(old)
    host.tick(1)
    assert(host.exists(close) and host.control(close) ~= old, "Retired control closed the new layout")
  else
    assert(host.exists("hud_software 0") and host.control(close) == old,
           "The launcher did not receive motion at the overlap")
  end
  assert(host.diagnostic() == "")
  return nil
end

local function reload_stacking()
  open_overlaps()
  local layout, launcher, record = host.control(close), host.control(category), host.record()
  local function pixel()
    return host.rgb(host.bounds("stacking_modal_overlap", "x") + 2,
                    host.bounds("stacking_modal_overlap", "y") + 2)
  end
  local original = pixel()
  local layout_first = [[
    return {order = function(phase)
      if phase == "tasks" then return "task-windows" end
      if phase == "launcher-requests" then return "" end
      if phase == "gateway" then return "launcher gateway-layout" end
      return "gateway-layout launcher"
    end}
  ]]
  local reload_order = [[
    return {order = function(launcher, layout, expanded)
      assert(launcher and layout and not expanded)
      return "navigation gateway tasks"
    end}
  ]]
  local launcher_first = [[
    return {order = function(phase)
      if phase == "tasks" then return "task-windows" end
      return "gateway-layout launcher"
    end}
  ]]
  local function draw(layers)
    host.write_lua_source("layout", 'return {order = function() return nil end, visible = function() return "'
                          .. layers .. '" end}')
  end
  local function assert_controls()
    assert(host.control(close) == layout and host.control(category) == launcher and host.record() == record)
  end
  local function assert_rejected(accepted_pixel, reason)
    host.key("F5", false)
    local diagnostic = host.diagnostic()
    assert(host.modal() and host.contains(diagnostic, reason), diagnostic)
    host.dismiss()
    assert(pixel() == accepted_pixel, "Rejected reload changed the draw order")
    assert_controls()
    host.point_at(category)
    assert(not host.exists("hud_software 0"), "Rejected reload changed pointer priority: " .. reason)
  end

  local function shortcuts(selection)
    host.write_lua_source("shortcuts", 'local function empty() return "" end '
                          .. 'return {open = empty, compose = empty, handle = ' .. selection .. '}')
  end

  shortcuts([[function(shift, control, alt)
    return not (shift or control or alt) and "layers" or ""
  end]])
  draw("launcher messages")
  host.write_lua_source("stacking", layout_first)
  host.write_lua_source("reload-stacking", reload_order)
  assert(pixel() == original, "Edited files changed the active draw order before reload")
  host.key(shortcut, false)
  local accepted = pixel()
  local diagnostic = host.diagnostic()
  assert(diagnostic == "", diagnostic)
  assert(accepted ~= original, "Valid reload did not change the draw order")
  assert_controls()
  host.point_at(category)
  assert(not host.exists("hud_software 0"), "Valid reload did not change pointer priority")

  host.write_lua_source("stacking", [[
    return {order = function(phase)
      if phase == "tasks" then return "task-windows" end
      return "launcher gateway-layout"
    end}
  ]])
  host.key("F5", false)
  assert(host.diagnostic() == "" and pixel() == accepted, "Could not prepare the rollback baseline")

  draw("gateway-layout launcher messages")
  host.write_lua_source("stacking", launcher_first)
  shortcuts([[function(_, control, alt)
    return control and alt and "unknown" or ""
  end]])
  host.key(shortcut, false)
  assert(not host.modal() and pixel() == accepted, "Retired shortcut still reloaded Desktop layers")
  assert_rejected(accepted, "Selected desktop reload target is unavailable")
  shortcuts([[function(shift, _, alt)
    return shift and alt and "layers" or ""
  end]])

  host.write_lua_source("stacking", [[return {order = function(phase)
    if phase == "tasks" then return "launcher launcher" end
    return "gateway-layout launcher"
  end}]])
  assert_rejected(accepted, "desktop.reload")

  host.write_lua_source("stacking", launcher_first)
  host.write_lua_source("reload-stacking", [[return {order = function() return "tasks tasks" end}]])
  assert_rejected(accepted, "Unknown or repeated Desktop operation")

  draw("gateway-layout gateway-layout")
  host.write_lua_source("reload-stacking", reload_order)
  assert_rejected(accepted, "desktop.reload")

  dismiss_overlapping_modal()
  assert_controls()
  click(category)
  assert(not host.exists(close) and host.control(category) == launcher and host.record() == record)
  return nil
end

local function stacking_task_event()
  open_overlaps()
  host.point_at(category)
  host.tick(600)
  local program = host.find_control("hud_software ", "File_Copier")
  assert(program ~= "", host.diagnostic())
  click(program)
  host.tick(1)
  local instance = host.instance("File_Copier")
  assert(instance > 0, host.diagnostic())
  local task = "filecopier_title " .. instance
  local window = host.control(task)
  if not host.exists(category) then click("hud_software") end
  host.tick(600)
  local layout, launcher = host.control(close), host.control(category)
  assert(host.hit_target(category) == category, "Expected the launcher above the layout")

  host.write_lua_source("stacking", [[
return {order = function(phase)
  if phase == "gateway" then return "launcher gateway-layout" end
  if phase == "tasks" then return "task-windows" end
  return "gateway-layout launcher"
end}
]])
  host.write_lua_source("layout", [[
return {order = function(event, launcher, layout)
  if event == "tasks" then return launcher and layout and "tasks gateway" or "tasks" end
  if event == "requests" then return "" end
  return event
end}
]])
  host.key(shortcut, false)
  local diagnostic = host.diagnostic()
  assert(diagnostic == "" and not host.modal(), diagnostic)
  host.tick(1)
  assert(host.hit_target(category) == close, "Task service did not apply the selected phase")
  assert(host.control(close) == layout and host.control(category) == launcher and host.control(task) == window)
  dismiss_overlapping_modal()
  assert(host.control(close) == layout and host.control(category) == launcher and host.control(task) == window)
  return nil
end

local function stacking_foreground_reload()
  click("okbutton 0 0 127.0.0.1")
  host.install("File_Copier", 1)
  click("hud_software")
  host.tick(600)
  host.point_at(category)
  host.tick(600)
  local program = host.find_control("hud_software ", "File_Copier")
  assert(program ~= "", host.diagnostic())
  click(program)
  local copier = host.instance("File_Copier")
  host.install("IP_Probe", 10)
  local probe = host.run_software("IP_Probe", 1)
  assert(copier > 0 and probe > 0, host.diagnostic())
  host.tick(1)
  host.activate("svb_priority 1")
  host.point_at("hud_sendmail")
  local title, field = "filecopier_title " .. copier, "ipprobe_display " .. probe
  local copier_control, probe_control = host.control(title), host.control(field)
  host.set("speed", 0)
  host.select_task(copier)
  host.tick(1)
  assert(host.control_above(title, field), "Bundled policy did not raise the selected copier")
  local record = host.record()

  host.write_lua_source("layout", [[
local function empty() return "" end
return {open = empty, compose = empty, handle = function(capability, phase, visible)
  if phase == "foreground" and visible and host.window_in_front() then host.command("lower", "") end
  return capability
end}
]])
  host.key(shortcut, false)
  local diagnostic = host.diagnostic()
  assert(not host.modal() and diagnostic == "", diagnostic)
  host.tick(1)
  assert(host.control_above(field, title), "The reloaded policy did not lower the selected copier")
  assert(host.control(title) == copier_control and host.control(field) == probe_control)
  assert(host.selected_task() == copier and host.record() == record)

  host.write_lua_source("layout", [[
local function empty() return "" end
return {open = empty, compose = empty, handle = function(capability, phase)
  if phase == "foreground" then host.command("lower", "unexpected") end
  return capability
end}
]])
  host.key(shortcut, false)
  assert(host.modal() and host.contains(host.diagnostic(), "Incompatible task window stacking action"))
  host.dismiss()
  assert(host.control_above(field, title) and host.selected_task() == copier)
  host.select_task(probe)
  host.tick(1)
  assert(host.control_above(title, field) and host.selected_task() == probe and host.diagnostic() == "")
  assert(host.control(title) == copier_control and host.control(field) == probe_control and host.record() == record)
  return nil
end

local function reload_hud()
  local header, toolbar, pane = "hud_speed 2", "hud_hardware", "hw_showgateway"
  local key = "Ctrl+Alt+F5"
  click("okbutton 0 0 127.0.0.1")
  host.tick(1000)
  host.set("speed", 0)
  local function toggle_pane()
    host.mouse(toolbar, true)
    host.mouse(toolbar, false)
  end
  toggle_pane()
  local old_header, old_toolbar, old_pane = host.control(header), host.control(toolbar), host.control(pane)
  local state = host.record()

  host.write_lua_source("registration", [[return {register = function(...)
    for _, owner in ipairs({...}) do
      if owner == "hud.header" then host.register(owner, "clock-controls") end
    end
    return nil
  end}]])
  host.write_lua_source("layout", [[
  local function empty() return "" end
  return {open = empty, compose = empty, handle = function(shift, control, alt, ...)
    local clock
    for _, id in ipairs({...}) do
      assert(id ~= "header" and id ~= "toolbar", "Undeclared HUD target")
      if id == "clock-controls" then clock = id end
    end
    if shift and alt and not control then return "layers" end
    return control and alt and not shift and clock or ""
  end}]])

  host.key(key, false)
  local diagnostic = host.diagnostic()
  assert(diagnostic == "", diagnostic)
  assert(host.control(header) == old_header)
  assert(host.control(toolbar) ~= old_toolbar and host.control(pane) == old_pane)
  old_toolbar = host.control(toolbar)
  host.key(shortcut, false)
  assert(host.diagnostic() == "" and host.control(header) == old_header)
  host.key("Shift+F5", false)
  assert(host.control(header) == old_header)

  host.mouse(toolbar, true)
  host.key(key, false)
  assert(host.control(header) == old_header and host.control(pane) == old_pane)
  host.mouse(toolbar, false)
  assert(host.control(header) == old_header and not host.exists(pane))
  toggle_pane()
  old_pane = host.control(pane)

  host.mouse(header, true)
  host.key(key, false)
  assert(host.control(header) ~= old_header and host.control(toolbar) == old_toolbar)
  host.mouse(header, false)
  assert(host.diagnostic() == "" and host.control(pane) == old_pane and host.record() == state)

  local reloaded_header = host.control(header)
  host.write_lua_source("registration", [[return {register = function()
    host.register("hud.header", "page")
    return nil
  end}]])
  host.key(shortcut, false)
  diagnostic = host.diagnostic()
  assert(host.modal() and host.contains(diagnostic, "Invalid or duplicate HUD reload registration"), diagnostic)
  host.dismiss()
  assert(host.control(header) == reloaded_header and host.control(pane) == old_pane and host.record() == state)
  host.key(key, false)
  assert(host.diagnostic() == "" and host.control(header) ~= reloaded_header)
  assert(host.control(toolbar) == old_toolbar and host.control(pane) == old_pane and host.record() == state)
  return nil
end

local function reload_hud_visibility()
  local header, small, large = "hud_speed 2", "worldmap_smallmap", "worldmap_largemap"
  local map_key, header_key = "Ctrl+F5", "Shift+F5"
  click("okbutton 0 0 127.0.0.1")
  host.tick(1000)
  host.set("speed", 0)

  local old_header, old_map = host.control(header), host.control(small)
  click(small)
  local expanded = host.control(large)
  host.key(map_key, false)
  host.key(header_key, false)
  assert(host.control(large) == expanded and not host.exists(small))
  click("worldmap_close")
  assert(host.control(header) == old_header and host.control(small) == old_map and host.diagnostic() == "")

  click("hud_hardware")
  click("hw_showgateway")
  assert(host.exists("gateway_picture") and not host.exists(small))
  host.key(map_key, false)
  assert(not host.exists(small) and host.diagnostic() == "")
  click("gateway_close")
  assert(host.control(small) == old_map)

  host.write_lua_source("layout", [[return {eligible = function(owner, expanded_map, gateway_layout)
    if owner == "compact-map" then return expanded_map or gateway_layout end
    return true
  end}]])
  host.key(shortcut, false)
  assert(host.diagnostic() == "")
  host.key(map_key, false)
  assert(host.control(small) == old_map)

  click(small)
  expanded = host.control(large)
  local connect, state = host.control("worldmap_connect"), host.record()
  host.key(map_key, false)
  local diagnostic = host.diagnostic()
  assert(diagnostic == "" and not host.exists(small), diagnostic)
  assert(host.control(large) == expanded and host.control("worldmap_connect") == connect)
  assert(host.record() == state)
  click("worldmap_close")
  local new_map = host.control(small)
  assert(new_map ~= old_map, "Reload failed to replace the detached compact map")

  host.write_lua_source("layout", [[return {eligible = function() return "invalid" end}]])
  host.key(shortcut, false)
  assert(host.modal() and host.contains(host.diagnostic(), "Invalid HUD reload visibility result"))
  host.dismiss()
  host.key(map_key, false)
  assert(host.control(small) == new_map and host.diagnostic() == "")
  return nil
end

local function reload_hud_update()
  local date_control = host.control("hud_date")
  local caption = host.caption("hud_date")
  host.set("speed", 0)
  local notice = "hud_message " .. host.append_hud_notice()
  host.tick(1)
  assert(not host.exists(notice), "The default HUD refreshed the paused inbox")

  host.write_lua_source("layout", [[return {order = function(running)
    if running then return "toolbar notifications" end
    return "notifications header toolbar"
  end}]])
  host.key(shortcut, false)
  host.tick(1)
  assert(host.diagnostic() == "" and not host.modal() and host.exists(notice))
  assert(host.control("hud_date") == date_control)

  local date = host.fact("date")
  host.set("speed", 1)
  host.clock(5000)
  host.tick(1)
  assert(host.fact("date") > date and host.caption("hud_date") == caption,
    "The replacement did not defer the running header")

  host.set("speed", 0)
  host.write_lua_source("layout", [[return {order = function(running)
    if running then return "notification-motion notifications" end
    return "toolbar header notification-motion"
  end}]])
  host.key(shortcut, false)
  local diagnostic = host.diagnostic()
  assert(host.modal() and host.contains(diagnostic, "Desktop HUD update ordered notifications twice"), diagnostic)
  host.dismiss()
  host.set("speed", 1)
  host.clock(5000)
  host.tick(1)
  assert(host.caption("hud_date") == caption and host.exists(notice),
    "The rejected plan displaced the live HUD")

  host.write_lua_source("layout", [[return {order = function()
    return "toolbar header notifications"
  end}]])
  host.key(shortcut, false)
  host.tick(1)
  assert(not host.modal() and host.diagnostic() == "")
  assert(host.control("hud_date") == date_control and host.caption("hud_date") ~= caption)
  return nil
end

local function layers(name)
  if name == "hud_update" then return reload_hud_update() end
  if name == "hud_reload_registration" then return reload_hud() end
  if name == "hud_reload_visibility" then return reload_hud_visibility() end
  if name == "stacking_reload" then return reload_stacking() end
  if name == "stacking_task_event" then return stacking_task_event() end
  if name == "stacking_foreground_reload" then return stacking_foreground_reload() end
  if name:sub(1, 9) == "stacking_" then return stacking(name) end
  if name == "layers_reload" then return reload_layers() end
  local invalid = name == "layers_duplicate" or name == "layers_omitted"
  local dynamic = name == "layers_visible" or name == "layers_invalid_visible"
  local invalid_on_expand = name == "layers_invalid_visible"
  local failure = "hacker-elite:desktop-layers: Invalid Desktop draw order; using recovery order"
  local diagnostic = host.diagnostic()
  assert(diagnostic == (invalid and failure or ""), diagnostic)
  if dynamic then
    assert(messageVisible(), "Message should draw in the collapsed view")
    assert(host.diagnostic() == "", "Collapsed layer selection failed")
  end

  host.mouse("worldmap_smallmap", false)
  assert(host.exists("worldmap_largemap"))
  local hides_message = name == "layers_replacement" or name == "layers_visible"
  assert(messageVisible() ~= hides_message, "Wrong layer at the message title")
  diagnostic = host.diagnostic()
  assert(diagnostic == (invalid_on_expand and failure or ""), diagnostic)

  if dynamic then
    host.mouse("worldmap_close", false)
    assert(not host.exists("worldmap_largemap"))
    assert(messageVisible(), "Message should return when the map closes")
  end
  assert(host.diagnostic() == "", "Draw repeated the layer-order error")
  return nil
end

return {cases = cases, run = layers}

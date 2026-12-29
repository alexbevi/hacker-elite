-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.scenario("layers_default", "en", "", "", "", 12345, false)
  host.scenario("layers_replacement", "en", "layer-replacement", "", "", 12345, false)
  host.scenario("layers_duplicate", "en", "layer-duplicate", "", "", 12345, false)
  host.scenario("layers_omitted", "en", "layer-omitted", "", "", 12345, false)
  host.scenario("layers_visible", "en", "layer-visible", "", "", 12345, false)
  host.scenario("layers_invalid_visible", "en", "layer-invalid-visible", "", "", 12345, false)
  host.scenario("layers_reload", "en", "", "", "layer-development", 12345, false)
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

local function reload_layers()
  local shortcut = "Shift+Alt+F5"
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
  host.mouse("worldmap_largemap", true)
  host.key(shortcut, false)
  host.mouse("worldmap_largemap", false)
  assert(messageVisible(), "Layer reload ran during a held press")
  host.key(shortcut, true)
  assert(messageVisible(), "Layer reload accepted another window's shortcut")
  host.key(shortcut, false)
  assert(host.diagnostic() == "" and not messageVisible(), "Reload did not change the rendered layer order")
  assert(host.control("worldmap_largemap") == map and host.record() == state)

  host.write_lua_source("layout", [[
return { order = function() return nil end, visible = function(_, expanded_map)
  if expanded_map then return "messages messages" end
  return "messages"
end }
]])
  host.key(shortcut, false)
  local diagnostic = host.diagnostic()
  assert(host.modal() and host.contains(diagnostic, "desktop.reload"), diagnostic)
  host.dismiss()
  assert(not messageVisible(), "Rejected layers displaced the active policy")
  assert(host.control("worldmap_largemap") == map and host.record() == state)
  host.mouse("worldmap_close", false)
  assert(messageVisible(), "Reloaded policy did not respond after the map closed")
  return nil
end

local function layers(name)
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

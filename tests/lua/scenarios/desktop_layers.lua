-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.scenario("layers_default", "en", "", "", "", 12345, false)
  host.scenario("layers_replacement", "en", "layer-replacement", "", "", 12345, false)
  host.scenario("layers_duplicate", "en", "layer-duplicate", "", "", 12345, false)
  host.scenario("layers_omitted", "en", "layer-omitted", "", "", 12345, false)
  return nil
end

local function layers(name)
  local invalid = name == "layers_duplicate" or name == "layers_omitted"
  local diagnostic = host.diagnostic()
  local failure = "hacker-elite:desktop-layers: Invalid Desktop draw order; using recovery order"
  assert(diagnostic == (invalid and failure or ""), diagnostic)

  host.mouse("worldmap_smallmap", false)
  assert(host.exists("worldmap_largemap"))
  assert(host.show_message("hacker-elite:login.retire.title", "hacker-elite:ui.retirement.unavailable.body"))
  local x = host.bounds("msgbox_title", "x") + 2
  local y = host.bounds("msgbox_title", "y") + 2
  assert(host.frame_preserves_renderer())
  local with_message = host.rgb(x, y)
  host.dismiss()
  local map = host.rgb(x, y)
  assert((with_message == map) == (name == "layers_replacement"), "Wrong layer at the message title")
  assert(host.diagnostic() == "", "Draw repeated the layer-order error")
  return nil
end

return {cases = cases, run = layers}

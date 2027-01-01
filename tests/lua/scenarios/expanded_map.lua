-- SPDX-License-Identifier: GPL-3.0-or-later
local function click(id)
  host.mouse(id, false)
end

local function route(saved, ...)
  local hops = { ... }
  for i, address in ipairs(hops) do
    assert(host.hop(saved, i - 1) == address, "Unexpected route hop " .. i)
  end
  assert(host.hop(saved, #hops) == "", "Unexpected trailing route hop")
end

local function run()
  local a, b, c = host.hop(false, 0), host.hop(false, 1), host.hop(false, 2)
  local hidden = "worldmaptempcon 0"
  assert(host.caption(hidden) == c and not host.exists("worldmap " .. c))
  click("worldmap_loadconnection")
  assert(host.animating() and not host.modal())
  host.tick(9997)
  assert(not host.animating() and host.caption("worldmap_texthelp") ~= "")
  click("worldmap_cancel")
  host.expect_cue("sounds/close.wav", 25)
  click("worldmap_smallmap")
  host.expect_cue("sounds/close.wav", 25)
  assert(host.caption("worldmap_texthelp") == "")

  click("worldmap_saveconnection")
  assert(not host.modal() and host.silent())
  route(true, a, b, c)
  host.tick(800)
  assert(host.caption("worldmap_texthelp") == "Connection saved")
  host.offline()
  host.tick(1)
  local id = "worldmap " .. b
  local marker = host.control(id)
  click(id)
  host.expect_cue("sounds/addlink.wav", 25)
  route(false, a, c)
  assert(host.control(id) == marker and host.caption(hidden) == c)
  assert(host.contains(host.tooltip(id), b))
  route(true, a, b, c)
  click("worldmap_cancel")
  route(false, a)
  assert(not host.exists(hidden))
  assert(host.exists("worldmap_largemap") and host.silent())
  click("worldmap_loadconnection")
  route(false, a, b, c)
  assert(host.caption(hidden) == c and host.silent())
  click("worldmap_close")
  host.expect_cue("sounds/close.wav", 25)
  return nil
end

local function openAlternate()
  host.activate("toggle")
  host.tick(1)
  assert(host.silent() and not host.exists("worldmap_largemap"))
end

local function checkMarker(id)
  local x, y = host.bounds(id, "x"), host.bounds(id, "y")
  assert(host.caption(id) == "Load" and host.tooltip(id) == "Store the current connection settings")
  assert(host.rgb(x + 1, y + 1) == 0x22bbdd)
  host.interact("hover", id)
  assert(host.rgb(x + 12, y + 14) == 0xaabbcc)
  assert(host.rgb(x + 13, y + 15) == 0x112233)
  host.interact("reset", "")
end

local function alternate()
  local toggle = host.control("toggle")
  local a, b, c = host.hop(false, 0), host.hop(false, 1), host.hop(false, 2)
  openAlternate()
  local atlas = host.control("atlas")
  local id = "worldmap " .. c
  local marker = host.control(id)
  assert(not host.exists("worldmap " .. b) and not host.exists("worldmaptempcon 0"))
  checkMarker(id)
  local colored = false
  for x = 270, 284 do
    if host.rgb(x, 226) == 0xaa44ee then colored = true end
  end
  assert(colored, "Expanded map ignored the replacement route style")
  assert(host.bounds("atlas", "x") == 100 and host.bounds("atlas", "w") == 800)
  assert(host.rgb(800, 400) == 0x14283c and host.caption("store") == "Save")
  click("store")
  host.tick(200)
  assert(host.caption("note") == "Connection saved" and host.silent())
  route(true, a, b, c)
  click("exit")
  host.expect_cue("sounds/click.wav", 50)
  assert(host.control("toggle") == toggle)
  openAlternate()
  assert(host.control("atlas") == atlas and host.control(id) == marker)
  checkMarker(id)

  click("invalid")
  assert(host.modal() and host.diagnostic() ~= "" and host.silent())
  assert(host.exists("atlas"))
  route(false, a, b, c)
  route(true, a, b, c)
  return nil
end

local function rollback(command, errorText)
  local a, b, c = host.hop(false, 0), host.hop(false, 1), host.hop(false, 2)
  openAlternate()
  local id = "worldmap " .. c
  local marker = host.control(id)
  host.offline()
  host.tick(1)
  click(command or id)
  assert(host.modal() and host.contains(host.diagnostic(), errorText))
  assert(host.silent() and host.control(id) == marker)
  route(false, a, b, c)
  return nil
end

local function reload()
  click("okbutton 0 0 127.0.0.1")
  host.tick(101)
  host.tick(101)
  local remote = host.control("linksscreen_link 0")
  click("worldmap_smallmap")
  host.expect_cue("sounds/close.wav", 25)
  local a, b, c = host.hop(false, 0), host.hop(false, 1), host.hop(false, 2)
  local surface, marker = host.control("worldmap_largemap"), host.control("worldmaptempcon 0")
  local old_x = host.bounds("worldmaptempcon 0", "x")
  click("worldmap_zoomin")
  assert(host.bounds("worldmaptempcon 0", "x") ~= old_x)
  click("worldmap_saveconnection")
  host.tick(130)
  local partial = host.caption("worldmap_texthelp")
  assert(#partial > 0 and #partial < #"Connection saved")

  host.select_manifest("map-reload", "invalid")
  host.key("F5", false)
  assert(host.modal() and host.contains(host.diagnostic(), "Rejected marker batch"))
  assert(host.control("worldmap_largemap") == surface and host.control("worldmaptempcon 0") == marker)
  assert(not host.exists("atlas") and host.caption("worldmap_texthelp") == partial and host.silent())
  host.dismiss()
  host.offline()
  host.mouse("worldmaptempcon 0", true)
  assert(host.selection() == "worldmaptempcon 0")

  host.select_manifest("map-reload", "replacement")
  host.key("F5", false)
  local location = "worldmap " .. c
  assert(host.diagnostic() == "" and host.exists("atlas") and not host.exists("worldmap_largemap"))
  assert(host.selection() == location and host.control(location) ~= marker)
  assert(host.bounds(location, "x") == 353 and host.bounds(location, "y") == 356)
  assert(host.caption("note") == partial and host.control("linksscreen_link 0") == remote and host.silent())
  host.tick(30)
  assert(host.caption("note") == "Con", "Reload changed the running status clock")
  click(location)
  host.activate_retired(marker)
  route(false, a, b, c)
  route(true, a, b, c)
  host.tick(800)
  assert(host.caption("note") == "Connection saved")

  click(location)
  host.expect_cue("sounds/addlink.wav", 25)
  route(false, a, b)
  route(true, a, b, c)
  click("exit")
  host.expect_cue("sounds/click.wav", 50)
  click("worldmap_smallmap")
  assert(host.exists("atlas") and host.control("linksscreen_link 0") == remote)
  host.tick(800)
  assert(host.caption("note") == "", "Reentry retained the old status caption")
  return nil
end

local function reload_compact_feedback()
  click("okbutton 0 0 127.0.0.1")
  host.tick(101)
  host.tick(101)
  local remote = host.control("linksscreen_link 0")
  host.select_manifest("map-reload", "custom-compact-failure")
  host.key("Ctrl+F5", false)
  local diagnostic = host.diagnostic()
  assert(not host.modal() and diagnostic == "", diagnostic)
  local surface = host.control("panel")
  local disconnect = host.control("toggle")
  local a, b, c = host.hop(false, 0), host.hop(false, 1), host.hop(false, 2)

  host.select_manifest("map-reload", "incomplete-compact-failure")
  host.key("Ctrl+F5", false)
  diagnostic = host.diagnostic()
  assert(host.modal() and host.contains(diagnostic, "Incomplete compact map failure feedback"), diagnostic)
  assert(host.control("panel") == surface and host.control("toggle") == disconnect)
  assert(host.control("linksscreen_link 0") == remote)
  host.dismiss()

  click("toggle")
  diagnostic = host.diagnostic()
  assert(host.modal() and host.contains(diagnostic, "Invalid compact map command"), diagnostic)
  assert(host.caption("msgbox_title") == "Compact map action rejected")
  assert(host.control("panel") == surface and host.control("linksscreen_link 0") == remote and host.silent())
  route(false, a, b, c)
  return nil
end

local function reload_compact_surface()
  click("okbutton 0 0 127.0.0.1")
  host.tick(101)
  host.tick(101)
  local remote = host.control("linksscreen_link 0")

  host.select_manifest("map-reload", "compact")
  host.key("Ctrl+F5", false)
  local diagnostic = host.diagnostic()
  assert(not host.modal() and diagnostic == "", diagnostic)
  local initial = host.control("panel")
  local route_is_visible = false
  for x = 50, 62 do
    local color = host.rgb(x, 61)
    route_is_visible = route_is_visible or color == 0xaa44ee or color == 0x55ddaa
  end
  assert(route_is_visible, "The original route did not reach the sampled row")

  host.select_manifest("map-reload", "compact-surface")
  host.key("Ctrl+F5", false)
  diagnostic = host.diagnostic()
  assert(not host.modal() and diagnostic == "", diagnostic)
  local panel = host.control("panel")
  assert(panel ~= initial and host.control("linksscreen_link 0") == remote)
  for x = 50, 62 do
    assert(host.rgb(x, 61) == 0x14283c, "The bitmap did not cover the earlier route layer")
  end
  assert(host.rgb(20, 30) == 0x996633)

  host.select_manifest("map-reload", "bad-compact-surface")
  host.key("Ctrl+F5", false)
  diagnostic = host.diagnostic()
  assert(host.modal() and host.contains(diagnostic, "Repeated surface layer: route"), diagnostic)
  assert(host.control("panel") == panel and host.control("linksscreen_link 0") == remote)
  host.dismiss()
  assert(host.rgb(20, 30) == 0x996633 and host.rgb(56, 61) == 0x14283c)
  click("toggle")
  assert(host.exists("worldmap_largemap") and host.silent(), host.diagnostic())
  return nil
end

local function reload_compact_projection()
  click("okbutton 0 0 127.0.0.1")
  host.tick(101)
  host.tick(101)
  local remote = host.control("linksscreen_link 0")
  local a, b, c = host.hop(false, 0), host.hop(false, 1), host.hop(false, 2)

  host.select_manifest("map-reload", "compact")
  host.key("Ctrl+F5", false)
  assert(not host.modal() and host.silent(), host.diagnostic())
  local background = 0x14283c
  local original = host.control("panel")
  local origin = host.rgb(51, 61)
  assert(origin == 0x55ddaa)

  host.select_manifest("map-reload", "compact-projection")
  host.key("Ctrl+F5", false)
  assert(not host.modal() and host.silent(), host.diagnostic())
  local panel, toggle = host.control("panel"), host.control("toggle")
  assert(panel ~= original and host.control("linksscreen_link 0") == remote)
  local new_origin, old_route = host.rgb(35, 61), host.rgb(60, 61)
  assert(new_origin == origin and old_route == background,
    ("Expected remapped origin %06x and background %06x, got %06x and %06x")
      :format(origin, background, new_origin, old_route))
  route(false, a, b, c)

  host.select_manifest("map-reload", "bad-compact-projection")
  host.key("Ctrl+F5", false)
  local failure = host.diagnostic()
  assert(host.modal() and host.contains(failure, "View value outside supported range"), failure)
  assert(host.control("panel") == panel and host.control("toggle") == toggle)
  assert(host.control("linksscreen_link 0") == remote)
  host.dismiss()
  assert(host.rgb(35, 61) == origin and host.rgb(60, 61) == background)
  click("toggle")
  assert(host.exists("worldmap_largemap") and host.silent(), host.diagnostic())
  route(false, a, b, c)
  return nil
end

local function reload_compact()
  click("okbutton 0 0 127.0.0.1")
  host.tick(101)
  host.tick(101)
  local remote = host.control("linksscreen_link 0")
  local surface = host.control("worldmap_smallmap")
  local disconnect = host.control("worldmap_connect")
  local a, b, c = host.hop(false, 0), host.hop(false, 1), host.hop(false, 2)
  assert(host.caption("worldmap_connect") == "Disconnect")

  host.select_manifest("map-reload", "bad-compact")
  host.key("Ctrl+F5", false)
  assert(host.modal() and host.contains(host.diagnostic(), "Rejected compact route style"))
  assert(host.control("worldmap_smallmap") == surface and host.control("worldmap_connect") == disconnect)
  assert(not host.exists("panel") and host.control("linksscreen_link 0") == remote)
  route(false, a, b, c)
  assert(host.silent())
  host.dismiss()

  host.select_manifest("map-reload", "compact")
  host.mouse("worldmap_smallmap", true)
  host.key("Ctrl+F5", false)
  assert(host.diagnostic() == "" and not host.exists("worldmap_smallmap"))
  assert(host.caption("toggle") == "Disconnect" and host.control("linksscreen_link 0") == remote)
  assert(host.rgb(55, 61) == 0x14283c and host.rgb(56, 61) == 0xaa44ee, "Reload reset the route phase")
  local panel = host.control("panel")
  click("panel")
  host.activate_retired(disconnect)
  assert(host.caption("toggle") == "Disconnect" and host.silent())
  route(false, a, b, c)

  click("toggle")
  local error = host.diagnostic()
  assert(host.exists("worldmap_largemap") and not host.exists("panel") and host.silent(), error)
  assert(host.rgb(352, 300) == 0xffffff, "Expanded map lost the retained route phase")
  host.select_manifest("map-reload", "bad-compact")
  host.key("Ctrl+F5", false)
  assert(not host.modal() and host.diagnostic() == "" and host.exists("worldmap_largemap"))
  click("worldmap_close")
  host.expect_cue("sounds/close.wav", 25)
  assert(host.control("panel") == panel and host.caption("toggle") == "Disconnect")
  assert(host.control("linksscreen_link 0") == remote and host.silent())
  route(false, a, b, c)

  host.select_manifest("map-reload", "bad-animation")
  host.key("Ctrl+F5", false)
  assert(host.modal() and host.contains(host.diagnostic(), "outside supported range"))
  assert(host.control("panel") == panel)
  host.dismiss()

  host.tick(101)
  host.tick(101)
  host.select_manifest("map-reload", "animation")
  host.key("Ctrl+F5", false)
  assert(not host.modal() and host.control("panel") ~= panel)
  host.tick(101)
  assert(host.rgb(55, 61) == 0x14283c and host.rgb(56, 61) == 0xaa44ee)
  click("toggle")
  assert(host.exists("worldmap_largemap") and host.silent())
  local expanded = host.control("worldmap_largemap")
  host.key("F5", false)
  assert(not host.modal() and host.control("worldmap_largemap") ~= expanded)
  local stripe = {}
  for x = 352, 359 do stripe[x] = host.rgb(x, 300) end
  for _ = 1, 4 do host.tick(201) end
  for x = 352, 359 do
    local color = host.rgb(x, 300)
    assert(color == stripe[x], string.format("Route animation changed pixel %d from %06x to %06x", x, stripe[x], color))
  end

  click("worldmap_close")
  host.expect_cue("sounds/close.wav", 25)
  panel = host.control("panel")
  local phasePixel = host.rgb(56, 61)
  assert(phasePixel == 0xaa44ee)
  host.select_manifest("map-reload", "bad-restore-animation")
  host.key("Ctrl+F5", false)
  assert(host.modal() and host.contains(host.diagnostic(), "Duplicate compact map animation restore choice"))
  assert(host.control("panel") == panel and host.control("linksscreen_link 0") == remote)
  host.dismiss()
  assert(host.rgb(56, 61) == phasePixel)
  route(false, a, b, c)

  host.select_manifest("map-reload", "restart-animation")
  host.key("Ctrl+F5", false)
  assert(not host.modal() and host.control("panel") ~= panel and host.caption("toggle") == "Disconnect")
  assert(host.rgb(56, 61) == 0x14283c, "Reload did not restart the route phase")
  assert(host.control("linksscreen_link 0") == remote and host.silent())
  route(false, a, b, c)
  return nil
end

local function reload_account_poll()
  click("okbutton 0 0 127.0.0.1")
  host.tick(101)
  host.tick(101)
  click("worldmap_smallmap")
  host.tick(100)
  host.tick(2000)
  host.select_manifest("map-reload", "poll-paused")
  host.key("F5", false)
  local accepted = host.diagnostic()
  assert(not host.modal() and accepted == "", accepted)
  local surface = host.control("worldmap_largemap")

  host.select_manifest("map-reload", "poll-invalid")
  host.key("F5", false)
  local rejected = host.diagnostic()
  assert(host.modal() and host.contains(rejected, "View poll policy must return a boolean"), rejected)
  assert(host.control("worldmap_largemap") == surface)
  host.dismiss()
  host.tick(2800)
  assert(not host.modal() and host.diagnostic() == "")
  host.tick(300)
  local due = host.diagnostic()
  assert(host.modal() and host.contains(due, "View poll policy must return a boolean"), due)
  assert(host.control("worldmap_largemap") == surface)
  return nil
end

local function reload_reference_emphasis()
  click("worldmap_smallmap")
  host.expect_cue("sounds/close.wav", 25)
  local saved = "worldmap " .. host.hop(false, 1)
  local temporary = "worldmaptempcon 0"
  local green, orange, white = 0x00ff00, 0xff7f00, 0xffffff
  local function color(marker)
    return host.rgb(host.bounds(marker, "x") + 1, host.bounds(marker, "y") + 1)
  end
  assert(color(saved) == green and color(temporary) == green, "Bundled map did not emphasize both sources")

  local function reload(manifest)
    host.select_manifest("map-reload", manifest)
    host.key("F5", false)
    local accepted = host.diagnostic()
    assert(not host.modal() and accepted == "", accepted)
  end
  reload("mission-emphasis")
  assert(color(saved) == orange and color(temporary) == green, "Replacement emphasized mail links")
  local saved_control, temporary_control = host.control(saved), host.control(temporary)
  host.swap_reference_links()
  host.tick(1)
  assert(color(saved) == green and color(temporary) == white, "Live map did not track which source linked each host")
  assert(host.control(saved) == saved_control and host.control(temporary) == temporary_control)

  reload("legacy-emphasis")
  assert(color(saved) == green and color(temporary) == green, "Combined reference binding changed")
  return nil
end

local function reload_account_level()
  click("worldmap_smallmap")
  host.expect_cue("sounds/close.wav", 25)
  local marker = "worldmap " .. host.hop(false, 1)
  local function has_outline()
    local x, y = host.bounds(marker, "x"), host.bounds(marker, "y")
    return host.rgb(x - 2, y - 2) == 0xffffff
  end
  assert(not has_outline(), "Bundled policy did not select level zero")

  host.select_manifest("map-reload", "select-account-level")
  host.key("F5", false)
  local accepted = host.diagnostic()
  assert(not host.modal() and accepted == "", accepted)
  assert(has_outline(), "Replacement account level did not select the solid outline")
  local retained = host.control(marker)

  host.select_manifest("map-reload", "bad-account-level")
  host.key("F5", false)
  local rejected = host.diagnostic()
  assert(host.modal() and host.contains(rejected, "must select a matched level or zero"), rejected)
  assert(host.control(marker) == retained)
  host.dismiss()
  assert(has_outline(), "Rejected policy replaced the accepted outline")
  return nil
end

local function reload_motion()
  click("worldmap_smallmap")
  host.expect_cue("sounds/close.wav", 25)
  click("worldmap_zoomin")
  local surface = "worldmap_largemap"
  local marker = "worldmaptempcon 0"
  local function x()
    return host.bounds(marker, "x")
  end
  host.point(1001, 309, false)
  local zoomed = x()
  host.tick(21)
  assert(x() == zoomed, "Default motion moved a paused map")

  host.speed(1)
  host.tick(21)
  local panned = x()
  assert(panned < zoomed, "Resuming did not pan toward the right edge")

  host.select_manifest("map-reload", "bad-motion")
  local original = host.control(surface)
  host.key("F5", false)
  local rejected = host.diagnostic()
  assert(host.modal() and host.contains(rejected, "requires a pointer for panning"), rejected)
  assert(host.control(surface) == original and x() == panned)
  host.dismiss()

  host.select_manifest("map-reload", "motion")
  host.key("F5", false)
  local accepted = host.diagnostic()
  assert(not host.modal() and accepted == "", accepted)
  assert(host.control(surface) ~= original and x() == panned, "Reload lost the camera")
  host.point(1001, 309, false)
  host.tick(21)
  assert(x() == panned, "Replacement did not suppress running pan")

  host.speed(0)
  host.tick(21)
  assert(x() < panned, "Replacement did not pan while paused")
  return nil
end

local function reload_pan()
  click("worldmap_smallmap")
  host.expect_cue("sounds/close.wav", 25)
  click("worldmap_zoomin")
  local marker = "worldmaptempcon 0"
  local function x()
    return host.bounds(marker, "x")
  end
  host.point(1001, 309, false)
  local zoomed = x()
  host.speed(1)
  host.tick(21)
  local panned = x()
  assert(panned < zoomed, "Bundled pan did not scroll at the right edge")

  host.select_manifest("map-reload", "reverse-pan")
  host.key("F5", false)
  local accepted = host.diagnostic()
  assert(not host.modal() and accepted == "" and x() == panned, accepted)
  host.tick(1)
  assert(x() == panned, "Reload reset the pan cadence")
  host.tick(21)
  local reversed = x()
  assert(reversed > panned, "Replacement did not reverse the direction of pan")

  host.select_manifest("map-reload", "bad-pan")
  local retained = host.control(marker)
  host.key("F5", false)
  local rejected = host.diagnostic()
  assert(host.modal() and host.contains(rejected, "scroll delta is outside the supported range"), rejected)
  assert(host.control(marker) == retained and x() == reversed)
  host.dismiss()
  host.point(1001, 309, false)
  host.tick(21)
  assert(x() > reversed, "Rejected reload retired the previous pan rule")
  return nil
end

local function reload_order()
  local function markers(...)
    for index, address in ipairs({ ... }) do
      assert(host.caption("worldmaptempcon " .. (index - 1)) == address,
        "Unexpected presentation order at marker " .. index)
    end
    assert(not host.exists("worldmaptempcon " .. select("#", ...)))
  end

  local first_hop, last_hop = host.hop(false, 1), host.hop(false, 2)
  local first_link, last_link = host.link(1), host.link(5)
  click("worldmap_smallmap")
  host.expect_cue("sounds/close.wav", 25)
  assert(host.exists("worldmap " .. first_hop))
  markers(last_hop)

  host.select_manifest("map-reload", "observe-order")
  host.key("F5", false)
  local accepted = host.diagnostic()
  assert(not host.modal() and accepted == "", accepted)
  markers(first_hop, last_hop, first_link, last_link)

  host.select_manifest("map-reload", "reverse-order")
  host.key("F5", false)
  accepted = host.diagnostic()
  assert(not host.modal() and accepted == "", accepted)
  markers(first_hop, last_hop, last_link, first_link)
  local retained = host.control("worldmaptempcon 2")

  host.select_manifest("map-reload", "bad-order")
  host.key("F5", false)
  local rejected = host.diagnostic()
  assert(host.modal() and host.contains(rejected, "Invalid or duplicate map location"), rejected)
  markers(first_hop, last_hop, last_link, first_link)
  assert(host.control("worldmaptempcon 2") == retained)
  return nil
end

local function reload_marker_order()
  local a, b, c = host.hop(false, 0), host.hop(false, 1), host.hop(false, 2)
  local permanent, temporary = "worldmap " .. b, "worldmaptempcon 0"
  click("worldmap_smallmap")
  host.expect_cue("sounds/close.wav", 25)
  host.point_at(permanent)
  assert(host.selection() == temporary, "Bundled order must give the temporary marker priority")

  host.select_manifest("map-reload", "reverse-markers")
  host.key("F5", false)
  local accepted = host.diagnostic()
  assert(not host.modal() and accepted == "", accepted)
  host.point_at(permanent)
  assert(host.selection() == permanent, "Replacement did not change overlap priority")
  local saved_control, hop_control = host.control(permanent), host.control(temporary)

  host.select_manifest("map-reload", "bad-markers")
  host.key("F5", false)
  local rejected = host.diagnostic()
  assert(host.modal() and host.contains(rejected, "Duplicate expanded map marker registration"), rejected)
  host.dismiss()
  host.point_at(temporary)
  assert(host.selection() == permanent)
  assert(host.control(permanent) == saved_control and host.control(temporary) == hop_control)

  host.offline()
  host.tick(1)
  click(temporary)
  route(false, a, c)
  assert(host.control(permanent) == saved_control and host.control(temporary) == hop_control)
  return nil
end

local function reload_route_edit()
  local a, b, c = host.hop(false, 0), host.hop(false, 1), host.hop(false, 2)
  local permanent, temporary = "worldmap " .. b, "worldmaptempcon 0"
  click("worldmap_smallmap")
  host.expect_cue("sounds/close.wav", 25)
  local connection = host.control("worldmap_connect")
  assert(host.caption("worldmap_connect") == "Disconnect")
  click("worldmap_saveconnection")
  route(true, a, b, c)
  click("worldmap_loadconnection")
  host.tick(4000)
  assert(not host.modal() and host.silent())
  route(false, a, b, c)

  host.offline()
  host.tick(1)
  assert(host.caption("worldmap_connect") == "Connect" and host.control("worldmap_connect") == connection)
  click(permanent)
  host.expect_cue("sounds/addlink.wav", 25)
  route(false, a, c)
  click(permanent)
  host.expect_cue("sounds/addlink.wav", 25)
  route(false, a, c, b)
  click("worldmap_cancel")
  route(false, a)
  assert(not host.exists(temporary) and host.silent())
  click("worldmap_loadconnection")
  route(false, a, b, c)
  assert(host.silent())

  host.select_manifest("map-reload", "reverse-load")
  host.key("F5", false)
  local accepted = host.diagnostic()
  assert(not host.modal() and accepted == "", accepted)
  local saved_control, hop_control = host.control(permanent), host.control(temporary)
  click("worldmap_loadconnection")
  route(false, a, c, b)
  route(true, a, b, c)
  assert(host.control(permanent) == saved_control and host.control(temporary) == hop_control and host.silent())

  host.select_manifest("map-reload", "bad-route-edit")
  host.key("F5", false)
  accepted = host.diagnostic()
  assert(not host.modal() and accepted == "", accepted)
  saved_control, hop_control = host.control(permanent), host.control(temporary)
  click(permanent)
  local rejected = host.diagnostic()
  assert(host.modal() and host.contains(rejected, "Invalid session fields or references"), rejected)
  route(false, a, c, b)
  route(true, a, b, c)
  assert(host.control(permanent) == saved_control and host.control(temporary) == hop_control and host.silent())
  return nil
end

local function reload_zoom()
  click("okbutton 0 0 127.0.0.1")
  host.tick(101)
  host.tick(101)
  click("worldmap_smallmap")
  host.expect_cue("sounds/close.wav", 25)
  local marker = "worldmap " .. host.hop(false, 1)
  local slider, surface = "worldmap_zoom", "worldmap_largemap"
  local left, top = host.bounds(slider, "x"), host.bounds(slider, "y")
  local function slider_pixel(dx, dy)
    return host.rgb(left + dx, top + dy)
  end
  assert(slider_pixel(1, 0) == 0x0000b2 and slider_pixel(2, 0) == 0x0000b2)
  assert(slider_pixel(0, 5) == 0x518ad7 and slider_pixel(0, 6) ~= 0x518ad7)
  assert(slider_pixel(49, 9) == 0x518ad7 and slider_pixel(49, 10) ~= 0x518ad7)
  local function x()
    return host.bounds(marker, "x")
  end
  local initial = x()
  click("worldmap_zoomin")
  assert(x() < initial, "Zoom-in did not move the marker away from center")
  click("worldmap_zoomout")
  assert(x() == initial, "Opposite zoom steps did not restore the marker")

  host.point(host.bounds(slider, "x") + host.bounds(slider, "w") // 2,
    host.bounds(slider, "y") + 1, true)
  local zoomed = x()
  local expected = 23 + math.floor(978 * (0.5 + 2.5 * (200 / 594 - 0.5))) - 3
  assert(zoomed == expected, "Slider midpoint did not select 2.5x zoom")
  assert(slider_pixel(24, 0) == 0x0000b2 and slider_pixel(25, 0) == 0x0000b2)
  assert(slider_pixel(23, 0) ~= 0x0000b2 and slider_pixel(26, 0) ~= 0x0000b2)

  host.select_manifest("map-reload", "custom-slider")
  host.key("F5", false)
  local paint_error = host.diagnostic()
  assert(not host.modal() and paint_error == "", paint_error)
  assert(x() == zoomed and slider_pixel(0, 0) == 0xff00aa, "Reload lost the camera or ignored the new slider")

  host.select_manifest("map-reload", "bad-slider")
  host.key("F5", false)
  paint_error = host.diagnostic()
  assert(not host.modal() and paint_error == "", paint_error)
  click("worldmap_zoomin")
  paint_error = host.diagnostic()
  assert(host.modal() and host.contains(paint_error, "View value outside supported range"), paint_error)
  assert(host.caption("msgbox_title") == "Action failed", "Bundled map feedback changed")
  host.dismiss()
  assert(x() == zoomed and slider_pixel(0, 0) == 0xff00aa, "Rejected slider paint changed the camera or drawing")

  host.select_manifest("map-reload", "missing-zoom")
  local original = host.control(surface)
  host.key("F5", false)
  local rejected = host.diagnostic()
  assert(host.modal() and host.contains(rejected, "declared export 'select'"), rejected)
  assert(host.control(surface) == original and x() == zoomed)
  host.dismiss()

  host.select_manifest("map-reload", "map-zoom")
  host.key("F5", false)
  local accepted = host.diagnostic()
  assert(not host.modal() and accepted == "", accepted)
  assert(host.control(surface) ~= original and x() == zoomed, "Reload lost the camera")
  click("worldmap_zoomout")
  assert(x() == zoomed, "A nil zoom proposal changed the camera")
  click("worldmap_zoomin")
  assert(x() == initial, "Replacement did not select 1x zoom")

  assert(host.bounds("worldmap 127.0.0.1", "x") < 0, "Expected an offscreen registered marker")
  local live_surface = host.control(surface)
  local live_marker = host.control(marker)
  local live_remote = host.control("linksscreen_link 0")
  host.select_manifest("map-reload", "incomplete-failure")
  host.key("F5", false)
  rejected = host.diagnostic()
  assert(host.modal() and host.contains(rejected, "Incomplete expanded map failure feedback"), rejected)
  assert(host.control(surface) == live_surface and host.control(marker) == live_marker and x() == initial)
  assert(host.control("linksscreen_link 0") == live_remote)
  host.dismiss()
  click("worldmap_zoomin")
  assert(not host.modal() and x() == initial, "Rejected reload changed the working zoom policy")

  host.select_manifest("map-reload", "custom-failure")
  host.key("F5", false)
  accepted = host.diagnostic()
  assert(not host.modal() and accepted == "", accepted)
  local retained = host.control(marker)
  click("worldmap_zoomin")
  rejected = host.diagnostic()
  assert(host.modal() and host.contains(rejected, "must return a number or nil"), rejected)
  assert(host.caption("msgbox_title") == "Map action rejected", "The selected provider's catalog was ignored")
  assert(host.control(marker) == retained and x() == initial)
  return nil
end

local function reload_camera()
  click("worldmap_smallmap")
  host.expect_cue("sounds/close.wav", 25)
  local slider, marker = "worldmap_zoom", "worldmap " .. host.hop(false, 1)
  local left, top = host.bounds(slider, "x"), host.bounds(slider, "y")
  local function x()
    return host.bounds(marker, "x")
  end
  local function expected(zoom, world_width)
    return 23 + math.floor(978 * (0.5 + zoom * (200 / world_width - 0.5))) - 3
  end
  host.point(left + 25, top + 1, true)
  assert(x() == expected(2.5, 594))

  host.select_manifest("map-reload", "limited-camera")
  host.key("F5", false)
  local accepted = host.diagnostic()
  assert(not host.modal() and accepted == "", accepted)
  assert(x() == expected(2.0, 640), "Reload did not apply the extent and zoom ceiling")
  assert(host.rgb(left + 47, top) == 0x0000b2, "Slider did not use the replacement ceiling")
  click("worldmap_zoomin")
  assert(x() == expected(2.0, 640), "Zoom step exceeded the replacement ceiling")
  host.point(left, top + 1, true)
  assert(x() == expected(1.5, 640), "Slider did not apply the replacement floor")
  assert(host.rgb(left + 1, top) == 0x0000b2)
  host.point(left + 25, top + 1, true)
  assert(x() == expected(1.75, 640) and host.rgb(left + 24, top) == 0x0000b2)
  local retained = host.control(marker)

  for _, invalid in ipairs({
    {"camera-too-small", "outside virtual coordinates"},
    {"camera-too-large", "Image dimensions require"},
  }) do
    host.select_manifest("map-reload", invalid[1])
    host.key("F5", false)
    local rejected = host.diagnostic()
    assert(host.modal() and host.contains(rejected, invalid[2]), rejected)
    assert(host.control(marker) == retained and x() == expected(1.75, 640))
    host.dismiss()
  end
  return nil
end

local function reload_layers()
  click("worldmap_smallmap")
  host.expect_cue("sounds/close.wav", 25)
  local surface = "worldmap_largemap"
  local marker = "worldmap " .. host.hop(false, 1)
  local x, y = host.bounds(marker, "x"), host.bounds(marker, "y")
  local background = host.rgb(800, 400)
  local original = host.rgb(x, y)
  assert(original == 0xff7f00 or original == 0x00ff00, "Default map drew over its location marker")

  host.select_manifest("map-reload", "surface-over-markers")
  host.key("F5", false)
  local accepted = host.diagnostic()
  assert(not host.modal() and accepted == "", accepted)
  assert(host.rgb(x, y) == background, "Replacement surface did not cover the marker")
  local replacement = host.control(surface)

  host.select_manifest("map-reload", "duplicate-layer")
  host.key("F5", false)
  local rejected = host.diagnostic()
  assert(host.modal() and host.contains(rejected, "Unknown or repeated expanded map draw layer"), rejected)
  assert(host.control(surface) == replacement)
  host.dismiss()
  assert(host.rgb(x, y) == background, "Rejected reload changed the draw order")

  host.select_manifest("map-reload", "original")
  host.key("F5", false)
  accepted = host.diagnostic()
  assert(not host.modal() and accepted == "", accepted)
  assert(host.rgb(x, y) == original, "Default draw order did not return")
  return nil
end

local function reload_surface()
  click("worldmap_smallmap")
  host.expect_cue("sounds/close.wav", 25)
  click("worldmap_zoomin")
  local surface, marker = "worldmap_largemap", "worldmap " .. host.hop(false, 1)
  local left, top = host.bounds(surface, "x"), host.bounds(surface, "y")
  local zoomed = host.bounds(marker, "x")
  local function pixel(dx, dy)
    return host.rgb(left + dx, top + dy)
  end
  local image = pixel(20, 32)
  assert(pixel(0, 32) == 0x518ad7 and pixel(45, 32) == image)

  host.select_manifest("map-reload", "inset-surface")
  host.key("F5", false)
  local accepted = host.diagnostic()
  assert(not host.modal() and accepted == "", accepted)
  assert(host.bounds(marker, "x") == zoomed, "Surface reload reset zoom")
  assert(pixel(20, 32) ~= image and pixel(45, 32) == image, "Replacement image clip did not apply")
  assert(pixel(40, 32) == 0xff00aa and pixel(0, 32) ~= 0x518ad7, "Replacement border did not apply")
  local retained = host.control(surface)

  host.select_manifest("map-reload", "bad-surface-clip")
  host.key("F5", false)
  local rejected = host.diagnostic()
  assert(host.modal() and host.contains(rejected, "View value outside supported range"), rejected)
  assert(host.control(surface) == retained)
  host.dismiss()
  assert(pixel(40, 32) == 0xff00aa and pixel(20, 32) ~= image and pixel(45, 32) == image)
  return nil
end

local function reload_hover()
  click("worldmap_smallmap")
  host.expect_cue("sounds/close.wav", 25)
  local surface = "worldmap_largemap"
  local marker = "worldmap " .. host.hop(false, 1)
  local left, top = host.bounds(surface, "x"), host.bounds(surface, "y")
  local right = left + host.bounds(surface, "w")
  local bottom = top + host.bounds(surface, "h")
  local rgb_border = 0x518ad7
  host.point_at(marker)
  assert(host.selection() == marker)
  assert(host.rgb(right - 2, bottom - 2) == rgb_border,
    "Bundled hover panel did not clamp to the right and bottom edges")

  host.select_manifest("map-reload", "move-hover")
  host.key("F5", false)
  local accepted = host.diagnostic()
  assert(not host.modal() and accepted == "", accepted)
  assert(host.selection() == marker)
  assert(host.rgb(left + 10, top + 10) == rgb_border)
  assert(host.rgb(right - 2, bottom - 2) ~= rgb_border)
  local retained = host.control(marker)

  host.select_manifest("map-reload", "bad-hover")
  host.key("F5", false)
  local rejected = host.diagnostic()
  assert(host.modal() and host.contains(rejected, "hover panel origin is outside the supported range"), rejected)
  assert(host.control(marker) == retained)
  host.dismiss()
  host.point_at(marker)
  assert(host.rgb(left + 10, top + 10) == rgb_border and host.diagnostic() == "",
    "Rejected hover policy disturbed the previous panel")

  host.select_manifest("map-reload", "paint-hover")
  host.key("F5", false)
  accepted = host.diagnostic()
  assert(not host.modal() and accepted == "", accepted)
  assert(host.rgb(right - 3, bottom - 3) == 0x123456, "Replacement did not paint the hover panel")
  retained = host.control(marker)

  host.select_manifest("map-reload", "bad-hover-paint")
  host.key("F5", false)
  rejected = host.diagnostic()
  assert(host.modal() and host.contains(rejected, "View value outside supported range"), rejected)
  assert(host.control(marker) == retained)
  host.dismiss()
  host.point_at(marker)
  assert(host.rgb(right - 3, bottom - 3) == 0x123456, "Rejected paint changed the panel")
  return nil
end

local function reload_outline()
  click("worldmap_smallmap")
  host.expect_cue("sounds/close.wav", 25)

  local function reload_view(manifest)
    host.select_manifest("map-reload", manifest)
    host.key("F5", false)
    local diagnostic = host.diagnostic()
    assert(not host.modal() and diagnostic == "", diagnostic)
  end

  reload_view("outline-markers")
  local edge, inside = "worldmaptempcon 0", "worldmaptempcon 1"
  local function pixel_at(marker, dx, dy)
    return host.rgb(host.bounds(marker, "x") + dx, host.bounds(marker, "y") + dy)
  end
  assert(host.bounds(edge, "x") == 101, "Fixture marker must sit against the map edge")
  assert(pixel_at(inside, -2, -2) == 0xffffff, "Bundled outline is missing")
  assert(pixel_at(edge, 7, 1) ~= 0xffffff, "Clipped outline left a visible edge")

  reload_view("move-outline")
  assert(pixel_at(inside, -2, -2) ~= 0xffffff)
  assert(pixel_at(inside, 1, 9) == 0xff00aa and pixel_at(edge, 1, 9) == 0xff00aa,
    "Replacement bottom edge did not draw inside its clip")
  local retained = host.control(edge)

  host.select_manifest("map-reload", "bad-outline")
  host.key("F5", false)
  local rejected = host.diagnostic()
  assert(host.modal() and host.contains(rejected, "View value outside supported range"), rejected)
  assert(host.control(edge) == retained)
  host.dismiss()
  assert(pixel_at(edge, 1, 9) == 0xff00aa, "Rejected outline changed the active drawing")
  return nil
end

local function reload_labels()
  click("worldmap_smallmap")
  host.expect_cue("sounds/close.wav", 25)
  local marker = "worldmap " .. host.hop(false, 1)
  local x, y = host.bounds(marker, "x"), host.bounds(marker, "y")
  local function ink(dy)
    return host.ink(x + 35, y + dy, 70, 13, 190)
  end
  local original_above, original_below = ink(-32), ink(28)

  local function reload(manifest)
    host.select_manifest("map-reload", manifest)
    host.key("F5", false)
    local accepted = host.diagnostic()
    assert(not host.modal() and accepted == "", accepted)
  end
  reload("label-clearance-above")
  assert(ink(-32) == original_above and ink(28) > original_below, "Label did not avoid clearance above")
  reload("label-clearance-below")
  local above = ink(-32)
  assert(above > original_above and ink(28) == original_below, "Label did not avoid clearance below")
  local retained = host.control(marker)

  for _, manifest in ipairs({"bad-label-candidates", "bad-label-clearance"}) do
    host.select_manifest("map-reload", manifest)
    host.key("F5", false)
    local rejected = host.diagnostic()
    assert(host.modal() and host.contains(rejected, "View value outside supported range"), rejected)
    assert(host.control(marker) == retained)
    host.dismiss()
    assert(ink(-32) == above and ink(28) == original_below, "Rejected policy changed the active drawing")
  end
  return nil
end

local function reload_marker_actions()
  click("worldmap_smallmap")
  host.expect_cue("sounds/close.wav", 25)
  host.offline()
  host.tick(1)
  local a, b, c = host.hop(false, 0), host.hop(false, 1), host.hop(false, 2)
  local local_marker, saved, temporary = "worldmap " .. a, "worldmap " .. b, "worldmaptempcon 0"
  local function x()
    return host.bounds(saved, "x")
  end
  local original_x = x()
  click(local_marker)
  assert(x() == original_x and host.silent(), "Bundled localhost should be hover-only")

  host.point_at(saved)
  assert(host.selection() == saved)
  local retired = host.control(saved)
  host.select_manifest("map-reload", "marker-actions")
  host.key("F5", false)
  local accepted = host.diagnostic()
  assert(not host.modal() and accepted == "", accepted)
  assert(host.selection() == saved and host.control(saved) ~= retired)
  host.activate_retired(retired)
  route(false, a, b, c)
  assert(host.hop(true, 0) == "" and host.silent(), "Retired marker dispatched an action")

  host.point_at(temporary)
  assert(host.selection() == temporary)
  host.mouse(temporary, true)
  click(temporary)
  route(false, a, b, c)
  assert(host.hop(true, 0) == "" and host.silent(), "Hover-only marker dispatched an action")
  click(saved)
  route(true, a, b, c)
  route(false, a, b, c)
  assert(host.silent(), "Saving from a marker played a route edit cue")

  click(local_marker)
  local zoomed = x()
  assert(zoomed < original_x, "Replacement localhost action did not zoom")
  local retained = host.control(saved)
  host.select_manifest("map-reload", "bad-marker-action")
  host.key("F5", false)
  local rejected = host.diagnostic()
  assert(host.modal() and host.contains(rejected, "Invalid expanded map marker action"), rejected)
  assert(host.control(saved) == retained and x() == zoomed)
  host.dismiss()
  click(local_marker)
  assert(x() < zoomed, "Rejected reload changed the accepted marker action")
  return nil
end

local function reload_marker_ids()
  click("worldmap_smallmap")
  host.expect_cue("sounds/close.wav", 25)
  host.offline()
  host.tick(1)
  local a, b, c = host.hop(false, 0), host.hop(false, 1), host.hop(false, 2)
  local old_saved = "worldmap " .. b
  host.point_at(old_saved)
  assert(host.selection() == old_saved)

  host.select_manifest("map-reload", "renamed-markers")
  host.key("F5", false)
  local accepted = host.diagnostic()
  local saved, temporary = "contact:" .. b, "hop:" .. c
  assert(not host.modal() and accepted == "", accepted)
  assert(host.selection() == saved and host.exists("atlas-anchor") and host.exists(temporary))
  assert(not host.exists(old_saved) and not host.exists("worldmap " .. a) and not host.exists("worldmaptempcon 0"))

  local saved_control, temporary_control = host.control(saved), host.control(temporary)
  click(saved)
  host.expect_cue("sounds/addlink.wav", 25)
  route(false, a, c)
  assert(host.control(saved) == saved_control and host.control(temporary) == temporary_control)
  click(saved)
  host.expect_cue("sounds/addlink.wav", 25)
  route(false, a, c, b)
  assert(host.control(saved) == saved_control and host.control(temporary) == temporary_control)

  click("worldmap_close")
  host.expect_cue("sounds/close.wav", 25)
  assert(not host.exists(saved) and not host.exists(temporary) and host.exists("worldmap_smallmap"))
  click("worldmap_smallmap")
  host.expect_cue("sounds/close.wav", 25)
  assert(host.control(saved) == saved_control and host.control(temporary) == temporary_control)
  route(false, a, c, b)

  host.point_at(saved)
  for _, invalid in ipairs({
    {"duplicate-marker-id", "Invalid or duplicate expanded map marker ID"},
    {"occupied-marker-id", "Invalid or duplicate view control"},
  }) do
    host.select_manifest("map-reload", invalid[1])
    host.key("F5", false)
    local rejected = host.diagnostic()
    assert(host.modal() and host.contains(rejected, invalid[2]), rejected)
    assert(host.control(saved) == saved_control and host.control(temporary) == temporary_control)
    host.dismiss()
    route(false, a, c, b)
  end
  click(temporary)
  host.expect_cue("sounds/addlink.wav", 25)
  route(false, a, b)
  assert(not host.exists(temporary) and host.control(saved) == saved_control)
  return nil
end

local function reload_marker_geometry()
  click("worldmap_smallmap")
  host.expect_cue("sounds/close.wav", 25)
  local marker = "worldmap " .. host.hop(false, 1)
  local left = host.bounds("worldmap_largemap", "x")
  local x, y = host.bounds(marker, "x"), host.bounds(marker, "y")
  assert(x == left + 1 and host.bounds(marker, "w") == 7 and host.bounds(marker, "h") == 7)
  local color = host.rgb(x + 1, y + 2)
  host.point_at(marker)
  assert(host.selection() == marker and host.rgb(left + 5, y + 20) ~= 0x518ad7,
    "Bundled hover panel must require clearance at the edge")

  host.select_manifest("map-reload", "edge-hover")
  host.key("F5", false)
  assert(not host.modal() and host.diagnostic() == "", host.diagnostic())
  assert(host.bounds(marker, "x") == x and host.bounds(marker, "w") == 7)
  host.point_at(marker)
  assert(host.selection() == marker and host.rgb(left + 5, y + 20) == 0x518ad7,
    "Replacement hover clearance must show the panel with the original marker geometry")

  local accepted_marker = host.control(marker)
  host.select_manifest("map-reload", "invalid-hover-visibility")
  host.key("F5", false)
  local error = host.diagnostic()
  assert(host.modal() and host.contains(error, "Expanded map hover visibility must return a boolean"), error)
  assert(host.control(marker) == accepted_marker)
  host.dismiss()
  host.point_at(marker)
  assert(host.rgb(left + 5, y + 20) == 0x518ad7)

  host.select_manifest("map-reload", "wide-markers")
  host.key("F5", false)
  local accepted = host.diagnostic()
  assert(not host.modal() and accepted == "", accepted)
  assert(host.bounds(marker, "x") == left and host.bounds(marker, "y") == y)
  assert(host.bounds(marker, "w") == 13 and host.bounds(marker, "h") == 9)
  assert(host.rgb(left + 10, y + 2) == color and host.rgb(left + 11, y + 2) ~= color,
    "Replacement fill must use its own width inside the hit rectangle")

  host.point(left + 11, y + 7, false)
  assert(host.selection() == marker and host.rgb(left + 5, y + 20) == 0x518ad7,
    "Replacement hit rectangle and hover margin did not apply at the edge")
  host.point(left + 14, y + 7, false)
  assert(host.selection() ~= marker)
  local retained = host.control(marker)

  host.select_manifest("map-reload", "bad-marker-geometry")
  host.key("F5", false)
  local rejected = host.diagnostic()
  assert(host.modal() and host.contains(rejected, "View value outside supported range"), rejected)
  assert(host.control(marker) == retained)
  host.dismiss()
  assert(host.rgb(left + 10, y + 2) == color and host.bounds(marker, "w") == 13)
  return nil
end

return {
  run = run,
  reload = reload,
  reload_compact = reload_compact,
  reload_compact_feedback = reload_compact_feedback,
  reload_compact_surface = reload_compact_surface,
  reload_compact_projection = reload_compact_projection,
  reload_account_poll = reload_account_poll,
  reload_account_level = reload_account_level,
  reload_reference_emphasis = reload_reference_emphasis,
  reload_motion = reload_motion,
  reload_pan = reload_pan,
  reload_order = reload_order,
  reload_marker_order = reload_marker_order,
  reload_route_edit = reload_route_edit,
  reload_zoom = reload_zoom,
  reload_camera = reload_camera,
  reload_layers = reload_layers,
  reload_surface = reload_surface,
  reload_hover = reload_hover,
  reload_outline = reload_outline,
  reload_labels = reload_labels,
  reload_marker_geometry = reload_marker_geometry,
  reload_marker_actions = reload_marker_actions,
  reload_marker_ids = reload_marker_ids,
  alternate = alternate,
  rollback = function() return rollback(nil, "Invalid map marker order") end,
  invalidStyle = function() return rollback("invalid", "outside supported range") end,
}

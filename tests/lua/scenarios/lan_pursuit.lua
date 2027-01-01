-- SPDX-License-Identifier: GPL-3.0-or-later
local status, detail = "lan_pursuit_status", "lan_node_detail"
local following = "Administrator tracing your route"

local function click(id)
  host.mouse(id, true)
  host.mouse(id, false)
end

local function reload(name)
  host.manifest(name)
  host.key("F5", false)
  assert(host.same_pursuit() and host.lan_path() == "3,7,15" and host.lan_node() == 15)
end

local function notice_hidden()
  assert(host.bounds(status, "w") == 0 and host.caption(status) == "")
  return nil
end

local function notice_default_alert()
  assert(host.caption(status) == "Administrator on alert" and host.bounds(status, "w") > 0)
  return nil
end

local function notice_alert(development)
  notice_default_alert()
  if development then
    reload("pursuit-notices")
    assert(not host.modal() and not host.exists(status), host.diagnostic())
    assert(host.caption("pursuit_alert") == "Administrator on alert" and host.bounds("pursuit_alert", "x") == 72)
    assert(host.bounds("pursuit_following", "w") == 0 and host.bounds("pursuit_note", "w") == 0)
  end
  return nil
end

local function notice_follow(development)
  if development then
    assert(host.bounds("pursuit_alert", "w") == 0 and host.caption("pursuit_alert") == "")
    assert(host.caption("pursuit_following") == "Receiver" and host.caption("pursuit_note") == following)
    local note = host.control("pursuit_note")
    reload("bad-notice")
    assert(host.modal() and host.contains(host.diagnostic(), "Invalid LAN pursuit phase for text"))
    assert(host.control("pursuit_note") == note and host.caption("pursuit_note") == following)
    host.dismiss()
    reload("original")
    assert(not host.modal() and not host.exists("pursuit_note"))
  end
  assert(host.caption(status) == following and host.bounds(status, "w") > 0)
  return nil
end

local function notice_caught()
  assert(host.bounds(status, "w") > 0 and host.caption(status) == "Administrator reached your node")
  return nil
end

local function check_layer_order(hub)
  local id = "lansystem 7"
  local hub_x, hub_y = host.bounds(id, "x"), host.bounds(id, "y")
  local x, y = hub_x + 5, hub_y + host.bounds(id, "h") // 2
  local followed = (225 << 16) | (75 << 8) | 59
  assert(host.rgb(x, y) ~= followed and host.rgb(hub_x, hub_y + 5) == followed)
  reload("front-links")
  assert(not host.modal() and host.control(id) == hub)
  assert(host.rgb(x, y) == followed, "Reordered wire did not draw above the hub")
  assert(host.rgb(hub_x, hub_y + 5) ~= followed, "Background did not cover the reordered marker")
  reload("duplicate-layer")
  assert(host.modal() and host.contains(host.diagnostic(), "Duplicate LAN draw layer links"))
  host.dismiss()
  assert(host.control(id) == hub and host.rgb(x, y) == followed and host.rgb(hub_x, hub_y + 5) ~= followed)
end

local function check_palette(hub)
  reload("map-palette")
  assert(not host.modal(), host.diagnostic())
  local id = "lansystem 7"
  local hub_x, hub_y = host.bounds(id, "x"), host.bounds(id, "y")
  local y = hub_y + host.bounds(id, "h") // 2
  local entry_end = host.bounds("lansystem 3", "x") + host.bounds("lansystem 3", "w")
  local followed_x = (entry_end + hub_x) // 2
  local hub_end = hub_x + host.bounds(id, "w")
  local staged_x = (hub_end + host.bounds("lansystem 15", "x")) // 2
  local function colors()
    assert(host.rgb(followed_x, y) == 0xaa44cc and host.rgb(staged_x, y) == 0x44bb88)
    assert(host.rgb(hub_x, hub_y + 5) == 0xf1a049)
  end
  colors()
  reload("bad-palette")
  assert(host.modal() and host.contains(host.diagnostic(), "View value outside supported range"))
  host.dismiss()
  assert(host.control(id) == hub)
  colors()
end

local function check_wire_styles(hub)
  reload("wire-styles")
  assert(not host.modal() and host.control("lansystem 7") == hub, host.diagnostic())
  local x, y = host.bounds("lansystem 7", "x"), host.bounds("lansystem 7", "y")
  local mid = y + host.bounds("lansystem 7", "h") // 2
  local entry_end = host.bounds("lansystem 3", "x") + host.bounds("lansystem 3", "w")
  local hub_end = x + host.bounds("lansystem 7", "w")
  local followed_x = (entry_end + x) // 2
  local staged_x = (hub_end + host.bounds("lansystem 15", "x")) // 2
  assert(host.rgb(followed_x, mid) == 0x74808a and host.rgb(staged_x, mid) == 0x5cd394)
end

local function check_node_styles(hub)
  reload("preview")
  assert(not host.modal(), host.diagnostic())
  local selected, staged = "lansystem 7", "lansystem 3"
  local x, y = host.bounds(selected, "x"), host.bounds(selected, "y")
  local bottom = y + host.bounds(selected, "h") - 4
  local rx, ry = host.bounds(staged, "x"), host.bounds(staged, "y")
  local staged_fill = host.rgb(rx + 12, ry + 6)
  assert(staged_fill == host.color("ButtonHighlightedA"), "The staged node did not use the highlighted gradient")
  assert(host.rgb(x + 12, y + 6) == host.color("ButtonClickedA"), "The selected node did not use the pressed gradient")
  assert(host.rgb(x, y + 5) == 0xe14b3b and host.rgb(x + 12, bottom) ~= 0x65c8f1)

  reload("node-styles")
  assert(not host.modal() and host.control(selected) == hub, host.diagnostic())
  local function check_pixels()
    assert(host.rgb(x + 12, y + 6) == host.color("ButtonNormalA"), "Selected node did not adopt the normal gradient")
    assert(host.rgb(rx + 12, ry + 6) == staged_fill, "The staged background changed")
    assert(host.rgb(x, y + 5) == 0xf5b142 and host.rgb(x + 12, bottom) == 0x65c8f1)
  end
  check_pixels()

  reload("bad-node-styles")
  assert(host.modal() and host.contains(host.diagnostic(), "Unknown LAN ink missing-ink"))
  host.dismiss()
  assert(host.control(selected) == hub and host.bounds(selected, "x") == x)
  check_pixels()
end

local function replace_map()
  click("lansystem 7")
  host.advance(400)
  local before = host.caption(detail)
  local warning, hub = host.control(status), host.control("lansystem 7")
  assert(#before > 0 and host.caption("lan_node_preview") == "Hub")
  reload("preview")
  assert(not host.modal() and host.caption(status) == "Receiver", host.diagnostic())
  assert(host.bounds(status, "x") == 72 and host.bounds(status, "y") == 110)
  assert(host.bounds("lansystem 7", "w") == 89 and host.bounds("lansystem 7", "y") == 232)
  local current = host.caption(detail)
  assert(#current >= #before * 2 and #current <= #before * 2 + 2)
  reload("bad-area")
  assert(host.modal() and host.contains(host.diagnostic(), "Invalid LAN projection area"))
  assert(host.caption(detail) == current and host.caption(status) == "Receiver")
  assert(host.bounds("lansystem 7", "w") == 89 and host.control("lansystem 7") == hub)
  host.dismiss()
  check_layer_order(hub)
  check_palette(hub)
  check_wire_styles(hub)
  check_node_styles(hub)
  reload("original")
  assert(not host.modal() and host.control(status) == warning and host.caption(status) == following)
  assert(host.bounds(status, "x") == 54 and host.bounds("lansystem 7", "w") == 85)
  assert(#host.caption(detail) >= #before and #host.caption(detail) <= #before + 1)
end

local function replace_retraction()
  local page = host.control("messagescreen_message")
  local function live_page()
    assert(host.same_pursuit() and host.lan_node() == 15)
    assert(host.control("messagescreen_message") == page and host.bounds("lan_title", "w") > 0)
  end

  reload("route-selection")
  assert(not host.modal(), host.diagnostic())
  click("lan_cancel")
  assert(host.lan_path() == "3,7")
  local x, y = host.bounds("lansystem 3", "x"), host.bounds("lansystem 3", "y")
  assert(host.rgb(x + 12, y + 6) == host.color("ButtonClickedA"), "Retraction did not select the entry")
  live_page()
  click("lansystem 15")
  assert(host.lan_path() == "3,7,15")

  reload("bad-route-retraction")
  click("lan_cancel")
  host.advance(1)
  local diagnostic = host.diagnostic()
  assert(host.modal() and host.contains(diagnostic, "LAN view action failed"), diagnostic)
  host.dismiss()
  assert(host.lan_path() == "3,7,15")
  live_page()

  reload("route-retraction")
  assert(not host.modal(), host.diagnostic())
  click("lan_cancel")
  assert(host.lan_path() == "3" and host.bounds("lan_cancel", "w") == 0)
  live_page()
  click("lansystem 7")
  click("lansystem 15")
  reload("original")
  assert(not host.modal() and host.caption(status) == following, host.diagnostic())
end

local function retract(development)
  assert(host.pursuit() == "following" and host.caption(status) == following)
  if development then
    replace_map()
    replace_retraction()
  end
  click("lan_back")
  assert(host.lan_path() == "3,7" and host.bounds("lan_back", "w") > 0 and host.bounds("lan_cancel", "w") > 0)
  click("lan_back")
  assert(host.lan_path() == "3" and host.bounds("lan_back", "w") == 0 and host.bounds("lan_cancel", "w") == 0)
  click("lansystem 15")
  host.activate("lan_back")
  assert(host.lan_node() == 15 and host.lan_path() == "3" and host.bounds("lan_connect", "w") == 0)
  return nil
end

local function alert_timing()
  local siren = "sounds/siren.wav"
  host.admitted_tick(110)
  if not host.sensitive() then
    assert(host.pursuit() == "dormant" and not host.hud_highlighted() and host.sounds(siren, -1) == 0,
           "Replacement did not keep the main server dormant")
    return nil
  end

  assert(host.pursuit() == "alert" and host.alert_delay() > 0 and not host.has_administrator() and not host.tracing(),
         "Sensitive node did not start the alert countdown")
  assert(not host.hud_highlighted() and host.sounds(siren, -1) == 0, "The wake tick announced the alert")
  host.admitted_tick(1)
  assert(host.hud_highlighted() and host.sounds(siren, -1) == (host.quiet() and 0 or 1),
         "The first alert tick did not follow the selected sound and HUD policy")
  return nil
end

local function rejected_catch(expected)
  assert(host.pursuit() == "caught")
  local lan = host.control("hud_lanview")
  host.tick_catch()
  local diagnostic = host.diagnostic()
  assert(diagnostic ~= "", "Invalid LAN catch was accepted")
  if expected then assert(host.contains(diagnostic, expected), diagnostic) end
  assert(host.same_world() and host.connected() and host.same_pursuit(), "Rejected catch published world changes")
  assert(host.control("hud_lanview") == lan, "Rejected catch replaced the live LAN control")
  return nil
end

local function published_catch()
  host.prepare_catch()
  assert(host.preview_disconnect() and host.same_world(), "Catch preflight changed the accepted world")
  if host.monitor_due() then
    assert(host.preview_suspicious_log(), "Catch omitted the trace started by the monitor on the same tick")
  end

  assert(host.revise_route(false))
  assert(not host.try_publish_preview() and host.same_world() and host.connected(),
         "Stale catch changed the accepted world")
  assert(host.revise_route(true))
  host.tick_catch()
  assert(not host.connected() and not host.has_principal() and host.lan_node() == -1,
         "Catch did not retire the connection, principal and active node")
  assert(not host.exists("lan_overlay") and host.exists("hud_lanview") and host.pursuit_cleared(),
         "Catch did not retire the LAN view and pursuit")
  local attempt = host.custom_attempt() and "org.example.flow:lan-investigation" or "hacker-elite:npc-attempt"
  assert(host.attempt_event() == attempt, "Catch queued the wrong attempt event")
  return nil
end

return {
  notice_hidden = notice_hidden,
  notice_alert = notice_alert,
  notice_default_alert = notice_default_alert,
  notice_follow = notice_follow,
  notice_caught = notice_caught,
  retract = retract,
  alert_timing = alert_timing,
  published_catch = published_catch,
  rejected_consequences = function() return rejected_catch("LAN catch omitted a required consequence") end,
  rejected_attempt = function() return rejected_catch("Event does not register an NPC attempt effect") end,
  rejected_catch = function() return rejected_catch() end,
  rejected_sequence = function() return rejected_catch("Invalid connected pursuit phase") end,
}

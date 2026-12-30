-- SPDX-License-Identifier: GPL-3.0-or-later
local title, subtitle, body = "messagescreen_maintitle", "messagescreen_subtitle", "messagescreen_message"
local preview, detail = "lan_node_preview", "lan_node_detail"
local router = "External router"
local message = "Router connection established. Internal services require separate access."

local function partial(id, full)
  local text = host.caption(id)
  assert(#text > 0 and #text < #full and string.sub(full, 1, #text) == text, text)
  return text
end

local function reload(name)
  host.manifest(name)
  host.key("F5", false)
end

local function replace_status(full, hub)
  local saved, identity, path = host.record(), host.control(body), host.lan_path()
  local before = partial(body, full)
  reload("router")
  assert(host.bounds(body, "x") == 72 and host.caption(subtitle) == "Internal hub", host.diagnostic())
  local current = partial(body, full)
  if hub then
    assert(#current > #before * 1.9 and #current < #before * 2.1)
  else
    assert(#current >= #before and #current <= #before + 1)
  end
  reload("bad-router")
  assert(host.modal() and host.contains(host.diagnostic(), "Expected a static label"))
  assert(not host.exists("gap") and host.caption(body) == current and host.bounds(body, "x") == 72)
  host.dismiss()
  reload("original")
  assert(host.bounds(body, "x") == 54 and host.caption(subtitle) == (hub and "Internal hub" or router))
  assert(host.control(body) == identity and host.record() == saved and host.lan_path() == path)
  local restored = partial(body, full)
  assert(not host.authorized() and #restored >= #before and #restored <= #before + 1)
end

local function replace_open_status()
  local extra_body, note = "fixture_hub_body", "fixture_hub_note"
  local full = "Hub connection established. Incoming and outgoing links are active."
  local saved, identity, path = host.record(), host.control(body), host.lan_path()
  reload("hub-open")
  assert(not host.modal() and host.caption(subtitle) == router and host.bounds(extra_body, "x") == 72,
         host.diagnostic())
  assert(host.bounds(body, "w") == 0 and host.control(body) == identity)
  local first, second = partial(extra_body, full), partial(note, full)
  assert(#first > #second and host.lan_node() == 7 and host.lan_path() == path and not host.authorized())
  local alternate = host.control(extra_body)

  for _, failure in ipairs({
    {"bad-hub-open", "Invalid LAN status preflight selection"},
    {"bad-hub-region", "Expected a static label for fixture_bad_region"},
  }) do
    reload(failure[1])
    assert(host.modal() and host.contains(host.diagnostic(), failure[2]))
    assert(host.control(extra_body) == alternate and host.caption(extra_body) == first)
    assert(host.caption(note) == second and not host.exists("fixture_bad_region"))
    assert(host.lan_node() == 7 and host.lan_path() == path and host.record() == saved)
    host.dismiss()
  end

  reload("original")
  assert(host.caption(subtitle) == "Internal hub" and host.bounds(body, "x") == 54 and not host.modal())
  assert(host.control(body) == identity and not host.exists(extra_body) and not host.exists(note))
  assert(host.lan_node() == 7 and host.lan_path() == path and host.record() == saved)
end

local function open()
  return host.bounds("lan_title", "w") > 0
end

local function connect(id)
  host.click("lansystem " .. id)
  host.click("lan_connect")
end

local router_detail = "A router provides an entry point to the network."
local hub_detail = "Use discovered links to reach neighboring systems."

local function replace_preview(full_size)
  local path, active, saved = host.lan_path(), host.lan_node(), host.record()
  local scale = host.control("lan_scale")
  local label, node = host.control(detail), host.control("lansystem 7")
  local x, y = host.bounds("lansystem 7", "x"), host.bounds("lansystem 7", "y")
  local before = partial(detail, hub_detail)
  reload("preview-conflict")
  assert(host.modal() and host.contains(host.diagnostic(), "LAN control identity conflicts"))
  assert(host.exists(preview) and not host.exists("inspection_title") and not host.exists("lan_join"))
  assert(host.control(detail) == label and host.caption(detail) == before)
  host.dismiss()

  reload("preview-regions")
  local heading, note = "inspection_title", "inspection_note"
  assert(not host.exists(preview) and host.bounds(note, "x") == 64)
  local second = partial(note, hub_detail)
  assert(#second >= #before and #second <= #before + 1)
  assert(host.caption(heading) == "Receiver" and host.bounds(detail, "x") == 64, host.diagnostic())
  assert(host.caption("lansystem 7") == "Terminal" and host.caption("lansystem 31") == "Unknown")
  assert(host.bounds("lan_title", "x") == 68 and host.bounds("lan_scale", "x") == (full_size and 342 or 330))
  assert(host.bounds("lan_overlay", "x") == 58 and host.bounds("lan_overlay", "h") == (full_size and 420 or 386))
  assert(not host.exists("lan_connect") and not host.exists("lan_pan_up") and not host.exists("lan_pan_down"))
  assert((host.bounds("lan_join", "w") > 0) == (not full_size))
  assert((host.bounds("lan_pan_left", "w") > 0) == full_size)
  local shifted = x + (full_size and 14 or 10)
  assert(host.bounds("lansystem 7", "x") == shifted and host.bounds("lansystem 7", "y") == y + 2)
  assert(host.bounds("lansystem 7", "w") == (full_size and 88 or 89))
  local current = partial(detail, hub_detail)
  assert(#current >= #before * 2 and #current <= #before * 2 + 2)

  reload("bad-preview")
  assert(host.modal() and host.contains(host.diagnostic(), "Missing LAN region node"))
  assert(not host.exists("gap") and host.caption(detail) == current and host.bounds(heading, "x") == 64 and host.caption(note) == second)
  host.dismiss()
  assert(host.control("lan_scale") == scale and host.bounds("lan_title", "x") == 68)
  if full_size then
    host.click("lan_pan_left")
    assert(host.bounds("lansystem 7", "x") == shifted + 25 and host.lan_path() == path)
    host.click("lan_pan_right")
    assert(host.caption(note) == second and host.caption(detail) == current)
  end
  host.frames(1)
  local later = partial(note, hub_detail)
  assert(#later > #second and #host.caption(detail) > #current)
  reload("original")
  assert(not host.exists(heading) and not host.exists(note))
  assert(host.control("lan_scale") == scale and host.bounds("lan_scale", "x") == 355)
  assert(not host.exists("lan_join") and host.exists("lan_connect") and host.exists("lan_pan_up"))
  assert(host.caption(preview) == "Hub" and host.bounds(detail, "x") == 54)
  assert(host.caption("lansystem 7") == "Hub" and host.caption("lansystem 31") == "Unknown")
  local restored = partial(detail, hub_detail)
  assert(#restored >= #later and #restored <= #later + 1)
  assert(open() and host.control(detail) == label and host.control("lansystem 7") == node)
  assert(host.bounds("lansystem 7", "x") == x and host.bounds("lansystem 7", "y") == y)
  assert(host.lan_path() == path and host.lan_node() == active and host.record() == saved)
end

local function node_bounds(id)
  local control = "lansystem " .. id
  return {x = host.bounds(control, "x"), y = host.bounds(control, "y"),
          w = host.bounds(control, "w"), h = host.bounds(control, "h")}
end

local function anchored_wires(line, partial_ink)
  local router, hub = node_bounds(3), node_bounds(7)
  local legacy, unknown, neighbor = node_bounds(20), node_bounds(31), node_bounds(17)
  local gap = (router.x + router.w + hub.x) // 2
  assert(router.y == hub.y and router.x + router.w < hub.x)
  assert(host.rgb(gap, router.y) == line and host.rgb(gap, router.y + router.h // 2) ~= line)
  assert(host.rgb(router.x + router.w // 4, router.y + router.h + 1) == partial_ink)
  assert(host.rgb(unknown.x + unknown.w, unknown.y - 1) == partial_ink)
  assert(host.rgb(router.x + router.w // 2, router.y + router.h + 16) ~= partial_ink)
  assert(host.rgb(hub.x + hub.w, hub.y + hub.h + 1) ~= partial_ink)
  assert(host.rgb(legacy.x + legacy.w // 2, legacy.y + legacy.h + 1) == partial_ink)
  assert(host.rgb(legacy.x + legacy.w // 2, legacy.y + legacy.h + 16) ~= partial_ink)
  assert(host.rgb(legacy.x + legacy.w, (legacy.y + legacy.h + unknown.y) // 2) == line)
  assert(host.rgb(legacy.x + legacy.w // 2, unknown.y - 1) == partial_ink)
  assert(host.rgb(neighbor.x + neighbor.w, neighbor.y + neighbor.h + 1) ~= partial_ink)
end

local function replace_wires()
  anchored_wires(0x7b949f, 0x74808a)
  local identity = host.control("lansystem 3")
  reload("wire-styles")
  assert(not host.modal() and host.control("lansystem 3") == identity, host.diagnostic())
  anchored_wires(0x7b949f, 0xf5b142)
  local router = node_bounds(3)
  assert(host.rgb(router.x + router.w + 1, router.y - 1) == 0x65c8f1)
  reload("bad-wire-styles")
  assert(host.modal() and host.contains(host.diagnostic(), "Invalid LAN wire style case"))
  host.dismiss()
  anchored_wires(0x7b949f, 0xf5b142)
end

local function replace_framing()
  local path, node, saved = host.lan_path(), host.lan_node(), host.record()
  local neighbor = "lansystem 17"
  local identity = host.control(neighbor)
  reload("preview")
  assert(not host.modal(), host.diagnostic())
  local original_y = host.bounds(neighbor, "y")
  reload("discovered-frame")
  assert(not host.modal() and host.control(neighbor) == identity, host.diagnostic())
  local fitted_y = host.bounds(neighbor, "y")
  assert(fitted_y == 127 + 242 - 31 and fitted_y > original_y,
    "The hidden outlier still contributed to the fitted map")
  assert(node_bounds(51).w == 0)

  reload("duplicate-frame")
  assert(host.modal() and host.contains(host.diagnostic(), "Duplicate LAN framing policy"), host.diagnostic())
  host.dismiss()
  assert(host.control(neighbor) == identity and host.bounds(neighbor, "y") == fitted_y)
  assert(node_bounds(51).w == 0 and host.lan_path() == path and host.lan_node() == node and host.record() == saved)
  reload("original")
  assert(not host.modal(), host.diagnostic())
end

local function zoom()
  replace_framing()
  local path, saved = host.lan_path(), host.record()
  local router, hub = "lansystem 3", "lansystem 7"
  local button = host.control(router)
  replace_wires()
  reload("map-palette")
  assert(not host.modal() and host.control(router) == button, host.diagnostic())
  local x, y = host.bounds(router, "x"), host.bounds(router, "y")
  local w, h = host.bounds(router, "w"), host.bounds(router, "h")
  local gap = (x + w + host.bounds(hub, "x")) // 2
  assert(host.rgb(gap, y) == 0x3cb4d2 and host.rgb(x + w // 4, y + h + 1) == 0xcc8844)
  assert(host.bounds("lansystem 49", "w") == 0 and host.lan_path() == path)
  reload("original")
  assert(not host.modal() and host.record() == saved and host.control(router) == button)
  assert(host.caption("lan_scale") == "Full size" and host.bounds("lan_pan_right", "w") == 0)
  host.click("lan_scale")
  assert(host.caption("lan_scale") == "Fit map" and host.bounds("lan_pan_right", "w") > 0)
  return nil
end

local function panned()
  assert(host.caption(preview) == "Hub" and host.lan_path() == "3", "Clipped node was not inspected")
  host.click("lansystem 20")
  assert(host.caption(preview) == "Hub" and host.lan_path() == "3")
  host.frames(4)
  local prefix = partial(detail, hub_detail)
  host.click("lan_pan_down")
  assert(host.caption(detail) == prefix)
  host.frames(1)
  assert(#partial(detail, hub_detail) > #prefix)
  replace_preview(true)
  return nil
end

local function remap()
  reload("preview")
  assert(not host.modal() and host.bounds("lan_overlay", "x") == 58, host.diagnostic())
  return nil
end

local function replace_opening()
  local path, node, record = host.lan_path(), host.lan_node(), host.record()
  local function unchanged()
    assert(host.lan_path() == path and host.lan_node() == node and host.record() == record)
  end

  reload("bad-map-opening")
  host.click("lan_title")
  local page = host.control(body)
  host.click("hud_lanview")
  assert(not open() and host.control(body) == page and host.bounds(body, "w") > 0)
  assert(host.contains(host.diagnostic(), "Fixture rejected opening"))
  unchanged()

  -- Reopen the closed overlay through its active page, then replace the map itself.
  reload("original")
  host.click("hud_lanview")
  assert(open() and host.caption(preview) == "Hub", host.diagnostic())
  reload("map-opening")
  host.click("lan_title")
  host.click("hud_lanview")
  assert(open() and host.caption(preview) == "Receiver", host.diagnostic())
  assert(host.bounds("lansystem 3", "w") == 88 and host.bounds("lan_join", "w") == 0)
  assert(host.bounds("lansystem 3", "x") == 72 + (399 - 89) // 2)
  host.frames(2)
  partial(detail, router_detail)
  unchanged()

  reload("original")
  host.click("lan_title")
  host.click("hud_lanview")
  assert(open() and host.caption(preview) == "Hub")
  unchanged()
end

local function replace_viewport()
  local path, node, record = host.lan_path(), host.lan_node(), host.record()
  local scale, router = "lan_scale", "lansystem 3"
  local button = host.control(scale)
  reload("map-viewport")
  assert(not host.modal(), host.diagnostic())
  host.click(scale)
  assert(host.caption(scale) == "Full size")
  local fitted = node_bounds(3)

  reload("bad-map-viewport")
  host.click(scale)
  host.advance(1)
  local diagnostic = host.diagnostic()
  assert(host.modal() and host.contains(diagnostic, "LAN view action failed"), diagnostic)
  host.dismiss()
  assert(host.caption(scale) == "Full size" and host.bounds(router, "x") == fitted.x)
  assert(host.bounds(router, "y") == fitted.y and host.bounds(router, "w") == fitted.w)
  assert(host.control(scale) == button and host.lan_path() == path)

  reload("map-viewport")
  host.click(scale)
  assert(host.caption(scale) == "Fit map")
  local centered = node_bounds(3)
  assert(centered.x == 72 + (399 - 89) // 2)
  assert(centered.y == 129 + (243 - 31) // 2)
  host.click("lan_pan_right")
  local moved = node_bounds(3)
  assert(moved.x == centered.x - 37 and moved.y == centered.y - 19)
  reload("map-viewport")
  assert(host.bounds(router, "x") == moved.x and host.bounds(router, "y") == moved.y)
  assert(host.control(scale) == button and host.lan_path() == path and host.lan_node() == node)
  assert(host.record() == record)

  reload("original")
  host.click("lan_title")
  host.click("hud_lanview")
  assert(open() and host.caption(preview) == "Hub")
end

local function reopen()
  host.click("lansystem 3")
  host.frames(2)
  partial(detail, router_detail)
  host.click("lansystem 7")
  assert(host.caption(preview) == "Receiver" and host.caption(detail) == "")
  assert(host.lan_path() == "3", "Full-size inspection staged a reachable hop")
  reload("original")
  assert(host.caption(preview) == "Hub" and host.bounds("lan_connect", "w") == 0,
         "Inspecting the hub changed the selected destination")
  connect(7)
  assert(host.lan_node() == 7 and not open())
  host.click("hud_lanview")
  assert(host.caption("lan_scale") == "Fit map")
  replace_opening()
  replace_viewport()
  return nil
end

local function fit()
  host.click("lan_scale")
  assert(host.caption("lan_scale") == "Full size" and host.bounds("lan_pan_right", "w") == 0)
  return nil
end

local function conflicting_control()
  local original = host.control("lan_connect")
  host.reserve("lan_join")
  local other = host.control("lan_join")
  reload("preview")
  assert(host.modal() and host.contains(host.diagnostic(), "LAN control identity conflicts"))
  assert(host.control("lan_join") == other and not host.exists("lan_retry"))
  assert(host.control("lan_connect") == original and host.caption("lan_back") == "Back")
  host.dismiss()
  host.release("lan_join")
  return original
end

local function replace_navigation()
  assert(host.bounds("lan_back", "w") == 0 and host.bounds("lan_connect", "w") == 0)
  host.click("lansystem 7")
  host.click("lansystem 20")
  assert(host.lan_path() == "3,7,20" and host.bounds("lan_connect", "w") > 0)
  local original = conflicting_control()
  host.mouse("lan_back", true)
  assert(host.pressed("lan_back"))
  reload("preview")
  host.mouse("lan_back", false)
  assert(not host.pressed("lan_back"), "LAN button stayed pressed after F5")
  host.activate_retired(original)
  assert(open() and host.lan_node() == 3 and host.lan_path() == "3,7,20")
  assert(host.caption("lan_cancel") == "Back" and host.caption("lan_back") == "Reset")
  host.click("lan_cancel")
  assert(host.lan_path() == "3,7" and host.lan_node() == 3)
  host.click("lansystem 20")
  host.click("lan_back")
  assert(open() and host.lan_path() == "3" and host.bounds("lan_cancel", "w") == 0)
  assert(host.bounds("lan_retry", "w") > 0 and host.bounds("lan_join", "w") > 0)
  host.click("lansystem 20")
  host.frames(3)
  local shown = partial(detail, hub_detail)
  host.click("lansystem 31")
  assert(host.caption(detail) == shown, "Ignoring an unknown node restarted the preview")
  host.click("lan_retry")
  assert(host.caption(detail) == shown and host.lan_path() == "3")
  host.click("lan_join")
  assert(open() and host.lan_node() == 3 and host.lan_path() == "3")
  host.click("lansystem 7")
  local join = host.control("lan_join")
  host.mouse("lan_join", true)
  reload("original")
  host.mouse("lan_connect", false)
  host.activate_retired(join)
  host.activate_retired(original)
  assert(open() and host.lan_node() == 3 and host.lan_path() == "3,7")
  assert(not host.exists("lan_retry") and host.control("lan_connect") ~= original)
  host.click("lan_back")
  host.click("lansystem 20")
  assert(host.lan_path() == "3" and host.bounds("lan_connect", "w") > 0)
end

local function replace_connect()
  local page, record = host.control(body), host.record()
  host.click("lansystem 7")
  host.click("lansystem 20")
  assert(host.lan_path() == "3,7,20")
  reload("bad-connect-hub")
  host.click("lan_join")
  host.advance(1)
  local diagnostic = host.diagnostic()
  assert(host.modal() and host.contains(diagnostic, "LAN view action failed"), diagnostic)
  host.dismiss()
  assert(open() and host.lan_node() == 3 and host.lan_path() == "3,7,20")
  assert(host.control(body) == page and host.record() == record)

  reload("connect-hub")
  assert(not host.modal(), host.diagnostic())
  host.click("lan_join")
  assert(not open() and host.lan_node() == 7 and host.lan_path() == "3,7")
  assert(host.caption(subtitle) == "Internal hub" and host.record() == record)
  host.click("hud_lanview")
  reload("original")
  connect(3)
  assert(host.lan_node() == 3 and host.lan_path() == "3" and not open())
end

local function hubs(capture, full)
  local saved = host.record()
  host.click("hud_lanview")
  assert(open() and host.caption(preview) == "Router" and host.caption("lansystem 3") == "Router")
  assert(host.caption("lansystem 31") == "Unknown" and not host.exists("lansystem 49"))
  assert(host.caption(detail) == "")
  host.frames(4)
  partial(detail, router_detail)
  host.click("lansystem 31")
  assert(host.caption(detail) == "")
  host.frames(8)
  replace_preview(false)
  assert(host.caption(preview) == "Hub" and host.lan_path() == "3")
  replace_navigation()
  for _, id in ipairs({20, 17, 31}) do
    connect(id)
    assert(host.caption(subtitle) == router and open() and host.lan_path() == "3")
  end
  host.click("lansystem 7")
  assert(host.lan_path() == "3,7")
  host.click("lansystem 20")
  host.click("lan_back")
  host.click("lansystem 31")
  assert(host.caption(preview) == "Hub" and host.caption("lansystem 31") == "Unknown")
  assert(host.lan_path() == "3,7" and host.lan_node() == 3)
  host.frames(18)
  partial(detail, hub_detail)
  host.frames(1)
  assert(host.caption(detail) == hub_detail)
  if capture then host.capture("lan-entry-topology") end
  host.click("lan_connect")
  assert(host.caption(subtitle) == "Internal hub" and not open())
  assert(host.bounds(preview, "w") == 0 and host.bounds(detail, "w") == 0 and host.caption(detail) == "")
  assert(host.lan_node() == 7 and host.record() == saved and not host.authorized())
  host.advance(750)
  replace_status("Hub connection established. Incoming and outgoing links are active.", true)
  replace_open_status()
  assert(host.lan_node() == 7 and host.lan_path() == "3,7")
  host.click("hud_lanview")
  assert(host.caption(detail) == "")
  connect(20)
  assert(host.caption(subtitle) == "Internal hub" and not open())
  host.click("hud_lanview")
  connect(3)
  assert(host.caption(subtitle) == router and not open() and host.caption(body) == "")
  host.advance(750)
  replace_status(full)
  host.advance(1250)
  assert(host.caption(body) == full)
  host.click("hud_lanview")
  connect(20)
  assert(host.caption(subtitle) == router and open())
  connect(7)
  host.click("hud_lanview")
  host.click("lan_cancel")
  assert(host.caption(subtitle) == router and open() and host.record() == saved)
  replace_connect()
end

local function scan_disconnected(action, bar)
  assert(not host.connected() and host.exists(bar))
  host.frames(1)
  if action == "advance" then
    assert(host.bounds(bar, "w") > 0, "The first disconnected tick did not advance")
    host.frames(1)
  end
  assert(not host.exists(bar), "The scan panel survived retirement")
  return nil
end

local function scan_gateway(finish, suffix)
  local bar = "lanscan_progress" .. suffix
  host.click("lanscan_title" .. suffix)
  host.frames(1)
  if finish == "second" then
    assert(host.caption(bar) == "Scanning..." and host.bounds(bar, "w") == 0,
      "The first gateway tick should still be scanning at zero work")
    host.frames(1)
  end
  assert(host.caption(bar) == "Finished" and host.bounds(bar, "w") == 0)
  return nil
end

local function scan_named_provider(_, suffix)
  local bar = "lanscan_progress" .. suffix
  host.click("lanscan_title" .. suffix)
  host.frames(2)
  assert(host.caption(bar) == "Scanning..." and host.bounds(bar, "w") == 40)
  host.frames(1)
  assert(host.caption(bar) == "Finished" and host.bounds(bar, "w") == 40,
    "Scan did not apply the named work budget and finish policy")
  return nil
end

local function scan_declined(_, suffix)
  local bar = "lanscan_progress" .. suffix
  host.click("lanscan_title" .. suffix)
  host.frames(1)
  assert(host.caption(bar) == "No scannable LAN" and host.bounds(bar, "w") == 0)
  return nil
end

local function scan_progress(kind, bar)
  local widths = { replacement = 77, default = 120 }
  assert(host.caption(bar) == "Finished")
  assert(host.bounds(bar, "w") == widths[kind], "Unexpected scan completion width")
  assert(host.bounds(bar, "x") == (kind == "replacement" and 309 or 285), "Unexpected scan layout")
  return nil
end

local function probe_node_edit(suffix)
  local title = "lanprobe_title" .. suffix
  host.pause(true)
  reload("bad-node-edit")
  assert(not host.modal(), host.diagnostic())
  host.frames(2)
  local before = partial(detail, router_detail)
  local x, y = host.bounds(title, "x"), host.bounds(title, "y")
  host.click("lanprobe_border" .. suffix)
  host.click("lansystem 20")
  host.advance(1)
  local diagnostic = host.diagnostic()
  assert(host.modal() and host.contains(diagnostic, "LAN view action failed"), diagnostic)
  host.dismiss()
  assert(host.lan_path() == "3" and #partial(detail, router_detail) >= #before)
  assert(not host.last_task_target("LAN_Probe"))
  assert(host.bounds(title, "x") == x and host.bounds(title, "y") == y)

  reload("preview")
  assert(not host.modal(), host.diagnostic())
  host.click("lansystem 20")
  host.frames(2)
  partial(detail, hub_detail)
  assert(host.lan_path() == "3" and not host.last_task_target("LAN_Probe"))
  reload("probe-placement")
  assert(not host.modal(), host.diagnostic())
  local router = "lansystem 3"
  local target_x = host.bounds(router, "x") + 45
  local target_y = host.bounds(router, "y") + host.bounds(router, "h") + 6
  host.click(router)
  assert(host.last_task_target("LAN_Probe"), "Node edit discarded the selected Probe")
  host.frames(4)
  assert(host.bounds(title, "x") == target_x and host.bounds(title, "y") == target_y,
    "Probe did not move to the Lua-selected placement")
  reload("original")
  assert(not host.modal(), host.diagnostic())
  assert(host.bounds(title, "x") == target_x and host.bounds(title, "y") == target_y,
    "Reload moved the pending Probe")
  host.pause(false)
  return nil
end

local function probe_retarget(suffix)
  local title = "lanprobe_title" .. suffix
  local border = "lanprobe_border" .. suffix
  host.pause(true)
  host.click(border)
  host.click("lansystem 3")
  assert(host.last_task_target("LAN_Probe"))
  host.frames(4)
  local x, y = host.bounds(title, "x"), host.bounds(title, "y")

  host.click(border)
  host.click("lansystem 20")
  assert(host.last_task_target("LAN_Probe"), "A visible target refusal did not consume the selection")
  host.frames(4)
  assert(host.bounds(title, "x") == x and host.bounds(title, "y") == y,
    "A refused target moved the pending probe")
  host.pause(false)
  return nil
end

local function probe_delayed_transition(suffix)
  local bar = "lanprobe_progress" .. suffix
  host.frames(2)
  assert(host.caption(bar) == "Identifying node..." and host.bounds(bar, "w") == 8)
  host.frames(1)
  assert(host.caption(bar) == "Scanning links..." and host.bounds(bar, "w") == 17)
  host.frames(1)
  assert(host.caption(bar) == "Scanning links..." and host.bounds(bar, "w") == 66)
  return nil
end

local function probe_progress(stage, bar)
  local widths = { transition = 8, link = 66, retarget = 120 }
  assert(host.bounds(bar, "w") == widths[stage], "Unexpected probe width for " .. stage)
  return nil
end

local function probe(name)
  local far = name == "lan-probe-custom" and "lansystem 17" or "lansystem 7"
  assert(host.caption(far) == "Unknown")
  host.click(far)
  assert(host.caption(far) == "Unknown" and host.caption(preview) == "Hub")
  assert(host.bounds("lan_connect", "w") == 0 and host.lan_path() == "3")
  return nil
end

local function has_map(name)
  return name == "lan-hubs" or name == "lan-anchors"
end

local function visit(name, address, capture)
  local logs = host.log_count(address)
  local full = name == "lan-hubs" and message .. "\n\nEast wing · étage 2" or message
  host.connect(address, false)
  host.key("Return", false)
  host.advance(750)
  assert(host.caption(title) == "Fixture Company" and host.caption(subtitle) == router)
  assert(not host.exists("messagescreen_click 1 " .. address) and not host.exists("menuscreen_maintitle"))
  assert(not host.authorized() and not host.permits("console.open") and not host.permits("files.list"))
  assert(host.log_count(address) == logs + 1 and host.paired_log(address, 2, "PLAYER"))
  assert(host.exists("hud_lanview") == has_map(name))
  partial(body, full)
  if name == "lan-hubs" or name == "lan-no-upgrade" then replace_status(full) end
  host.advance(1200)
  partial(body, full)
  host.advance(50)
  assert(host.caption(body) == full)
  if name == "lan-hubs" then hubs(capture, full) end
  return nil
end

local function disconnect(name)
  host.home()
  assert(not host.connected() and not host.exists(subtitle) and not host.exists("lansystem 7"))
  assert(host.exists("hud_lanview") == has_map(name))
  return nil
end

return {
  visit = function(name, address) return visit(name, address, true) end,
  restore = function(name, address) return visit(name, address, false) end,
  probe = probe,
  scan_progress = scan_progress,
  scan_gateway = scan_gateway,
  scan_declined = scan_declined,
  scan_named_provider = scan_named_provider,
  scan_disconnected = scan_disconnected,
  probe_progress = probe_progress,
  probe_delayed_transition = probe_delayed_transition,
  probe_retarget = probe_retarget,
  probe_node_edit = probe_node_edit,
  zoom = zoom,
  panned = panned,
  remap = remap,
  reopen = reopen,
  fit = fit,
  disconnect = disconnect,
}

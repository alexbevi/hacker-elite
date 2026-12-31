-- SPDX-License-Identifier: GPL-3.0-or-later
local target = "hacker-elite:expanded-map"
local key = "hacker-elite:map.expanded."

local function cases()
  host.test("layout", target, "")
  host.test("markers", target, "")
  host.test("navigation", target, "")
  host.test("edits", target, "")
  host.test("replacement", target, "alternate-map")
  return nil
end

local function layout()
  local function compose(width, defcon, image, w, h, y)
    local function button(id, x, size, action)
      local prefix = key .. action
      host.expect_toolbar_text("text", id, prefix .. ".label", "centered-clipped-button",
        x, y, size, 15, action, prefix .. ".tooltip")
    end

    host.expect_surface("surface_with_localhost", "worldmap_largemap", image, 23, 50, w, h, "location", 200,
      "worldmap 127.0.0.1")
    host.expect_status_field("status_field", "worldmap_texthelp", "Background", 235, y - 2, 340, 25, 50)
    button("worldmap_saveconnection", 20, 50, "save")
    button("worldmap_loadconnection", 75, 50, "load")
    button("worldmap_zoomout", 150, 15, "zoom-out")
    host.expect_slider("slider", "worldmap_zoom", 170, y, 50, 15, "zoom", key .. "zoom.label", key .. "zoom.tooltip", 10)
    button("worldmap_zoomin", 225, 15, "zoom-in")
    button("worldmap_cancel", 455, 70, "cancel")
    button("worldmap_connect", 530, 70, "connect")
    host.expect_strings("connected", "hacker-elite:map.disconnect.label", "hacker-elite:map.disconnect.tooltip")
    host.expect_image("image", "worldmap_close", "close.tif", "close_h.tif", "close_c.tif",
      605, y + 1, 13, 13, 85, "close", key .. "close.tooltip")
    host.expect_hover("hover", "hacker-elite:map.location.ip", "address", "hacker-elite:map.location.owner", "owner",
      0x081400, 0x08147c, 0x518ad7, 0xffffff, -15, 20)
    host.expect_integer("account_poll", 5000)
    host.expect_string_integer("transition_sound", "close.wav", 25)
    host.expect_string_integer("edit_sound", "addlink.wav", 25)
    assert(host.step("compose", host.open(), width, defcon) == "form")
  end
  compose(1024, false, "worldmaplarge.tif", 978, 519, 574)
  compose(1280, true, "worldmaplarge_defcon.tif", 1234, 655, 710)
  return nil
end

local function markers()
  local location = "hacker-elite:map.location."
  local function link(i, display, saved, routed, mail, mission, level)
    host.stub_index_text("address", i, "fixture-" .. i)
    host.stub_index_integer("display", i, display)
    host.stub_index_integer("access", i, level)
    host.stub_index_flag("localhost", i, i == 1)
    host.stub_index_flag("saved", i, saved)
    host.stub_index_flag("routed", i, routed)
    host.stub_index_flag("mail_link", i, mail)
    host.stub_index_flag("mission_link", i, mission)
  end
  local function marker(i, temporary, rgb, outline, id)
    host.expect_marker("marker_control", i, temporary, rgb, outline, "", location .. "tooltip",
      "address", "location", id)
  end

  link(1, 0, false, true, false, false, -1)
  link(2, 2, true, true, true, false, 1)
  link(3, 0, true, true, false, true, 3)
  link(4, 1, false, true, false, false, 0)
  link(5, 0, true, false, true, true, 1)
  link(6, 2, true, false, false, false, -1)
  local state = host.open()
  host.expect_marker("marker_control", 1, false, 0xffffff, "", location .. "localhost", location .. "localhost-tooltip",
    "", "", "worldmap 127.0.0.1")
  marker(2, false, 0x00ff00, "solid", "worldmap fixture-2")
  marker(3, true, 0x00ff00, "dashed", "worldmaptempcon 0")
  assert(host.step_range("compose", state, 1024, false, 1, 3, 0) == "form")

  marker(4, true, 0xffffff, "", "worldmaptempcon 1")
  marker(6, false, 0xff7f00, "", "worldmap fixture-6")
  assert(host.step_range("compose", state, 1024, false, 4, 6, 1) == "form")
  return nil
end

local function check(action, flags, command, argument)
  local state = host.open()
  local result = host.permissions(state, action, flags.connected or false, flags.planned or false,
    flags.saved or false, flags.routed or false)
  assert(result == state and host.command() == command and host.argument() == (argument or ""), action)
end

local function navigation()
  check("cancel", { connected = true, planned = true }, "close")
  check("cancel", { planned = true }, "reset")
  check("cancel", {}, "close")
  check("connect", {}, "connect")
  check("connect", { connected = true }, "disconnect")
  for _, action in ipairs({ "close", "zoom-in", "zoom-out", "zoom" }) do
    check(action, { planned = true }, action)
  end
  assert(host.permissions(host.open(), "invalid", false, false, false, false) == "" and host.command() == "")
  return nil
end

local function edits()
  for _, connected in ipairs({ false, true }) do
    check("save", { connected = connected }, "save", key .. "connection-saved")
  end
  local blocked = { connected = true, planned = true, saved = true, routed = true }
  check("location", blocked, "status", key .. "cannot-modify")
  check("load", blocked, "status", key .. "cannot-modify")
  check("location", {}, "append")
  check("location", { planned = true, routed = true }, "remove")
  check("load", { saved = true }, "load")
  check("load", { planned = true }, "reset")
  return nil
end

local function replacement()
  check("remember", { connected = true }, "save", key .. "connection-saved")
  check("ignore", {}, "")
  check("exit", {}, "close")
  return nil
end

return { cases = cases, layout = layout, markers = markers, navigation = navigation, edits = edits, replacement = replacement }

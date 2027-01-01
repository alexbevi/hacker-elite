-- SPDX-License-Identifier: GPL-3.0-or-later

local function expect_position(title, x, y)
  local actual_x, actual_y = host.bounds(title, "x"), host.bounds(title, "y")
  assert(actual_x == x and actual_y == y,
    ("Expected Decypher at (%d, %d), got (%d, %d)"):format(x, y, actual_x, actual_y))
end

local function move(x, y)
  host.move_at(x, y)
  host.tick(1)
end

local function following()
  local title = "decypher_title " .. host.instance()
  move(350, 490)
  expect_position(title, 353, 490)
  host.pause(true)
  move(430, 501)
  expect_position(title, 353, 490)
  return nil
end

local function replace_follow()
  local title = "decypher_title " .. host.instance()
  local function reload(manifest)
    host.select_manifest("decypher-panel-reload", manifest)
    host.point_at(title)
    host.key("F5", false)
  end

  local x, y = host.bounds(title, "x"), host.bounds(title, "y")
  local accepted = host.control(title)
  reload("invalid-follow")
  assert(host.modal() and host.contains(host.diagnostic(), "View value outside supported range"))
  assert(host.control(title) == accepted and host.same_work())
  host.dismiss()
  move(370, 490)
  expect_position(title, x, y)

  reload("follow")
  assert(not host.modal() and host.diagnostic() == "")
  assert(host.control(title) ~= accepted, "Reload did not replace the Decypher panel")
  move(440, 540)
  expect_position(title, 442, 549)
  host.pause(false)
  move(420, 510)
  expect_position(title, 412, 514)
  host.show_modal()
  move(460, 515)
  expect_position(title, 412, 514)
  host.dismiss()

  host.deselect()
  local prior = host.control(title)
  reload("unselected-follow")
  local diagnostic = host.diagnostic()
  assert(not host.modal() and diagnostic == "" and host.control(title) ~= prior,
    "Unselected follow reload did not replace the panel: " .. diagnostic)
  host.key("Shift+Alt+F5", false)
  diagnostic = host.diagnostic()
  assert(not host.modal() and diagnostic == "", diagnostic)
  local border = "decypher_border " .. host.instance()
  host.mouse(border, false)
  host.tick(1)
  assert(host.selected())
  local left, top = host.bounds(title, "x"), host.bounds(title, "y")
  move(410, 509)
  expect_position(title, left, top)
  local anchor = "follow-layer-anchor"
  host.reserve(anchor)
  assert(host.layer(title) < host.layer(anchor))

  host.deselect()
  move(450, 520)
  expect_position(title, 439, 525)
  assert(not host.selected() and host.layer(title) < host.layer(anchor),
    "Following while unselected changed panel stacking or task selection")
  host.show_modal()
  move(500, 540)
  expect_position(title, 439, 525)
  host.dismiss()

  host.release(anchor)
  host.mouse(border, false)
  host.tick(1)
  assert(host.selected(), "The panel could not be selected again")
  prior = host.control(title)
  reload("follow")
  diagnostic = host.diagnostic()
  assert(not host.modal() and diagnostic == "" and host.control(title) ~= prior,
    "Legacy follow reload did not replace the panel: " .. diagnostic)
  host.key("Shift+Alt+F5", false)
  diagnostic = host.diagnostic()
  assert(not host.modal() and diagnostic == "", diagnostic)
  return nil
end

local function replacement_sampling()
  local elapsed = host.motion_elapsed()
  local function expected(from, to)
    local offset = (to - from) * elapsed / 1250
    return math.floor(from + offset), from + math.ceil(offset)
  end
  local x, prior_x = expected(host.motion_start_x(), 130)
  local y, prior_y = expected(host.motion_start_y(), 380)
  assert(x ~= prior_x or y ~= prior_y, "Decypher fixture must distinguish the selected sampler")
  expect_position("decypher_title " .. host.instance(), x, y)
  return nil
end

local function moving()
  local suffix = " " .. host.instance()
  local title = "decypher_title" .. suffix
  local progress = "decypher_progress" .. suffix
  local close = "decypher_close" .. suffix
  local dismiss = "decypher_dismiss" .. suffix
  host.point_at(title)
  local x, y = host.bounds(title, "x"), host.bounds(title, "y")
  local progress_x = host.bounds(progress, "x")
  local width = host.bounds(progress, "w")
  local cpu = host.control("svb_priority 0")
  local retired = host.control(close)

  host.select_manifest("decypher-panel-reload", "moved")
  host.key("F5", false)
  assert(not host.modal() and host.diagnostic() == "")
  assert(host.same_work() and host.control("svb_priority 0") == cpu)
  assert(host.bounds(title, "x") == x and host.bounds(title, "y") == y)
  assert(host.bounds(progress, "x") == progress_x + 12 and host.bounds(progress, "w") == width)
  assert(not host.exists(close) and host.exists(dismiss))
  host.activate_retired(retired)
  assert(host.same_work(), "Retired Decypher Close reached the running task")
  return nil
end

local function approaching()
  local title = "decypher_title " .. host.instance()
  assert(host.bounds(title, "x") ~= 130 or host.bounds(title, "y") ~= 380,
    "Replacing the policy changed the deadline of an active landing")
  return nil
end

local function landed()
  local suffix = " " .. host.instance()
  local title = "decypher_title" .. suffix
  local progress = "decypher_progress" .. suffix
  assert(host.bounds(title, "x") == 130 and host.bounds(title, "y") == 380)
  assert(host.bounds(progress, "x") == 162 and host.bounds(progress, "y") == 381)
  assert(host.bounds(progress, "w") == 47, "The resumed tick did not use the reloaded progress policy")
  return nil
end

local function rejected()
  local suffix = " " .. host.instance()
  local title = "decypher_title" .. suffix
  local progress = "decypher_progress" .. suffix
  local dismiss = "decypher_dismiss" .. suffix
  local accepted = host.control(dismiss)
  local cpu = host.control("svb_priority 0")
  local caption = host.caption(progress)
  local width = host.bounds(progress, "w")

  for _, variant in ipairs({
    {"bad", "fixture Decypher panel rejection"},
    {"invalid-sampling", "Unknown panel movement sampling profile"},
  }) do
    host.select_manifest("decypher-panel-reload", variant[1])
    host.point_at(title)
    host.key("F5", false)
    assert(host.modal() and host.contains(host.diagnostic(), variant[2]))
    assert(host.same_work() and host.control(dismiss) == accepted and host.control("svb_priority 0") == cpu)
    assert(host.caption(progress) == caption and host.bounds(progress, "w") == width)
    host.dismiss()
  end
  return nil
end

local function selection_reaction()
  local suffix = " " .. host.instance()
  local title = "decypher_title" .. suffix
  local progress = "decypher_progress" .. suffix

  local function reload(manifest)
    host.select_manifest("decypher-panel-reload", manifest)
    host.point_at(title)
    host.key("F5", false)
  end

  local accepted = host.control(title)
  reload("invalid-selection")
  assert(host.modal() and host.contains(host.diagnostic(), "Unknown Decypher selection reaction"))
  assert(host.control(title) == accepted and host.same_work())
  host.dismiss()

  reload("keep-landing")
  assert(not host.modal() and host.diagnostic() == "")
  host.pause(true)
  host.show_modal()
  host.mouse(progress, false)
  host.tick(20)
  assert(not host.selected(), "Blocked input selected the landing panel")
  host.dismiss()

  host.mouse(progress, false)
  host.tick(1)
  assert(host.selected())
  local function distance()
    return math.abs(host.bounds(title, "x") - 130) + math.abs(host.bounds(title, "y") - 380)
  end
  local remaining = distance()
  host.tick(90)
  local next_distance = distance()
  assert(next_distance < remaining,
    ("Selected Lua reaction did not preserve landing motion (%d -> %d)"):format(remaining, next_distance))

  host.mouse("cypherscreen_cypher", false)
  assert(not host.selected())
  reload("moved")
  assert(not host.modal() and host.diagnostic() == "")
  host.pause(false)
  return nil
end

local function default_reselection()
  local suffix = " " .. host.instance()
  local title = "decypher_title" .. suffix
  host.pause(true)
  host.mouse("decypher_progress" .. suffix, false)
  host.tick(1)
  assert(host.selected())
  local stopped_x, stopped_y = host.bounds(title, "x"), host.bounds(title, "y")
  assert(stopped_x ~= 130 or stopped_y ~= 380, "Default reselection fixture already landed")
  host.tick(90)
  expect_position(title, stopped_x, stopped_y)
  return nil
end

local function dismissal()
  local suffix = " " .. host.instance()
  local title = "decypher_title" .. suffix
  local dismiss = "decypher_dismiss" .. suffix

  local function reload(manifest)
    local previous = host.control(dismiss)
    host.select_manifest("decypher-panel-reload", manifest)
    host.point_at(title)
    host.key("F5", false)
    assert(not host.modal() and host.diagnostic() == "")
    assert(host.control(dismiss) ~= previous and host.same_work())
  end

  reload("keep-open")
  host.mouse(dismiss, false)
  host.tick(1)
  assert(host.exists(dismiss) and host.same_work(), "The replacement accepted a disabled dismissal")

  local previous = host.control(dismiss)
  host.select_manifest("decypher-panel-reload", "unsupported-input")
  host.point_at(title)
  host.key("F5", false)
  local diagnostic = host.diagnostic()
  assert(host.modal() and host.contains(diagnostic, "Unavailable progress panel command"), diagnostic)
  assert(host.control(dismiss) == previous and host.same_work())
  host.dismiss()

  reload("moved")
  return nil
end

return {
  dismissal = dismissal, selection_reaction = selection_reaction, default_reselection = default_reselection,
  following = following, replace_follow = replace_follow, moving = moving,
  approaching = approaching, landed = landed, rejected = rejected,
  replacement_sampling = replacement_sampling,
}

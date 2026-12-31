-- SPDX-License-Identifier: GPL-3.0-or-later

local function reload(instance, other)
  local suffix = " " .. instance
  local title, status, close = "analyser_title" .. suffix, "analyser_text" .. suffix, "analyser_close" .. suffix
  local other_title = "analyser_title " .. other
  local other_control = host.control(other_title)
  local old_status, old_close = host.control(status), host.control(close)
  local x, y = host.bounds(title, "x"), host.bounds(title, "y")
  host.mouse(close, true)
  local caption = host.caption(status)
  assert(caption ~= "" and caption ~= "Reproducing voice sample...")

  host.select_manifest("voice-reload", "moved")
  host.key("F5", false)
  assert(host.diagnostic() == "" and host.control(status) ~= old_status)
  assert(host.caption(title) == "Reloaded analyser")
  assert(host.bounds(title, "x") == x and host.bounds(title, "y") == y)
  assert(host.bounds(status, "x") == x + 11 and host.bounds(status, "w") == 178)
  assert(host.caption(status) == caption, "F5 changed the visible caption")
  assert(host.control(other_title) == other_control, "F5 replaced the other task window")
  host.mouse(close, false)
  host.activate_retired(old_close)

  local accepted = host.control(status)
  host.select_manifest("voice-reload", "rejected")
  host.key("F5", false)
  assert(host.modal() and host.contains(host.diagnostic(), "missing-reload.tif"))
  assert(host.control(status) == accepted and host.control(other_title) == other_control)
  host.dismiss()
  host.select_manifest("voice-reload", "bad-timing")
  host.key("F5", false)
  assert(host.modal() and host.contains(host.diagnostic(), "View value outside supported range"))
  assert(host.control(status) == accepted)
  host.dismiss()

  host.select_manifest("voice-reload", "bad-motion")
  host.key("F5", false)
  assert(host.modal() and host.contains(host.diagnostic(), "Unknown panel movement sampling profile"))
  assert(host.control(status) == accepted)
  host.dismiss()

  host.select_manifest("voice-reload", "bad-caption-argument")
  host.key("F5", false)
  assert(host.modal() and host.contains(host.diagnostic(), "Missing or wrong type for progress"))
  assert(host.control(status) == accepted)
  host.dismiss()

  host.select_manifest("voice-reload", "bad-caption-timing")
  host.key("F5", false)
  assert(host.modal() and host.contains(host.diagnostic(), "Invalid or duplicate Voice Analyser caption timing"))
  assert(host.control(status) == accepted and host.caption(status) == caption)
  host.dismiss()

  host.tick(350)
  assert(host.caption(status) ~= caption and host.caption(status) ~= "Reproducing voice sample...",
    "F5 rescheduled the running caption reveal")
  host.tick(825)
  assert(host.control(status) == accepted and host.caption(status) == "Reproducing voice sample...")
  return nil
end

local function raise_focus(instance)
  local title = "analyser_title " .. instance
  local original = host.control(title)
  host.select_manifest("voice-reload", "raise-focus")
  host.point_at(title)
  host.key("F5", false)
  assert(not host.modal() and host.diagnostic() == "" and host.control(title) ~= original)
  host.mouse(title, true)
  host.mouse(title, false)
  assert(not host.modal() and host.diagnostic() == "")
  return nil
end

local function follow(instance, other)
  local title = "analyser_title " .. instance
  local other_title = "analyser_title " .. other
  local function change_policy(manifest)
    host.select_manifest("voice-reload", manifest)
    host.point_at(title)
    host.key("F5", false)
  end

  local accepted = host.control(title)
  change_policy("invalid-follow")
  assert(host.modal() and host.contains(host.diagnostic(), "View value outside supported range"))
  assert(host.control(title) == accepted)
  host.dismiss()

  local other_x, other_y = host.bounds(other_title, "x"), host.bounds(other_title, "y")
  change_policy("paused-follow")
  assert(not host.modal() and host.diagnostic() == "" and host.control(title) ~= accepted)
  host.mouse(title, true)
  host.mouse(title, false)
  host.move_pointer(500, 480)
  host.tick(1)
  assert(host.bounds(title, "x") == 494 and host.bounds(title, "y") == 492,
    "Replacement Analyser did not follow the pointer at its paused offset")
  assert(host.bounds(other_title, "x") == other_x and host.bounds(other_title, "y") == other_y)
  return nil
end

return {reload = reload, raise_focus = raise_focus, follow = follow}

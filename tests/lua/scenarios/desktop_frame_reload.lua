-- SPDX-License-Identifier: GPL-3.0-or-later

local function assert_pending()
  assert(host.held() and host.worker_pending(), "The frame policy displaced the pending worker")
  assert(host.same_world(), "Reload published the pending world")
end

local function assert_rejected(reason)
  host.reload()
  local diagnostic = host.diagnostic()
  assert(host.modal() and host.contains(diagnostic, reason), diagnostic)
  assert_pending()
  assert(host.animating(), "A rejected candidate changed frame activity")
  host.dismiss()
end

local function run()
  host.write_policy("layout", [[return {select = function()
    host.bind("frame-development:desktop-frame", "frame-development:desktop-update", "unknown:services")
    return nil
  end}]])
  host.reload()
  local diagnostic = host.diagnostic()
  assert(host.modal() and host.contains(diagnostic, "Selected Desktop frame policy is unavailable"), diagnostic)
  host.dismiss()
  assert(host.sample_frame() == -1, "The rejected selection replaced the active frame")
  assert(host.sample_frame() >= 0, "The rejected selection replaced the active services")

  host.write_policy("layout", [[return {select = function()
    host.bind("frame-development:desktop-frame", "frame-development:desktop-update", "frame-development:desktop-services")
    return nil
  end}]])
  host.start_worker()
  assert_pending()
  assert(host.animating())
  host.write_policy("frame_activity", [[return {sources = function()
    host.select_redraw_sources("")
    return nil
  end}]])
  host.write_policy("frame", [[return {update = function()
    host.presentation_timers()
    host.lan_radio_timers()
    host.update_world()
    return "updated"
  end}]])
  assert_rejected("Desktop operation already ran this frame")

  host.write_policy("frame", [[return {update = function() return "updated" end}]])
  assert_rejected("Desktop frame omitted world update")

  host.write_policy("frame", [[return {update = function()
    if host.service_desktop() and host.update_presentation() and host.update_world() then
      return "updated"
    end
    return "retired"
  end}]])
  host.write_policy("services", [[return {update = function()
    host.tick_tasks()
    host.tick_tasks()
    return "updated"
  end}]])
  assert_rejected("Desktop operation already ran this frame")

  host.write_policy("services", [[return {update = function()
    return host.tick_tasks() and "updated" or "retired"
  end}]])
  host.write_policy("update", [[return {update = function() return "invalid" end}]])
  assert_rejected("desktop-update: invalid live frame result")
  host.write_policy("update", [[return {update = function()
    host.hud()
    return "updated"
  end}]])
  host.reload()
  diagnostic = host.diagnostic()
  assert(not host.modal() and diagnostic == "", diagnostic)
  assert_pending()
  assert(not host.animating(), "The accepted redraw selection did not take effect")
  assert(host.publish_worker() == 1, "Task service did not run before world publication")
  assert(not host.held() and not host.worker_pending() and host.completed_world())
  assert(host.diagnostic() == "" and not host.modal())
  return nil
end

return {run = run}

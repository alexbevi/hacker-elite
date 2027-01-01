-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  local target = "hacker-elite:world.dispatch-update"
  host.test("idle", target, "")
  host.test("due", target, "")
  host.test("terminal", target, "")
  return nil
end

local function check_update(dispatched, terminal)
  local date = 108000
  host.stub_count("dispatch_date", date)
  host.stub_key_index_flag("dispatch_due_before", "world.dispatch-policy", date, dispatched)
  if not dispatched then
    host.stub_boolean("is_terminal", terminal)
  end
  if dispatched or terminal then
    host.expect_string("apply_speed", "world.post-dispatch-speed")
  end
  return host.run()
end

return {
  cases = cases,
  idle = function() return check_update(false, false) end,
  due = function() return check_update(true, false) end,
  terminal = function() return check_update(false, true) end,
}

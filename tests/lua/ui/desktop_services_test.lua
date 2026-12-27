-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  local target = "hacker-elite:desktop-services"
  host.test("active", target, "")
  host.test("retired_in_tasks", target, "")
  host.test("retired_after_view_refresh", target, "")
  return nil
end

local phases = {
  "consume_actions", "revelation_release", "report_errors", "dialler",
  "gateway_form", "prepare_task_views", "deferred_campaign_tasks", "tick_tasks",
  "refresh_task_views", "dialogs", "tooltips"
}

local function check(retire_at)
  for _, phase in ipairs(phases) do
    local active = phase ~= retire_at
    host.expect_service(phase, active)
    if not active then break end
  end
  assert(host.service_tick() == (retire_at and "retired" or "updated"))
  return nil
end

local function active()
  return check()
end

local function retired_in_tasks()
  return check("tick_tasks")
end

local function retired_after_view_refresh()
  return check("refresh_task_views")
end

return {
  cases = cases,
  active = active,
  retired_in_tasks = retired_in_tasks,
  retired_after_view_refresh = retired_after_view_refresh,
}

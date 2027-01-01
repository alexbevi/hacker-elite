-- SPDX-License-Identifier: GPL-3.0-or-later

local function select_rule(requests_filter)
  if requests_filter then return "hacker-elite:world.plot-scene-admission" end
  return "hacker-elite:world.plot-admit-all"
end

local function select_for_runner(requests_filter, runner_available)
  if not runner_available then return "hacker-elite:world.plot-defer-all" end
  return select_rule(requests_filter)
end

local function admit_all()
  return true
end

local function defer_all()
  return false
end

return {
  select = select_rule,
  select_for_runner = select_for_runner,
  admit_all = admit_all,
  defer_all = defer_all,
}

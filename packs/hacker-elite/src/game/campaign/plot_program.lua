-- SPDX-License-Identifier: GPL-3.0-or-later

local launch_details = { "blocked", "protected", "partial", "unprotected" }

local function launch(version, tracing, reached)
  if not host.launch_infection_effects or host.infection_version() ~= 0 then return end
  local running, systems = host.infection_running_systems(), host.infection_systems()
  local exposure = 1
  if running ~= systems then exposure = running == 0 and 3 or 2 end
  if reached then
    exposure = 0
  elseif tracing then
    exposure = exposure - 1
  end
  local stop_computer, format_files, clear_logs = 1, 2, 4
  local effects = version <= 1 and (stop_computer | format_files | clear_logs) or 0
  host.launch_infection_effects(exposure > 0, effects)
  if version <= 1 then
    local attempts = host.infection_attempts()
    local headline = attempts >= 0 and attempts < 2 and "company.first" or attempts == 2 and "company.second" or "later"
    host.infection_news("hacker-elite:plot.launch.headline." .. headline,
      "hacker-elite:plot.launch.details." .. launch_details[exposure + 1], headline ~= "later")
  end
end

local function execute_program(title, version, tracing, reached)
  local executable = string.lower(title)
  if executable == "revelation" then
    launch(version, tracing, reached)
    return nil
  end
  if executable == "revelationtracer" then
    host.install_tracer()
    return nil
  end
  if executable ~= "faith" then return nil end
  local infection = host.infection_version()
  if infection < 0 then return nil end
  if infection > 0 and infection <= version then
    host.disinfect()
    return nil
  end
  local cutoff = math.max(33, math.floor((1 - (infection - version) * 0.5) * 100))
  local roll = (host.random(0, 0x7fffffff) * 100) >> 31
  if roll <= cutoff and infection > 0 then host.disinfect() end
  return nil
end

local function execute(date, address, title, version, trace)
  return execute_program(title, version, trace ~= 0, trace == 2)
end

local function execute_facts(date, address, title, version, tracing, cursor, last_hop)
  return execute_program(title, version, tracing, tracing and cursor == last_hop)
end

return { execute = execute, execute_facts = execute_facts }

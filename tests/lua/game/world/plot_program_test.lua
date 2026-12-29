-- SPDX-License-Identifier: GPL-3.0-or-later

local target = "hacker-elite:world.plot-program"
local headline = "hacker-elite:plot.launch.headline.company.first"
local details = "hacker-elite:plot.launch.details."

local function cases()
  for _, name in ipairs({"idle", "tracing", "reached", "already_infected"}) do
    host.test(name, target, "")
  end
  return nil
end

local function expect_launch(running, version, outcome)
  host.stub_number("infection_version", 0.0)
  host.stub_count("infection_running_systems", running)
  host.stub_count("infection_systems", 2)
  host.stub_count("infection_attempts", 1)
  host.expect_flag_integer("launch_infection_effects", outcome ~= "blocked", version <= 1 and 7 or 0)
  if version <= 1 then
    host.expect_strings_flag("infection_news", headline, details .. outcome, true)
  end
end

local function launch_matrix(tracing, cursor, outcomes)
  host.fresh_invocations()
  for running = 0, 2 do
    for _, version in ipairs({0.5, 1.0, 1.5}) do
      expect_launch(running, version, outcomes[running + 1])
      host.execute_facts(100, "fixture", "Revelation", version, tracing, cursor, 2)
    end
  end
  return nil
end

local function idle()
  return launch_matrix(false, 2, {"unprotected", "partial", "protected"})
end

local function tracing()
  return launch_matrix(true, 1, {"partial", "protected", "blocked"})
end

local function reached()
  return launch_matrix(true, 2, {"blocked", "blocked", "blocked"})
end

local function already_infected()
  expect_launch(2, 1.0, "protected")
  host.execute_facts(100, "fixture", "Revelation", 1.0, false, 0, 0)
  host.stub_number("infection_version", 1.0)
  host.execute_facts(100, "fixture", "Revelation", 1.0, false, 0, 0)
  return nil
end

return { cases = cases, idle = idle, tracing = tracing, reached = reached, already_infected = already_infected }

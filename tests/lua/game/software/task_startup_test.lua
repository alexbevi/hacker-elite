-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("directory", "hacker-elite:tasks.startup", "")
  host.test("ordinary_task", "hacker-elite:tasks.startup", "")
  return nil
end

local function directory()
  host.expect_call("open_directory")
  assert(host.prepare("Uplink_Agent_List", true, true) == "keep-selection")
  return nil
end

local function ordinary_task()
  assert(host.prepare("Tutorial", false, false) == "keep-selection")
  return nil
end

return {cases = cases, directory = directory, ordinary_task = ordinary_task}

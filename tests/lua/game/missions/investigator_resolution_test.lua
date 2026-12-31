-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  local target = "hacker-elite:missions.investigator-resolution"
  host.test("selected", target, "")
  host.test("empty", target, "")
  return nil
end

local function selected()
  host.expect_call("use_selected")
  return host.run(true)
end

local function empty()
  host.expect_call("create_agent")
  return host.run(false)
end

return { cases = cases, selected = selected, empty = empty }

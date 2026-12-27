-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("default_form", "hacker-elite:rejected-dial", "")
  return nil
end

local function default_form()
  assert(host.view_decision("offline") == "gateway.connection-failure")
  assert(host.view_decision("private") == "gateway.connection-failure")
  return nil
end

return { cases = cases, default_form = default_form }

-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("select", "hacker-elite:remote-world-replacement", "")
  return nil
end

local function select()
  assert(host.transition("site-closed", "fixed-notice") == "service.notice")
  assert(host.transition("security-reset", "mainframe") == "challenges")
  for _, site in ipairs({"company", "files"}) do
    assert(host.transition("security-reset", site) == site .. ".userid")
  end
  assert(host.transition("site-closed", "company") == "")
  assert(host.transition("security-reset", "bank") == "")
  return nil
end

return {cases = cases, select = select}

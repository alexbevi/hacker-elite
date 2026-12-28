-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("select", "hacker-elite:remote-world-replacement", "")
  return nil
end

local function select()
  local choose = host.handle_site_flags
  assert(choose("", true, false, false) == "service.notice")
  assert(choose("mainframe", true, true, true) == "service.notice")
  assert(choose("mainframe", false, true, false) == "challenges")
  for _, site in ipairs({"company", "files"}) do
    assert(choose(site, false, true, true) == site .. ".userid")
    assert(choose(site, false, true, false) == "")
    assert(choose(site, false, false, true) == "")
  end
  assert(choose("bank", false, true, true) == "")
  return nil
end

return {cases = cases, select = select}

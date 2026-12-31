-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("select", "hacker-elite:remote-world-replacement", "")
  host.test("map_handoff", "hacker-elite:remote-page-map-handoff", "")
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

local function map_handoff()
  assert(host.select_page("file-server", "files.userid", "world", "") == "keep")
  assert(host.transition("file-server", "files.userid") == "collapse")
  return nil
end

return {cases = cases, select = select, map_handoff = map_handoff}

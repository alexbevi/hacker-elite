-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("placement", "hacker-elite:decypher-pointer-follow", "")
  return nil
end

local function placement()
  host.expect_string_two_integers("follow", "running", 3, 0)
  assert(host.layout("compose", "") == "pointer-follow")
  return nil
end

return {cases = cases, placement = placement}

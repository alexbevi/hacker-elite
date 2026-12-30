-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("decisions", "hacker-elite:world.lan-arrival", "")
  return nil
end

local function decisions()
  for _, case in ipairs({
    {"transmitter", "file-server", false, "retain"},
    {"hub", "modem", true, "password"},
    {"hub", "modem", false, "status"},
    {"modem", "terminal", true, "pending"},
    {"terminal", "log-server", true, "status"},
    {"router", "hub", false, "status"},
  }) do
    local from, to, challenge, expected = table.unpack(case)
    assert(host.select(from, to, challenge) == expected, to)
  end
  return nil
end

return {cases = cases, decisions = decisions}

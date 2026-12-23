-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  local target = "hacker-elite:missions.board"
  host.test("visibility", target, "")
  host.test("admission", target, "")
  host.test("advance", target, "")
  host.test("replacement", target, "org.example.mission-board")
  return nil
end

local function visibility()
  assert(not host.visible(1, 2))
  assert(host.visible(2, 2) and host.visible(3, 2))
  assert(host.visible(0, 0))
  return nil
end

local function admission()
  assert(host.admit(10, -1, 1, 101, 1, "", "") == "contact-required")
  assert(host.admit(1, 2, 1, 101, 2, "", "") == "insufficient-rating")
  assert(host.admit(2, 2, 2, 101, 0, "", "") == "accepted")
  assert(host.admit(10, 2, 6, 101, 1, "", "PLAYER") == "denied")
  assert(host.admit(10, 2, 6, 101, 0, "PLAYER", "Other hacker") == "accepted")
  assert(host.admit(10, 2, 9, 101, 2, "", "") == "unsupported")
  return nil
end

local function advance()
  local function check(amount, status, expected)
    host.expect_integer_string("pay", expected, "hacker-elite:mail.payment.description")
    assert(host.admit(2, 2, 2, amount, status, "", "") == "accepted")
  end
  check(101, 1, 50)
  check(-101, 1, -50)
  check(0, 1, 0)
  check(101, 2, 101)
  check(-101, 2, -101)
  check(0, 2, 0)
  return nil
end

local function replacement()
  assert(host.visible(1, 2) and not host.visible(0, 2))
  assert(host.admit(1, 2, 1, 101, 0, "", "") == "accepted")
  assert(host.admit(2, 2, 2, 101, 0, "", "") == "unsupported")
  return nil
end

return { cases = cases, visibility = visibility, admission = admission, advance = advance, replacement = replacement }

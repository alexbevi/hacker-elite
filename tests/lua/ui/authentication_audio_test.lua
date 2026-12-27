-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("accepted_logins", "hacker-elite:authentication-audio", "")
  return nil
end

local function accepted_logins()
  host.expect_string_integer("play", "login.wav", 25)
  assert(host.step_text("handle", "userid", "test") == "")
  host.expect_string_integer("play", "login.wav", 25)
  assert(host.step_text("handle", "password", "internic") == "")
  return nil
end

return { cases = cases, accepted_logins = accepted_logins }

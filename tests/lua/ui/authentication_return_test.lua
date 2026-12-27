-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("challenge_list", "hacker-elite:authentication-return", "")
  return nil
end

local function challenge_list()
  assert(host.step_text("handle", "criminal", "userid") == "criminal.challenges")
  assert(host.step_text("handle", "bank", "password") == "bank.challenges")
  assert(host.step_text("handle", "mainframe", "voice") == "mainframe.challenges")
  assert(host.step_text("handle", "lan-main-server", "voice") == "lan-main-server.challenges")
  assert(host.step_text("handle", "lan-authentication", "cypher") == "lan-authentication.challenges")
  return nil
end

return { cases = cases, challenge_list = challenge_list }

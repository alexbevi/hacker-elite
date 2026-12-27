-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("authentication_return", "hacker-elite:authentication-return", "")
  host.test("initial_entry", "hacker-elite:high-security-entry", "")
  return nil
end

local function authentication_return()
  assert(host.step_text("handle", "criminal", "userid") == "criminal.challenges")
  assert(host.step_text("handle", "bank", "password") == "bank.challenges")
  assert(host.step_text("handle", "mainframe", "voice") == "mainframe.challenges")
  assert(host.step_text("handle", "lan-main-server", "voice") == "lan-main-server.challenges")
  assert(host.step_text("handle", "lan-authentication", "cypher") == "lan-authentication.challenges")
  return nil
end

local function initial_entry()
  assert(host.step_text("handle", "mainframe", "connection") == "mainframe.challenges")
  assert(host.step_text("handle", "mainframe", "security-reset") == "mainframe.challenges")
  assert(host.step_text("handle", "criminal", "review") == "criminal.challenges")
  assert(host.step_text("handle", "bank", "review") == "bank.challenges")
  assert(host.step_text("handle", "lan-main-server", "review") == "lan-main-server.challenges")
  assert(host.step_text("handle", "lan-authentication", "review") == "lan-authentication.challenges")
  return nil
end

return { cases = cases, authentication_return = authentication_return, initial_entry = initial_entry }

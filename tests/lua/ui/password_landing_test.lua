-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("default_landings", "hacker-elite:password-landing", "")
  return nil
end

local function default_landings()
  assert(host.step_text("handle", "internic", "standalone") == "internic.public-admin")
  assert(host.step_text("handle", "introversion", "topics") == "topic-index")
  assert(host.step_text("handle", "bank", "challenge") == "challenges")
  assert(host.step_text("handle", "lan-router", "lan-log-server") == "logs")
  assert(host.step_text("handle", "lan-router", "lan-node") == "resume-lan")
  return nil
end

return { cases = cases, default_landings = default_landings }

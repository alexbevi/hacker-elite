-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("canonical_recipient", "hacker-elite:world.mail-admission", "")
  return nil
end

local function canonical_recipient()
  assert(host.select("PLAYER") == "deliver")
  assert(host.select("internal@Uplink.net") == "queue")
  assert(host.select("") == "bounce")
  return nil
end

return { cases = cases, canonical_recipient = canonical_recipient }

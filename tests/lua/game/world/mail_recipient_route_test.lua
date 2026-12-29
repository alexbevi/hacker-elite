-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("sender_and_source", "hacker-elite:world.mail-recipient-route", "")
  return nil
end

local function sender_and_source()
  local mailbox = "employer@example.net"
  assert(host.route(mailbox, true, true) == "report")
  assert(host.route(mailbox, false, true) == "report")
  assert(host.route(mailbox, true, false) == "notice")
  assert(host.route(mailbox, false, false) == "ordinary")
  return nil
end

return { cases = cases, sender_and_source = sender_and_source }

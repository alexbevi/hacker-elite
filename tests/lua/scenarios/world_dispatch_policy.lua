-- SPDX-License-Identifier: GPL-3.0-or-later

local function check()
  local owner = "dispatch-test"
  assert(host.record_text(owner, "order") == "cba", "Restored due events used the wrong order")
  assert(host.pending_payloads(owner) == "de", "Dispatch touched a deadline at equality")
  return nil
end

return { check = check }

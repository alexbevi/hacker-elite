-- SPDX-License-Identifier: GPL-3.0-or-later

local function check()
  local owner = "dispatch-test"
  assert(host.record_text(owner, "receipt") == "ticket", "Repeated flow lost the receipt")
  assert(host.record_text(owner, "archived") == "ticket", "Third pass did not archive the receipt")
  assert(host.pending_payloads(owner) == "", "Restored queue retained an already dispatched event")
  return nil
end

return { check = check }

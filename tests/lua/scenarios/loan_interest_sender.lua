-- SPDX-License-Identifier: GPL-3.0-or-later

local function run(saved_name, due)
  local function check(provider, legacy, sender, first, second, recurrence)
    local failure = host.dispatch(provider, legacy)
    assert(failure == "", failure)
    assert(host.notice_count() == 2 and host.loan() == second, provider)
    assert(host.sender(0) == sender and host.sender(1) == sender, provider)
    assert(host.noticed_loan(0) == first and host.noticed_loan(1) == second, provider)
    assert(host.deadline(0) == due + recurrence and host.deadline(1) == due + recurrence, provider)
    assert(host.save_unchanged(), provider)
  end

  local month = 30 * 86400
  local initialized_name = "Uplink International Bank"
  assert(saved_name ~= initialized_name)
  check("default", false, saved_name, 3050, 3151, month)
  check("default", true, saved_name, 3005, 3010, 60)
  check("sender-selected", false, initialized_name, 3050, 3151, month)
  check("sender-selected", true, initialized_name, 3005, 3010, 60)

  for _, legacy in ipairs({false, true}) do
    assert(host.dispatch("sender-rejected", legacy) ~= "", "An invalid sender source was accepted")
    assert(host.unchanged() and host.save_unchanged(), "Rejected interest published part of the batch")
  end
  return nil
end

return { run = run }

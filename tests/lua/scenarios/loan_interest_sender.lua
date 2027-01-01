-- SPDX-License-Identifier: GPL-3.0-or-later

local function run(saved_name, due, address)
  local function check(provider, legacy, sender, first, second, recurrence, reopen)
    local failure = host.dispatch(provider, legacy, reopen == true, 0)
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
  assert(host.noticed_address(0) == address and host.noticed_address(1) == address)
  check("legacy-notice-selected", true, saved_name, 3005, 3010, 60, true)
  assert(host.noticed_address(0) == "Branch " .. address and host.noticed_address(1) == "Branch " .. address)
  check("legacy-notice-selected", false, saved_name, 3050, 3151, month)
  assert(host.noticed_address(0) == address and host.noticed_address(1) == address)
  assert(host.dispatch("legacy-notice-rejected", true, false, 0) ~= "", "A duplicate receipt field was accepted")
  assert(host.unchanged() and host.save_unchanged(), "A rejected second receipt published the interest batch")
  check("sender-selected", false, initialized_name, 3050, 3151, month)
  check("sender-selected", true, initialized_name, 3005, 3010, 60)
  check("principal-selected", false, saved_name, 2950, 2901, month, true)
  check("principal-selected", true, saved_name, 2995, 2990, 60, true)

  local failure = host.dispatch("default", false, true, 2147483647)
  assert(failure == "", failure)
  assert(host.notice_count() == 1 and host.loan() == -1968526679)
  assert(host.noticed_loan(0) == -1968526679 and host.save_unchanged())

  for _, legacy in ipairs({false, true}) do
    assert(host.dispatch("sender-rejected", legacy, false, 0) ~= "", "An invalid sender source was accepted")
    assert(host.unchanged() and host.save_unchanged(), "Rejected interest published part of the batch")
    assert(host.dispatch("principal-rejected", legacy, false, 0) ~= "", "An invalid principal was accepted")
    assert(host.unchanged() and host.save_unchanged(), "Rejected interest published part of the batch")
  end
  return nil
end

return { run = run }

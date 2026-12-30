-- SPDX-License-Identifier: GPL-3.0-or-later
local source, bank = "s_accno_value -1 -1", "t_ip_value 0 0"
local account, amount = "t_accno_value 0 0", "amount_value 0 0"
local subtitle, message = "messagescreen_subtitle", "messagescreen_message"
local split_key = string.rep("b", 22)
local repayment, borrowing = "repayment", "borrowing"

local function edit(id, value)
  host.focus(id)
  host.key("Escape")
  host.type(value)
end

local function transfer_form(address)
  local submit = "transfer 10 -1 " .. address
  local function fill(from, to, value, destination)
    edit(source, from or "6")
    edit(bank, destination or address)
    edit(account, to or "3")
    edit(amount, value or " +17credits")
  end
  local function send()
    host.click(submit)
  end
  local function queue()
    host.activate(submit)
  end
  local function cancel()
    host.click("cancel 3 -1 " .. address)
    assert(host.menu())
  end
  return { fill = fill, send = send, queue = queue, cancel = cancel }
end

local function success(form)
  host.expect_entry(6, -17, 6, "3", "17", "Other owner")
  host.expect_entry(3, 17, 7, "6", "17", "Saved owner é")
  form.fill()
  form.queue()
  form.queue()
  assert(not host.reload(), "A queued payment must prevent reload")
  host.tick(1)
  assert(not host.failed() and host.caption(subtitle) == "Transfer completed")
  assert(host.record() == host.expected(), "Expected exactly one transfer and two paired receipts")

  host.tick(900)
  local partial = host.caption(message)
  assert(partial ~= "" and host.reload())
  assert(host.caption(message) == partial and host.animating())
  host.tick(1100)
  assert(host.caption(message) == "The transfer was completed successfully.")
  assert(host.record() == host.expected(), "Result reload repeated settlement")
  host.capture("success")
  host.key("Return")
  assert(host.menu())
end

local function keyboard()
  local before = host.record()
  assert(not host.authorized(repayment))
  assert(host.caption(source) == "50")
  host.click(source)
  assert(host.focused() == "")
  host.capture("initial-form")
  host.key("Return")
  assert(host.control(message) == 0 and not host.menu())
  host.key("Tab")
  assert(host.focused() == source)
  host.type("1")
  assert(host.caption(source) == "501")
  host.key("Escape")
  host.type("6")
  host.key("Return")
  assert(host.caption(source) == "6\n" and host.record() == before)
  host.capture("form")
end

local function invalid_transfers(form)
  local unchanged = host.record()
  for _, keys in ipairs({{"06", "3"}, {"6", "+3"}, {"6\n", "3"}}) do
    host.open("transfer")
    form.fill(keys[1], keys[2])
    form.send()
    assert(not host.failed() and host.caption(subtitle) == "Transfer failed")
    assert(host.record() == unchanged)
  end
  host.tick(2000)
  host.capture("failure")
  host.key("Keypad Enter")
  assert(host.menu())

  host.open("transfer")
  form.fill()
  edit(bank, split_key .. "é")
  form.send()
  assert(host.failed() and host.caption(bank) == split_key)
  assert(host.control(message) == 0 and host.record() == unchanged)
  host.open("transfer")
  form.send()
  assert(not host.failed() and not host.modal() and host.record() == unchanged)
  form.fill("6", "3", "invalid")
  form.send()
  assert(host.modal() and host.control(amount) ~= 0 and host.record() == unchanged)
  host.dismiss()

  form.fill()
  form.queue()
  host.reconnect()
  local reconnected = host.record()
  host.tick(1)
  assert(not host.reload() and not host.failed() and not host.connected_customer())
  assert(host.record() == reconnected, "A queued transfer survived grant loss")
end

local function player_transfer(form, value, destination, number)
  local cash, logs = host.cash(), host.logs()
  form.fill("6", number, value, destination)
  form.send()
  local accepted = value == "17"
  assert(not host.failed())
  assert(host.caption(subtitle) == (accepted and "Transfer completed" or "Transfer failed"))
  assert(host.cash() == cash + (accepted and 17 or 0))
  assert(host.balance(6) == (accepted and 483 or 500))
  assert(host.logs() == logs + (accepted and 1 or 0))
  assert(host.attempt(120, "6", number, tonumber(value)))
  assert(host.save())
end

local function rejected_transfer(name, form, destination, number)
  local bad_result = name == "bad-success" or name == "bad-failure"
  form.fill(name == "missing" and "06" or "6", "3", name == "bad-failure" and "9999" or "17")
  if bad_result then
    edit(bank, destination)
    edit(account, number)
  elseif name == "proxy" then
    edit(amount, "17" .. string.rep(" ", 20))
    edit(bank, split_key .. "é")
  end

  local before, field = host.record(), host.control(amount)
  form.send()
  host.tick(5000)
  assert(host.record() == before and host.control(amount) == field)
  if bad_result then
    assert(host.failed() and host.control(message) == 0)
    host.key("Tab")
    assert(host.focused() == source)
    form.cancel()
    return
  end
  assert(host.modal() and not host.failed())
  if name == "proxy" then
    assert(host.message() == "Denied access by Proxy server")
    assert(host.caption(amount) == "17" .. string.rep(" ", 13))
    assert(host.caption(bank) == split_key)
  elseif name == "missing" then
    assert(host.message() == "This transfer is not available.")
  else
    assert(host.message() == "Access denied")
  end
end

local function check_account(cash, principal, rating)
  assert(host.cash() == cash and host.principal() == principal and host.rating() == rating)
end

local function repay()
  assert(host.authorized(repayment))
  check_account(1000, 300, 30)
  assert(host.prepare(repayment, 100) == "repaid")
  host.account(1000, 300, 29)
  local stale = host.record()
  assert(not host.commit() and host.record() == stale)
  host.account(1000, 300, 30)
  local before = host.record()
  assert(host.prepare(repayment, 100) == "repaid")
  host.cancel()
  assert(not host.commit() and host.record() == before)

  local field, submit = "loan-repayment-amount", "loan-repayment-submit"
  host.open(repayment)
  edit(field, "301")
  host.click(submit)
  assert(host.modal() and host.record() == before)
  host.dismiss()
  edit(field, "100")
  host.account(1000, 300, 31)
  local changed = host.record()
  assert(host.reload() and host.caption(field) == "100" and host.focused() == field)
  host.click(submit)
  assert(host.modal() and host.record() == changed, "Reload replaced the original loan quote")
  host.account(1000, 300, 30)
  host.dismiss()
  host.click(submit)
  assert(not host.failed() and host.caption("loan-repayment-result") ==
    "Payment of 100 credits received.\nRemaining principal: 200 credits")
  check_account(900, 200, 31)
  assert(host.receipt() == "Loan repayment of 100 credits")
  local paid = host.record()
  assert(host.reload() and host.record() == paid)
  host.key("Return")
  assert(host.menu() and host.save())

  host.account(0, 101, 31)
  assert(host.prepare(repayment, 101) == "repaid" and host.commit())
  check_account(-101, 0, 32)
  for _, limits in ipairs({{-2147483648, 32}, {100, 65535}}) do
    host.account(limits[1], 100, limits[2])
    local original = host.record()
    assert(host.prepare(repayment, 100) == "invalid" and host.record() == original)
  end
end

local function borrow(restore)
  assert(host.authorized(borrowing))
  if not restore then
    check_account(1000, 300, 30)
    local before = host.record()
    assert(host.available() == 3000)
    for _, value in ipairs({3100, 101}) do
      assert(host.prepare(borrowing, value) == "refused" and host.record() == before)
    end
    host.open(borrowing)
    edit("loan-borrowing-amount", "100")
    assert(host.reload() and host.caption("loan-borrowing-amount") == "100")
    host.activate("loan-borrowing-submit")
    local speed = host.speed(0)
    host.tick(1)
    host.speed(speed)
    assert(not host.failed() and host.record() == before, "A queued loan settled while paused")
    host.key("Return")
    assert(not host.failed() and host.control("loan-borrowing-result") ~= 0)
    check_account(1100, 400, 29)
    local advanced = host.record()
    assert(host.reload() and host.record() == advanced)
    host.click("loan-borrowing-done")
    assert(host.menu() and host.authorized(borrowing))
    assert(host.prepare(borrowing, 2900) == "borrowed" and host.commit())
    assert(host.schedule_unchanged() and host.authorized(borrowing))
    assert(host.save())
  end
  check_account(4000, 3300, 0)
  assert(host.available() == 0 and host.receipt() == "Loan advance of 2900 credits")
end

local function custom_loan(name)
  if name == "borrowing-limit" or name == "borrowing-error" then
    assert(host.authorized(borrowing))
    if name == "borrowing-limit" then assert(host.available() == 300) end
    host.account(2147483497, 300, 30)
    local before = host.record()
    if name == "borrowing-error" then
      assert(host.prepare(borrowing, 100) == "error" and host.record() == before)
      return
    end
    assert(host.available() == 100)
    assert(host.prepare(borrowing, 200) == "refused" and host.record() == before)
    host.account(2147483497, -1, 30)
    assert(host.available() == 100)
    assert(host.prepare(borrowing, 100) == "borrowed" and host.commit())
    check_account(2147483597, 99, 28)
    return
  end

  assert(host.authorized(repayment))
  local before = host.record()
  if name == "repayment-decline" then
    assert(host.prepare(repayment, 100) == "refused")
    assert(host.commit() and not host.commit())
  elseif name == "repayment-invalid" then
    assert(host.prepare(repayment, 1001) == "invalid")
  else
    assert(host.prepare(repayment, 100) == "error")
  end
  assert(host.record() == before)
end

local function selected_quote(name)
    local saved = host.record()
    if name == "quote-invalid" then
        assert(host.prepare(borrowing, 100) == "invalid")
        assert(not host.try_open(borrowing) and host.control("loan-borrowing-amount") == 0)
        assert(host.record() == saved)
        return
    end

    host.account(2147483347, 300, 30)
    local before = host.record()
    assert(host.available() == 250)
    assert(host.prepare(borrowing, 100) == "refused" and host.record() == before)
    assert(host.prepare(borrowing, 500) == "refused" and host.record() == before)
    host.open(borrowing)
    local summary = host.caption("loan-borrowing-summary")
    local expected = "Available to borrow: 250 credits"
    assert(summary:sub(-#expected) == expected)
    edit("loan-borrowing-amount", "250")
    host.account(2147483497, 300, 30)
    local changed = host.record()
    host.reload_view()
    local field = "loan-borrowing-reloaded-amount"
    assert(host.control("loan-borrowing-amount") == 0)
    assert(host.caption("loan-borrowing-reloaded-summary") == summary)
    assert(host.caption(field) == "250" and host.focused() == field)
    host.key("Return")
    assert(host.modal() and host.record() == changed)
    host.dismiss()
    host.account(2147483347, 300, 30)
    host.click("loan-borrowing-submit")
    assert(not host.failed() and not host.modal())
    check_account(2147483597, 550, 28)
    assert(host.save())
end

local function payment_actions(form)
  local before = host.record()
  for _, action in ipairs({"double", "mixed", "ignored", "fault", "foreign", "loan"}) do
    form.fill("6", "3", action)
    form.send()
    assert(host.failed() and host.control(message) == 0, action)
    assert(host.record() == before, action)
  end

  host.expect_entry(6, -17, 6, "3", "17", "Other owner")
  host.expect_entry(3, 17, 7, "6", "17", "Saved owner é")
  form.fill("6", "3", "legacy")
  form.send()
  assert(not host.failed() and host.caption(subtitle) == "Transfer completed")
  assert(host.record() == host.expected())
end

local function payment_feedback(name, form, destination, number)
  local before, field = host.record(), host.control(amount)
  if name == "feedback-modal" then
    host.expect_entry(6, -17, 6, "3", "17", "Other owner")
    host.expect_entry(3, 17, 7, "6", "17", "Saved owner é")
    form.fill()
    form.send()
    host.tick(5000)
    assert(not host.failed() and host.modal() and host.message() == "Payment accepted.")
    assert(host.control(message) == 0 and host.control(amount) == field)
    assert(host.record() == host.expected())
    host.open("transfer")
    assert(not host.modal() and host.reload() and host.record() == host.expected())
  else
    form.fill("6", number, "9999", destination)
    form.send()
    assert(host.failed() and not host.modal() and host.control(message) == 0)
    assert(host.control(amount) == field and host.record() == before)
    assert(not host.attempt(120, "6", number, 9999))
    assert(host.reload() and host.record() == before)
  end
end

local function run(name, restore, address, destination, number)
  local form = transfer_form(address)
  if name == "default" then
    keyboard()
    success(form)
    invalid_transfers(form)
  elseif name == "payment-actions" then
    payment_actions(form)
  elseif name == "feedback-modal" or name == "feedback-bad-modal" or name == "feedback-reject" then
    payment_feedback(name, form, destination, number)
  elseif name == "persist" then
    if restore then
      assert(host.balance(6) == 483)
      rejected_transfer("deny", form, destination, number)
    else
      success(form)
      assert(host.save())
    end
  elseif name == "allow" then
    success(form)
  elseif name == repayment then
    repay()
  elseif name == borrowing then
    borrow(restore)
  elseif name == "current-17" or name == "current-9999" then
    player_transfer(form, string.sub(name, 9), destination, number)
  elseif name == "quote-choice" or name == "quote-invalid" then
    selected_quote(name)
  elseif string.sub(name, 1, 10) == "repayment-" or string.sub(name, 1, 10) == "borrowing-" then
    custom_loan(name)
  else
    rejected_transfer(name, form, destination, number)
  end
  return nil
end

return { run = run }

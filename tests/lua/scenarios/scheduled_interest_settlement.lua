-- SPDX-License-Identifier: GPL-3.0-or-later

local function check_settlement(path, accounts, loans)
  assert(host.value(path .. "/rejected") == "false", path)
  assert(host.value(path .. "/checkpoint_unchanged") == "true", path)
  assert(host.value(path .. "/rng_unchanged") == "true", path)
  assert(host.value(path .. "/restored") == "true", path)

  local due = tonumber(host.value("/due"))
  assert(host.size(path .. "/interest_events") == 1, path .. " interest event count")
  local event = path .. "/interest_events/0"
  local sequence = tonumber(host.value(event .. "/sequence"))
  assert(sequence >= tonumber(host.value("/sequence")), path .. " successor sequence")
  assert(sequence < tonumber(host.value(path .. "/queue/next_sequence")), path .. " queue sequence")
  assert(tonumber(host.value(event .. "/date")) == due + 30 * 86400, path .. " interest event date")
  assert(host.size(path .. "/receipts") == #accounts, path)
  for index, account in ipairs(accounts) do
    local receipt = path .. "/receipts/" .. (index - 1)
    assert(tonumber(host.value(receipt .. "/account")) == account, receipt)
    assert(tonumber(host.value(receipt .. "/loan")) == loans[index], receipt)
    assert(tonumber(host.value(receipt .. "/date")) == due + 1, receipt)
  end
end

local function run()
  local primary = tonumber(host.value("/player_number"))
  local wrapped = -1968526679
  check_settlement("/default", {-17, primary}, {wrapped, 3050})
  check_settlement("/settlement-reverse", {primary, -17}, {3050, wrapped})
  for index, loan in ipairs({wrapped, -7, 3050, -2147483648}) do
    assert(tonumber(host.value("/default/loans/" .. (index - 1))) == loan)
  end
  assert(host.equal("/default/loans", "/settlement-reverse/loans"))
  assert(host.equal("/default/queue", "/settlement-reverse/queue"))

  for _, name in ipairs({"settlement-duplicate", "settlement-early", "settlement-incomplete"}) do
    local path = "/" .. name
    assert(host.value(path .. "/rejected") == "true", path)
    assert(host.value(path .. "/world_unchanged") == "true", path)
    assert(host.value(path .. "/checkpoint_unchanged") == "true", path)
  end
  return nil
end

return {run = run}

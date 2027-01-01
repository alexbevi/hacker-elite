-- SPDX-License-Identifier: GPL-3.0-or-later

local initial = 1256947200
local month = 30 * 86400

local function charge(provider, principal, due, expected_interest, expected_balance)
  host.evaluate(provider, principal, due, true)
  assert(host.charge_count() == 1 and host.next_deadline() == due + month, "Interest lost a charge or successor")
  assert(host.interest() == expected_interest and host.balance() == expected_balance,
         "Incorrect charge or balance for principal " .. principal)
end

local function run()
  for index = 1, host.vector_count() do
    local principal = host.vector_fact(index, "loan")
    charge("default", principal, initial, host.vector_fact(index, "interest"),
           host.vector_fact(index, "native_loan_after"))
    assert(host.rate() == host.vector_fact(index, "rate_percent"), "Incorrect annual rate for principal " .. principal)
  end

  charge("default", 3000, initial, 50, 3050)
  local balance, deadline = host.balance(), host.next_deadline()
  charge("default", balance, deadline, 101, 3151)

  charge("default", 3000, initial, 50, 3050)
  local receipt = "You have been charged interest on the following account:\nIP : 1.2.3.4\nBANK : "
    .. host.bank("en") .. "\nACCNO : 12345\n\nYou have been charged 50c extra on your loan.Your new loan is 3050c."
  assert(host.subject("en") == "Interest charged" and host.body("en") == receipt, "Native receipt formatting changed")
  assert(host.body("fr") == receipt and host.bank("fr") == host.bank("en"), "Catalog fallback changed the receipt")
  host.remember()

  charge("translated", 3000, initial, 50, 3050)
  assert(host.same_gameplay() and host.same_recipe(), "The translation changed the saved charge")
  assert(host.body("en") == "Localized: " .. receipt, "The translated receipt lost its captured bank reference")

  for _, loan in ipairs({0, -1}) do
    host.evaluate("default", loan, initial, true)
    assert(host.charge_count() == 0 and host.next_deadline() == initial + month)
  end
  host.evaluate("default", 3000, initial, false)
  assert(host.charge_count() == 0 and host.next_deadline() == initial + month, "Empty accounts lost their monthly event")
  charge("replacement-rate", 3000, initial, 42, 3042)
  assert(host.rate() == 17, "Interest ignored the selected rate provider")
  return nil
end

return {run = run}

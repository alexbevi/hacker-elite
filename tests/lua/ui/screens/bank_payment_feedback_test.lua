-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("routes", "hacker-elite:bank-payment-feedback", "")
  return nil
end

local function routes()
  for _, case in ipairs({
    {"transfer", "transferred", "result", "success"},
    {"transfer", "refused", "result", "failure"},
    {"transfer", "access-denied", "feedback", "access"},
    {"transfer", "proxy-denied", "feedback", "proxy"},
    {"transfer", "unsupported", "feedback", "unsupported"},
    {"transfer", "invalid-amount", "feedback", "invalid"},
    {"borrowing", "borrowed", "result", "success"},
    {"repayment", "repaid", "result", "success"},
    {"borrowing", "stale-quote", "feedback", "stale"},
    {"repayment", "refused", "feedback", "declined"},
    {"repayment", "invalid-amount", "feedback", "invalid"},
  }) do
    assert(host.payment_feedback("feedback", case[1], case[2], 100, 250, false) == "feedback")
    assert(host.command() == case[3] and host.argument() == case[4], case[2])
  end
  return nil
end

return {cases = cases, routes = routes}

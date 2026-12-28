-- SPDX-License-Identifier: GPL-3.0-or-later

local operations = table.concat({
  "gateway-form", "voice-analysis", "company-contacts", "password", "public-service",
  "retained-lan", "view-selection", "view-command", "view-errors", "view-return", "view-transition",
  "criminal-records", "person-records", "stock-market", "account-registration",
  "bank-transfer", "console", "logs", "file-server", "challenge-errors",
  "computer-errors", "computer-continue", "computer-login", "challenge-choice",
}, " ")

local function order()
  return operations
end

return {order = order}

-- SPDX-License-Identifier: GPL-3.0-or-later

local prefix = "hacker-elite:desktop.bank."

local function loan_form(id, key, cash, principal, available, mode)
  host.integer_arg("cash", cash)
  host.integer_arg("principal", principal)
  if mode == "borrowing" then host.integer_arg("available", available) end
  host.text(id .. "summary", host.format(key .. "summary"), "body", 105, 145, 430, 55, "", "")
  host.text(id .. "amount-label", key .. "amount", "subtitle", 105, 220, 225, 22, "", "")
  host.region(id .. "amount", 105, 250, 170, 24, "focus", "")
  host.editor("amount", id .. "amount", "boxed")
  host.text(id .. "submit", key .. "submit", "button", 105, 300, 160, 24, "submit", "")
  host.text(id .. "cancel", key .. "cancel", "button", 280, 300, 120, 24, "cancel", "")
  host.inputs("", id .. "submit")
  for _, reason in ipairs({"invalid", "stale", "declined"}) do
    host.feedback(reason, key .. "title", key .. reason)
  end
end

local function loan_result(id, key, phase, paid, principal)
  local body = key .. "declined"
  if phase == "success" then
    host.integer_arg("amount", paid)
    host.integer_arg("principal", principal)
    body = host.format(key .. "paid")
  end
  host.text(id .. "result", body, "body", 105, 145, 430, 55, "", "")
  host.text(id .. "done", key .. "done", "button", 105, 230, 160, 24, "done", "")
end

local function compose(mode, phase, cash, principal, available, paid)
  local id = "loan-" .. mode .. "-"
  local key = prefix .. mode .. "."
  host.text(id .. "title", key .. "title", "title", 105, 95, 420, 30, "", "")
  if phase == "edit" then
    loan_form(id, key, cash, principal, available, mode)
  else
    loan_result(id, key, phase, paid, principal)
  end
end

return {compose = compose}

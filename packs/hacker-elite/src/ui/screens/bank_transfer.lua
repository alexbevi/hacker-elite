-- SPDX-License-Identifier: GPL-3.0-or-later
local imports = ...
local amount = imports["bank-amount"]
local loan = imports["loan-payment"]
local prefix = "hacker-elite:desktop.bank."
local transfer = prefix .. "transfer."
local fields = {
  {role = "source", id = "s_accno_value -1 -1", y = 150},
  {role = "destination-bank", id = "t_ip_value 0 0", y = 200},
  {role = "destination-account", id = "t_accno_value 0 0", y = 230},
  {role = "amount", id = "amount_value 0 0", y = 280},
}

local function heading(company, phase)
  local form = phase == "edit"
  local id = form and "dialogscreen_" or "messagescreen_"
  local subtitle = form and "subtitle" or phase .. ".subtitle"
  host.string_arg("bank", company)
  host.text(id .. "maintitle", host.format(transfer .. "title"), "title", 80, 60, 350, 25, "", "")
  host.text(id .. "subtitle", transfer .. subtitle, "subtitle", 80, 80, 350, 20, "", "")
end

local function transfer_form(address)
  local placeholder = transfer .. "placeholder"
  for i, field in ipairs(fields) do
    local label = transfer .. field.role
    host.text("bank_transfer_label_" .. (i - 1), label .. ".label", "button",
              100, field.y, 100, 15, "", label .. ".tooltip")
    local source = field.role == "source"
    host.region(field.id, 250, field.y, 200, 15, source and "" or "edit", source and "" or placeholder)
    host.editor(field.role, field.id, "text")
  end
  host.text("transfer 10 -1 " .. address, transfer .. "submit.label", "button",
            250, 330, 80, 15, "submit", transfer .. "submit.tooltip")
  host.text("cancel 3 -1 " .. address, transfer .. "cancel.label", "button",
            350, 330, 80, 15, "cancel", transfer .. "cancel.tooltip")
  host.inputs(placeholder, "")
  local title = transfer .. "error.title"
  host.feedback("invalid", title, transfer .. "invalid-amount.body")
  for _, reason in ipairs({"access", "proxy", "unsupported"}) do
    host.feedback(reason, title, transfer .. reason .. ".body")
  end
end

local function transfer_result(address, phase)
  host.text("messagescreen_message", transfer .. phase .. ".body", "body", 50, 120, 400, 245, "", "")
  host.reveal(2000)
  local ok = transfer .. "ok"
  local width = math.min(400, host.bytes(ok) * 10 + 20)
  host.text("messagescreen_click 3 " .. address, ok, "button", 320 - width // 2, 370, width, 20, "done", ok)
end

local function open()
  return "payment"
end

local function handle(state, action, running, mode, phase, value, destination, placeholder, source, bank)
  if mode ~= "transfer" and not running then return "" end
  if phase ~= "edit" then
    if action ~= "done" and action ~= "return" then return "" end
    host.command("menu", "bank.customer-menu")
  elseif action == "cancel" then
    host.command("menu", "bank.customer-menu")
  elseif action == "focus" then
    host.command("focus", "amount")
  elseif action == "submit" then
    if mode == "transfer" then
      local status, parsed = amount.transfer(value, destination, placeholder)
      if status == "submit" then
        host.submit_transfer(source:sub(1, 15), bank:sub(1, 23), destination:sub(1, 15), parsed)
      else
        host.command(status, "")
      end
    else
      local status, parsed = amount.loan(value)
      if status == "submit" then host.submit_loan(parsed)
      else host.command(status, "") end
    end
  else
    return ""
  end
  return state
end

local function compose(state, address, initial, count, selected, changed,
                       mode, phase, company, cash, principal, available, paid)
  if mode == "transfer" then
    heading(company, phase)
    if phase == "edit" then transfer_form(address) else transfer_result(address, phase) end
  else
    loan.compose(mode, phase, cash, principal, available, paid)
  end
  return "form"
end

return { open = open, handle = handle, compose = compose }

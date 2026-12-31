-- SPDX-License-Identifier: GPL-3.0-or-later

local name_tree = (...).name_tree
local month = 30 * 24 * 60 * 60
local collection_time = 60 * 60 + 60 + 1
local fee = 300
local text = "hacker-elite:membership-fee."
local sender = "Uplink Corporation"

local function next_deadline(date, initial)
  if initial then return date - date % month + month + collection_time end
  return date + month
end

local function debit_account(actor)
  if host.is_player(actor) then
    host.debit(actor, fee, text .. "receipt")
    return
  end
  local balance = host.person_balance(actor)
  local remaining = ((balance - fee + 0x80000000) & 0xffffffff) - 0x80000000
  host.set_person_balance(actor, remaining, text .. "receipt")
end

local function collect_from(actor)
  if host.has_account(actor) then debit_account(actor) end
  host.send_notice(actor, sender, text .. "sender", text .. "subject", text .. "body", "fee", fee)
end

local function collect(count)
  for _, actor in ipairs(name_tree.preorder(count, host.actor_compare)) do
    if host.rank(actor) > 0 then
      collect_from(actor)
    end
  end
  return nil
end

return {next_deadline = next_deadline, collect = collect}

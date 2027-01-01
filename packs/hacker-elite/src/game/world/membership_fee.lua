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

local function collect_from(actor)
  if host.has_account(actor) then
    local receipt = text .. "receipt"
    if host.is_player(actor) then
      host.debit_player(actor, fee, receipt)
    else
      host.debit_person("world.actor-account-debit", actor, fee, receipt)
    end
  end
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

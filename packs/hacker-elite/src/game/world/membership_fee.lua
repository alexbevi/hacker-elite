-- SPDX-License-Identifier: GPL-3.0-or-later

local month = 30 * 24 * 60 * 60
local collection_time = 60 * 60 + 60 + 1
local fee = 300
local text = "hacker-elite:membership-fee."

local function next_deadline(date, initial)
  if initial then return date - date % month + month + collection_time end
  return date + month
end

local function collect(count)
  for actor = 1, count do
    if host.rank(actor) > 0 then
      if host.has_account(actor) then host.debit(actor, fee, text .. "receipt") end
      host.notice(actor, fee, text .. "sender", text .. "subject", text .. "body")
    end
  end
  return nil
end

return {next_deadline = next_deadline, collect = collect}

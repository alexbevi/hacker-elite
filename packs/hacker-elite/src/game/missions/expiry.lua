-- SPDX-License-Identifier: GPL-3.0-or-later

local day = 24 * 60 * 60
local week = 7 * day
local offer_age = 30 * day
local news_age = 30 * day
local log_age = 40 * day

local function expire(now)
  local log_cutoff = now - log_age
  for index = 1, host.log_bank_count() do
    host.expire_log_bank(index, log_cutoff)
  end
  host.expire_news(now - news_age, true)
  local offer_cutoff = now - offer_age
  for index = host.offer_count(), 2, -1 do
    if host.offer_date(index) < offer_cutoff then
      host.remove(host.offer_id(index))
    end
  end
  return nil
end

local function next_deadline(date, initial)
  return initial and date or date + week
end

return {expire = expire, next_deadline = next_deadline}

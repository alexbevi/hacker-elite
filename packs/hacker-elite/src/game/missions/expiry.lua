-- SPDX-License-Identifier: GPL-3.0-or-later

local day = 24 * 60 * 60
local week = 7 * day
local offer_age = 30 * day
local news_age = 30 * day
local log_age = 40 * day

local function expire_after_first(count, date_at, remove_at, cutoff)
  for index = count, 2, -1 do
    if date_at(index) < cutoff then
      remove_at(index)
    end
  end
end

local function expire(now)
  local log_cutoff = now - log_age
  for index = 1, host.log_bank_count() do
    host.expire_log_bank(index, log_cutoff)
  end
  expire_after_first(host.news_count(), host.news_date, host.remove_news, now - news_age)
  expire_after_first(host.offer_count(), host.offer_date, function(index)
    host.remove(host.offer_id(index))
  end, now - offer_age)
  return nil
end

local function next_deadline(date, initial)
  return initial and date or date + week
end

return {expire = expire, next_deadline = next_deadline}

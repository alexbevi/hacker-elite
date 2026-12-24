-- SPDX-License-Identifier: GPL-3.0-or-later

local day = 24 * 60 * 60
local week = 7 * day
local offer_age = 30 * day
local news_age = 30 * day
local log_age = 40 * day

local function expire(now)
  if host.expire_logs then
    host.expire_logs(now - log_age)
    host.expire_news(now - news_age, true)
  end

  -- The native scan leaves the first offer in place.
  for index = host.offer_count(), 2, -1 do
    if host.offer_date(index) + offer_age < now then
      host.remove(host.offer_id(index))
    end
  end
  return nil
end

local function next_deadline(date, initial)
  return initial and date or date + week
end

return {expire = expire, next_deadline = next_deadline}

-- SPDX-License-Identifier: GPL-3.0-or-later

local target = "hacker-elite:missions.expire"
local now = 4000000
local cutoff = now - 2592000

local function cases()
  for _, name in ipairs({"boundaries", "past_boundary", "singleton", "empty", "cadence"}) do
    host.test(name, target, "")
  end
  return nil
end

local function log_housekeeping(date)
  host.stub_count("log_bank_count", 2)
  host.expect_integers("expire_log_bank", 1, date - 3456000)
  host.expect_integers("expire_log_bank", 2, date - 3456000)
end

local function news()
  host.stub_count("news_count", 4)
  host.stub_index_integer("news_date", 4, cutoff - 1)
  host.stub_index_integer("news_date", 3, cutoff + 120)
  host.stub_index_integer("news_date", 2, cutoff)
end

local function offers()
  host.stub_count("offer_count", 5)
  host.stub_index_integer("offer_date", 5, cutoff - 90)
  host.stub_index_integer("offer_date", 4, cutoff + 120)
  host.stub_index_integer("offer_date", 3, cutoff - 1)
  host.stub_index_integer("offer_date", 2, cutoff)
  host.stub_index_integer("offer_id", 5, 6)
  host.stub_index_integer("offer_id", 3, 4)
  host.stub_index_integer("offer_id", 2, 3)
end

local function boundaries()
  log_housekeeping(now)
  news()
  host.expect_integer("remove_news", 4)
  offers()
  host.expect_integer("remove", 6)
  host.expect_integer("remove", 4)
  host.expire(now)
  return nil
end

local function past_boundary()
  log_housekeeping(now + 1)
  news()
  host.expect_integer("remove_news", 4)
  host.expect_integer("remove_news", 2)
  offers()
  host.expect_integer("remove", 6)
  host.expect_integer("remove", 4)
  host.expect_integer("remove", 3)
  host.expire(now + 1)
  return nil
end

local function singleton()
  log_housekeeping(now)
  host.stub_count("news_count", 1)
  host.stub_count("offer_count", 1)
  host.expire(now)
  return nil
end

local function empty()
  host.stub_count("log_bank_count", 0)
  host.stub_count("news_count", 0)
  host.stub_count("offer_count", 0)
  host.expire(now)
  return nil
end

local function cadence()
  assert(host.next_deadline(now, true) == now)
  assert(host.next_deadline(now, false) == now + 604800)
  return nil
end

return {
  cases = cases,
  boundaries = boundaries,
  past_boundary = past_boundary,
  singleton = singleton,
  empty = empty,
  cadence = cadence,
}

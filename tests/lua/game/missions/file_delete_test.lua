-- SPDX-License-Identifier: GPL-3.0-or-later

local target = "hacker-elite:missions.file-delete"
local contact = "internal@Uplink.net"
local description = "Remove the report."
local body = "Claim\n" .. description

local function cases()
  for _, name in ipairs({ "unmatched_contact", "unmatched_body", "present_file", "absent_file", "unavailable_bank",
      "all_waits_for_news" }) do
    host.test(name, target, "")
  end
  return nil
end

local function evaluate(recipient, filename, news_known)
  return host.evaluate(recipient, body, contact, description, filename, false, false, "127.0.0.4", true, news_known)
end

local function check_file(presence, outcome)
  host.expect_strings_flag_result("contains", body, description, true)
  host.expect_text_result("file_presence", presence)
  assert(evaluate(contact, "Report", false) == outcome)
  return nil
end

local function unmatched_contact()
  for _, recipient in ipairs({ "internal@uplink.net", contact .. " " }) do
    assert(evaluate(recipient, "Report", false) == "unmatched")
  end
  return nil
end

local function unmatched_body()
  host.expect_strings_flag_result("contains", body, description, false)
  assert(evaluate(contact, "Report", false) == "unmatched")
  return nil
end

local function all_waits_for_news()
  host.expect_strings_flag_result("contains", body, description, true)
  host.expect_count("news_count", 0)
  assert(evaluate(contact, "ALL", true) == "awaiting-news")
  return nil
end

return {
  cases = cases,
  unmatched_contact = unmatched_contact,
  unmatched_body = unmatched_body,
  present_file = function() return check_file("present", "file-present") end,
  absent_file = function() return check_file("absent", "completed") end,
  unavailable_bank = function() return check_file("unavailable", "unsupported") end,
  all_waits_for_news = all_waits_for_news,
}

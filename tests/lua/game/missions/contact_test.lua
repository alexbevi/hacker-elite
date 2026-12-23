-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  for _, name in ipairs({"eligibility", "security", "raise", "advance", "refusal", "agreement"}) do
    host.test(name, "hacker-elite:missions.contact", "")
  end
  return nil
end

local function eligibility()
  assert(host.eligible(1, 2, false, "", 1, "") == "insufficient-rating")
  assert(host.eligible(2, 2, false, "", 1, "") == "unsupported")
  for _, history in ipairs({"", "None", "Convicted", "None\r"}) do
    assert(host.eligible(2, 2, true, history, 1, "") == "eligible")
  end
  assert(host.eligible(2, 2, true, "None\n", 1, "") == "criminal-refusal")
  assert(host.eligible(3, 2, true, "None\n", 1, "") == "eligible")
  assert(host.eligible(0, 2, true, "None", 6, "PLAYER") == "denied")
  assert(host.eligible(1, 2, true, "None", 6, "Other hacker") == "insufficient-rating")
  assert(host.eligible(2, 2, true, "None", 6, "Other hacker") == "eligible")
  assert(host.eligible(2, 2, true, "None\n", 6, "Other hacker") == "criminal-refusal")
  return nil
end

local function integer(key, value)
  host.stub_integer("mission_integer", key, value)
end

local function reply(key)
  host.expect_string("reply", "hacker-elite:missions.contact." .. key)
end

local function security()
  host.stub_flag("answer", "security", false)
  local bands = {"none", "none", "low", "low", "some", "some", "high", "high", "tight", "tight"}
  for level = 0, 20 do
    integer("difficulty", level)
    reply("security." .. (bands[level + 1] or "extreme"))
    if level >= 7 then reply("security.proxy.certain")
    elseif level >= 5 then reply("security.proxy.possible") end
    assert(host.question("security") == "answered")
  end
  integer("difficulty", 21)
  assert(host.question("security") == "unsupported")
  host.stub_flag("answer", "security", true)
  assert(host.question("security") == "answered")
  return nil
end

local function offer(money, upfront)
  integer("payment", 111)
  integer("status", 1)
  integer("rank", 10)
  host.stub_flag("mission_flag", "money-requested", money)
  host.stub_flag("mission_flag", "upfront-requested", upfront)
end

local function raise()
  offer(false, true)
  integer("acceptance", 2)
  integer("maximum", 155)
  reply("money.agreed")
  host.expect_string_integer("reply_integer", "payment", 155)
  host.expect_terms("terms", 155, 1, true, true)
  assert(host.question("more-money") == "answered")
  offer(true, true)
  reply("money.already")
  assert(host.question("more-money") == "answered")
  return nil
end

local function advance()
  offer(false, false)
  reply("half.agreed")
  host.expect_terms("terms", 111, 1, false, true)
  assert(host.question("half-upfront") == "answered")
  offer(false, true)
  reply("upfront.already")
  assert(host.question("all-upfront") == "answered")
  return nil
end

local function refusal()
  offer(true, true)
  integer("original-payment", 101)
  integer("original-status", 0)
  host.expect_terms("terms", 101, 0, true, true)
  assert(host.question("refuse") == "refused")
  return nil
end

local function agreement()
  offer(true, true)
  host.expect_integer_string("pay", 55, "hacker-elite:mail.payment.description")
  assert(host.question("agree") == "agreed")
  return nil
end

return { cases = cases, eligibility = eligibility, security = security, raise = raise,
  advance = advance, refusal = refusal, agreement = agreement }

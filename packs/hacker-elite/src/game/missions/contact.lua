-- SPDX-License-Identifier: GPL-3.0-or-later
local prefix = "hacker-elite:missions.contact."

local function eligible(rank, minimum, known, convictions, kind, hacker)
  if kind == 6 and hacker == "PLAYER" then return "denied" end
  if rank < minimum then return "insufficient-rating" end
  if not known then return "unsupported" end
  if rank == minimum then
    for i = 1, #convictions do
      if string.byte(convictions, i) == 10 then return "criminal-refusal" end
    end
  end
  return "eligible"
end

local function reply(key)
  host.reply(prefix .. key)
end

local function succeeds(threshold)
  if threshold <= 0 then return false end
  if threshold >= 100 then return true end
  local roll = (host.random(0, 0x7fffffff) * 100) >> 31
  return roll <= threshold
end

local security = {"none", "low", "some", "high", "tight", "extreme"}

local function information(question)
  local field = question == "money-reason" and "money" or question
  if host.answer(field) then return "answered" end
  if field == "security" then
    local difficulty = host.mission_integer("difficulty")
    if difficulty < 0 or difficulty > 20 then return "unsupported" end
    reply("security." .. security[math.min(difficulty // 2 + 1, #security)])
    if difficulty >= 7 then reply("security.proxy.certain")
    elseif difficulty >= 5 then reply("security.proxy.possible") end
  else
    reply(field == "money" and "money.standard" or "target.undisclosed")
  end
  return "answered"
end

local function negotiate(question, payment, status, money, upfront)
  local rank = host.mission_integer("rank")
  if question == "more-money" then
    if money then return reply("money.already") end
    -- The draw precedes the maximum check, even when no raise is possible.
    local accepted = succeeds((rank - 3 - host.mission_integer("acceptance")) * 30 + 90)
    local maximum = host.mission_integer("maximum")
    if accepted and maximum ~= 0 and maximum ~= payment then
      payment = maximum
      reply("money.agreed")
      host.reply_integer("payment", payment)
    else
      reply("money.refused")
    end
    host.terms(payment, status, true, upfront)
    return
  end

  if upfront then return reply("upfront.already") end
  local half = question == "half-upfront"
  local accepted = succeeds((rank - (half and 7 or 10)) * 10 + 100)
  if accepted then status = half and 1 or 2 end
  reply((half and "half." or "all.") .. (accepted and "agreed" or "refused"))
  host.terms(payment, status, money, true)
end

local function agree(payment, status)
  local description = "hacker-elite:mail.payment.description"
  if status == 1 then
    host.pay(payment < 0 and -((-payment) // 2) or payment // 2, description)
  elseif status == 2 then
    host.pay(payment, description)
  end
  return "agreed"
end

local function question(name)
  if name == "money-reason" or name == "target" or name == "security" then
    return information(name)
  end

  local integer = host.mission_integer
  local payment, status = integer("payment"), integer("status")
  if name == "agree" then return agree(payment, status) end

  local money = host.mission_flag("money-requested")
  local upfront = host.mission_flag("upfront-requested")
  if name == "refuse" then
    host.terms(integer("original-payment"), integer("original-status"), money, upfront)
    return "refused"
  end
  if name ~= "more-money" and name ~= "half-upfront" and name ~= "all-upfront" then
    error("Unsupported Contact question")
  end
  negotiate(name, payment, status, money, upfront)
  return "answered"
end

return { eligible = eligible, question = question }

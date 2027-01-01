local prefix = "hacker-elite:mail."
local internal = "internal@Uplink.net"
local uplink = {0, 1, 2, 6, 15, 35, 60, 90, 125, 160, 220, 300, 400, 600, 1000, 1500, 2500}
local neuromancer = {-1024, -512, -128, -32, -16, 0, 32, 64, 256, 1024, 2048}
local uplink_names = {"unregistered", "registered", "beginner", "novice", "confident", "intermediate", "skilled",
  "experienced", "knowledgeable", "uber_skilled", "professional", "elite", "mage", "expert", "veteran", "techno_mage", "terminal"}
local neuromancer_names = {"morally_bankrupt", "sociopathic", "indiscriminate", "notorious", "untrustworthy", "neutral",
  "aggressive", "single_minded", "activist", "anarchic", "revolutionary"}
local function rank(score, thresholds)
  for i = #thresholds, 1, -1 do
    if score >= thresholds[i] then return i - 1 end
  end
  return 0
end
local function reply(sender, subject, body)
  host.reply(sender, prefix .. "sender", prefix .. subject, prefix .. body)
  host.text("from", "sender", sender)
end
local function rating_message(kind, value, body)
  reply(internal, kind == "uplink" and (body == "uplink.down" and "uplink.warning" or "uplink.subject") or "neuromancer.subject", body)
  if body ~= "neuromancer.down" then host.text("body", "agent", host.agent()) end
  local names = kind == "uplink" and uplink_names or neuromancer_names
  host.reference("body", "rating", "hacker-elite:desktop.status.rating." .. kind .. "." .. names[value + 1])
end
local function change_uplink(delta, player)
  local score, old = host.rating("uplink_score"), host.rating("uplink")
  local current, credit = old, host.rating("credit")
  if delta == 0 or (delta < 0 and old < 3) then return score, current, credit end
  score = ((score + delta + 0x80000000) & 0xffffffff) - 0x80000000
  if delta < 0 then score = math.max(2, score) end
  current = rank(score, uplink)
  if score < 2 then score, current = 2, 2 end
  if player ~= false and current == 6 and old < 6 and not host.analysis() then
    host.reply("Uplink Corporation", prefix .. "skilled.from", prefix .. "skilled.subject", prefix .. "skilled.body")
  end
  if current > old then
    rating_message("uplink", current, "uplink.up")
    credit = math.max(credit, current)
  elseif current < old then
    rating_message("uplink", current, "uplink.down")
  end
  return score, current, credit
end
local function change_neuromancer(delta)
  local neuro_score, old_neuro = host.rating("neuromancer_score"), host.rating("neuromancer")
  neuro_score = ((neuro_score + delta + 0x80000000) & 0xffffffff) - 0x80000000
  local neuro = rank(neuro_score, neuromancer)
  if neuro > old_neuro then rating_message("neuromancer", neuro, "neuromancer.up") end
  if neuro < old_neuro then rating_message("neuromancer", neuro, "neuromancer.down") end
  return neuro_score, neuro
end
local function award(index, payment)
  payment = payment or host.mission(index, "payment")
  local status = host.mission(index, "payment_status")
  local amount, body = payment, "completed.full"
  if status == 1 then
    amount = payment < 0 and -((-payment) // 2) or payment // 2
    body = "completed.half"
  elseif status ~= 0 then
    body = "completed.paid"
  end
  reply(host.contact(index), "completed.subject", body)
  if status == 0 or status == 1 then host.integer("body", "payment", amount) end
  host.employer(index, "body", "employer")
  if status == 0 or status == 1 then host.pay(amount, prefix .. "payment.description") end

  local difficulty = host.mission(index, "difficulty")
  local score, current, credit = change_uplink(difficulty)
  local kind = host.mission(index, "type")
  local neuro_score, neuro = change_neuromancer(kind == 2 and 5 or kind == 4 and -5 or kind == 5 and -20 or
    kind == 6 and -30 or kind == 7 and -10 or kind == 8 and 30 or kind == 10 and -60 or 0)
  host.ratings(score, neuro_score, current, neuro, credit)
  if kind == 7 then host.transfer_consequence(index) end
  if kind == 6 then host.trace_consequence(index) end
  if host.all_file_claim and host.all_file_claim(index) then host.file_consequence(index) end
  host.hide_links(index)
  host.complete(index)
  return true
end
local function abandon()
  if host.mission_count() ~= 1 then return "unsupported" end
  local kind = host.mission(0, "type")
  if kind ~= 0 and kind ~= 1 and kind ~= 2 and kind ~= 3 and kind ~= 4 and kind ~= 20 and
      (kind ~= 5 or not host.frame_user_result) and
      (kind ~= 7 or not host.account_change_result) and
      (kind ~= 6 or not host.trace_user_result) and
      (kind ~= 8 or not host.remove_computer_result) and
      (kind ~= 10 or not host.remove_user_result) then return "unsupported" end
  local employer = host.employer_name(0)
  if employer == "" and host.contact(0) == internal then employer = "Uplink" end
  if employer == "" and kind == 0 then employer = host.contact(0) end
  if employer == "" then return "unsupported" end
  local score, current, credit = change_uplink(-2 * host.mission(0, "difficulty"))
  host.ratings(score, host.rating("neuromancer_score"), current, host.rating("neuromancer"), credit)
  if kind == 20 then
    host.select_fine_followup(0, "missions.fine-failure")
    host.reply(employer, prefix .. "failed.from", prefix .. "fine.failed.subject", prefix .. "fine.failed.body")
  else
    host.reply(employer, prefix .. "failed.from", prefix .. "failed.subject", prefix .. "failed.abandoned")
  end
  host.employer(0, "from", "employer")
  if kind ~= 20 then host.mission_description(0, "body", "description") end
  host.failure(0)
  return "processed"
end
local function actor_ratings_create(kind, requested)
  local score, current, credit, neuro_score, neuro = 0, 0, 0, 0, 0
  if kind == "agent" then
    assert(requested >= 0 and requested < #uplink)
    score, current = uplink[requested + 1], requested
    credit = math.max(host.value("credit"), requested)
    neuro_score, neuro = host.value("neuromancer_score"), host.value("neuromancer")
  else assert(kind == "person" or kind == "mailbox") end
  host.set("uplink", current)
  host.set("uplink_score", score)
  host.set("neuromancer", neuro)
  host.set("neuromancer_score", neuro_score)
  host.set("credit", credit)
  return nil
end
local function actor_ratings_prepare(kind)
  assert(kind == "person" or kind == "agent" or kind == "mailbox")
  return nil
end
local function rating_change(field, delta, player)
  if field == "uplink" then
    local score, current, credit = change_uplink(delta, player)
    host.ratings(score, host.rating("neuromancer_score"), current, host.rating("neuromancer"), credit)
  else
    assert(field == "neuromancer")
    local score, current = change_neuromancer(delta)
    host.ratings(host.rating("uplink_score"), score, host.rating("uplink"), current, host.rating("credit"))
  end
  return nil
end
return {
  preserve_history = function() return true end,
  rating_change = rating_change,
  actor_ratings_create = actor_ratings_create,
  actor_ratings_prepare = actor_ratings_prepare,
  targetable = function(address)
    if address == "128.185.0.4" then return "protected" end
    return "unsupported"
  end,
  initialize = function(u, n, c)
    assert(u >= 0 and u < #uplink and n >= 0 and n < #neuromancer)
    host.ratings(uplink[u + 1], neuromancer[n + 1], u, n, c)
    return nil
  end,
  route = function(recipient, agent)
    if recipient == "PLAYER" or recipient == agent then return "PLAYER" end
    if recipient == internal then return internal end
    if host.person_recipient_known and host.person_recipient_known() then return recipient end
    for i = 0, host.mailbox_count() - 1 do
      if recipient == host.mailbox_name(i) then return recipient end
    end
    return ""
  end,
  process = function(event)
    if event == "gateway-escape" then
      reply("Uplink Corporation", "gateway_seizure.subject", "gateway_seizure.body")
      local neuro_score, neuro = change_neuromancer(host.rating_delta("neuromancer"))
      local score, current, credit = change_uplink(host.rating_delta("uplink"))
      host.ratings(score, neuro_score, current, neuro, credit)
      return "processed"
    end
    if event == "abandon" then return abandon() end
    if event == "bounce" then
      if host.sender() ~= "PLAYER" then return "unsupported" end
      reply("MAIL SERVER", "returned.subject", "returned.body")
      host.text("body", "body", host.body())
      return "processed"
    end
    if host.sender() ~= "PLAYER" then return "processed" end
    local i = 0
    while i < host.mission_count() do
      if host.contact(i) == host.mailbox() and host.has_claim(i) then
        local kind = host.mission(i, "type")
        if kind == 20 then
          if host.contains(host.body(), host.claim_description(i)) then
            local fine = host.fine_result(i)
            if fine ~= "paid" and fine ~= "unpaid" then return "unsupported" end
            reply(host.contact(i), "fine." .. fine .. ".subject", "fine." .. fine .. ".body")
            host.text("body", "offence", host.fine_offence(i))
            if fine == "paid" then host.complete(i) end
          end
        elseif kind == 0 then
          if host.campaign_assignment and host.contains(host.body(), host.claim_description(i)) then
            host.campaign_assignment(i)
          end
        else
          if kind ~= 1 and kind ~= 2 and kind ~= 3 and kind ~= 4 and
              (kind ~= 5 or not host.frame_user_result) and
              (kind ~= 7 or not host.account_change_result) and
              (kind ~= 6 or not host.trace_user_result) and
              (kind ~= 8 or not host.remove_computer_result) and
              (kind ~= 10 or not host.remove_user_result) then return "unsupported" end
          local outcome
          if kind == 7 then
            if host.contains(host.body(), host.claim_description(i)) then outcome = host.account_change_result(i)
            else outcome = "unmatched" end
          elseif kind == 6 then
            if host.contains(host.body(), host.claim_description(i)) then outcome = host.trace_user_result(i)
            else outcome = "unmatched" end
          elseif kind == 8 then
            if host.contains(host.body(), host.claim_description(i)) then outcome = host.remove_computer_result(i)
            else outcome = "unmatched" end
          elseif kind == 5 then
            if host.contains(host.body(), host.claim_description(i)) then outcome = host.frame_user_result(i)
            else outcome = "unmatched" end
          elseif kind == 10 then
            if host.contains(host.body(), host.claim_description(i)) then outcome = host.remove_user_result(i)
            else outcome = "unmatched" end
          elseif kind == 4 then outcome = host.record_result(i)
          elseif kind == 3 then outcome = host.financial_result(i)
          elseif kind == 1 and host.all_theft and host.all_theft(i) then
            if host.contains(host.body(), host.claim_description(i)) then outcome = host.theft_result(i)
            else outcome = "unmatched" end
          else outcome = host.file_result(i) end
          if outcome == "completed" or outcome == "partial" or outcome == "completed-destruction" then
            local payment
            if outcome == "partial" then
              if kind == 8 then
                local original = host.mission(i, "payment")
                payment = original < 0 and -((-original) // 2) or original // 2
                reply(host.contact(i), "destruction.partial.subject", "destruction.partial.body")
              else
                payment = host.theft_payment(i)
                reply(host.contact(i), "theft.partial.subject", "theft.partial.body")
                host.text("body", "payment", tostring(payment))
              end
            end
            if kind == 6 then host.identify_hacker(i) end
            if kind == 10 then host.record_life_ruined(i) end
            if kind == 5 then
              host.record_life_ruined(i)
              if outcome == "completed-destruction" then host.record_destruction(i) end
            end
            if kind == 8 and outcome == "completed" then host.record_destruction(i) end
            if not award(i, payment) then return "unsupported" end
          elseif outcome == "missing-files" or outcome == "encrypted-files" or
              outcome == "insufficient-data" or outcome == "insufficient-encrypted-data" then
            reply(host.contact(i), "incomplete.subject", "theft." .. outcome)
          elseif outcome == "missing-file" then
            reply(host.contact(i), "incomplete.subject", "incomplete.missing")
          elseif outcome == "encrypted-file" then
            reply(host.contact(i), "incomplete.subject", "incomplete.encrypted")
            host.integer("body", "level", host.encryption())
          elseif outcome == "file-present" then
            reply(host.contact(i), "incomplete.subject", "incomplete.not-deleted")
          elseif outcome == "awaiting-news" then
            reply(host.contact(i), "incomplete.subject", kind == 5 and "incomplete.frame-user" or
              kind == 8 and "incomplete.destruction" or kind == 10 and "incomplete.remove-user" or "incomplete.damage")
          elseif outcome == "wrong-crime" then
            local employer = host.employer_name(i)
            if employer == "" and host.contact(i) == internal then employer = "Uplink" end
            if employer == "" then return "unsupported" end
            local score, current, credit = change_uplink(-2 * host.mission(i, "difficulty"))
            host.ratings(score, host.rating("neuromancer_score"), current, host.rating("neuromancer"), credit)
            host.reply(employer, prefix .. "failed.from", prefix .. "failed.subject", prefix .. "failed.frame-user")
            host.employer(i, "from", "employer")
            host.mission_description(i, "body", "description")
          elseif outcome == "unchanged" then
            reply(host.contact(i), "incomplete.subject", "incomplete.not-changed")
          elseif outcome == "inaccurate" then
            reply(host.contact(i), "incomplete.subject", "incomplete.inaccurate")
          elseif outcome == "receiver-only" then
            reply(host.contact(i), "incomplete.subject", "incomplete.trace-user.receiver-only")
          elseif outcome == "not-responsible" then
            reply(host.contact(i), "incomplete.subject", kind == 6 and
              "incomplete.trace-user.not-responsible" or "incomplete.not-responsible")
          elseif outcome == "rejected" then
            reply(host.contact(i), "incomplete.subject", "incomplete.rejected")
          elseif outcome == "not-transferred" or outcome == "incorrect-amount" then
            reply(host.contact(i), "incomplete.subject", "incomplete." .. outcome)
          elseif outcome ~= "unmatched" then
            return "unsupported"
          end
        end
      end
      i = i + 1
    end
    return "processed"
  end
}

local base = "org.hackerelite.base:mail."
local own = "org.example.mail:"
local internal = "internal@Uplink.net"
local function reply(sender, subject, body)
  host.reply(sender, base .. "sender", subject, body)
  host.text("from", "sender", sender)
end
return {
  targetable = function(address)
    if address == "128.185.0.4" then return "targetable" end
    return "unsupported"
  end,
  initialize = function(u, n, c)
    host.ratings(u, 0, u, n, c)
    return nil
  end,
  route = function(recipient, agent)
    if recipient == "PLAYER" or recipient == agent then return "PLAYER" end
    if recipient == internal or recipient == "training@example" then return recipient end
    return ""
  end,
  process = function(event)
    if event == "bounce" then
      if host.sender() ~= "PLAYER" then return "unsupported" end
      reply("MAIL SERVER", base .. "returned.subject", base .. "returned.body")
      host.text("body", "body", host.body())
      return "processed"
    end
    if host.sender() ~= "PLAYER" then return "processed" end
    local i = 0
    while i < host.mission_count() do
      if host.contact(i) == host.mailbox() and host.has_claim(i) then
        if host.mission(i, "type") ~= 1 then return "unsupported" end
        local outcome = host.file_result(i)
        if outcome == "completed" then
          reply(host.contact(i), own .. "accepted.subject", own .. "accepted.body")
          host.text("body", "agent", host.agent())
          host.pay(25, own .. "payment")
          host.ratings(host.rating("uplink_score") + 5, host.rating("neuromancer_score"), 3,
            host.rating("neuromancer"), host.rating("credit"))
          host.hide_links(i)
          host.complete(i)
        elseif outcome == "unsupported" then
          return "unsupported"
        elseif outcome ~= "unmatched" then
          reply(host.contact(i), own .. "declined.subject", own .. "declined.body")
        end
      end
      i = i + 1
    end
    return "processed"
  end
}

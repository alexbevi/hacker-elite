return {
  choose = function(saved, roster_count)
    if saved == -1 then return roster_count == 0 end
    return saved == 1
  end,
  after = function(event)
    if event == "new-user" then return true end
    if event == "return-to-login" or event == "resume" or event == "gateway-connected"
      or event == "gateway-booted" or event == "logoff" then return false end
    error("Unknown startup transition")
  end
}

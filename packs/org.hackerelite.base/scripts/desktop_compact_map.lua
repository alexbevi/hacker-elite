return {
  advance = function(elapsed)
    return elapsed > 100
  end,
  activate = function(action, connected)
    if action == "expand" then
      host.expand()
    elseif connected then
      host.disconnect()
    end
    return nil
  end
}

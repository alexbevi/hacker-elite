return {
  activate = function(action, address, display)
    if action == "connect" then
      host.request_connect()
    elseif action == "remove" then
      if address ~= "458.615.48.651" then host.remove() end
    elseif action == "display" then
      host.set_display((display + 1) % 3)
    end
    return nil
  end
}

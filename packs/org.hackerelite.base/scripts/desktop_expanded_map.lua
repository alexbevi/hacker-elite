return {
  present = function(display, saved, routed, localhost, referenced)
    if not (localhost or routed or (saved and display > 0)) then return "hidden" end
    if referenced then return "green" end
    if display == 2 then return "orange" end
    return "white"
  end,
  advance = function(elapsed)
    return elapsed > 200
  end,
  activate = function(action, address, connected, hops, proposed_zoom)
    if action == "zoom-in" or action == "zoom-out" or action == "zoom" then
      host.set_zoom(proposed_zoom)
    elseif action == "location" or action == "load" then
      if connected then
        host.status("org.hackerelite.base:map.expanded.cannot-modify", 50)
      else
        host.request(action == "location" and "edit" or "load", address)
      end
    elseif action == "cancel" then
      host.request((connected or hops == 1) and "close" or "reset", "")
    elseif action == "connect" then
      host.request(connected and "disconnect" or "connect", "")
    elseif action == "save" then
      host.save_route()
      host.status("org.hackerelite.base:map.expanded.connection-saved", 50)
    elseif action == "close" then
      host.request("close", "")
    else
      error("Unknown expanded map action")
    end
    return nil
  end
}

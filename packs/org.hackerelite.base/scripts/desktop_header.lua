return {
  select = function(speed)
    if speed == 0 then
      host.pause("org.hackerelite.base:hud.pause.title", "org.hackerelite.base:hud.pause.body")
    else
      host.set_speed(speed)
    end
    return nil
  end,
  resume = function()
    host.set_speed(1)
    return nil
  end,
  logoff = function()
    host.request_logoff()
    return nil
  end
}

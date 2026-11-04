local cities = { "london", "tokyo", "los-angeles", "new-york", "chicago", "moscow", "hong-kong", "sydney" }
return {
  start = function()
    host.present("org.hackerelite.base:gateway.title", "org.hackerelite.base:gateway.help", 2000)
    for i = 1, #cities do
      host.location(i - 1, host.coordinate(i - 1, "x"), host.coordinate(i - 1, "y"),
        "org.hackerelite.base:gateway.city." .. cities[i], "org.hackerelite.base:gateway.location-tooltip")
    end
    return nil
  end,
  activate = function(index)
    host.request_gateway(index)
    return nil
  end
}

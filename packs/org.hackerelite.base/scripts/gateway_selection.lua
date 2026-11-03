local cities = { "london", "tokyo", "los-angeles", "new-york", "chicago", "moscow", "hong-kong", "sydney" }
local original = { {282,69}, {514,104}, {91,125}, {171,98}, {138,88}, {331,70}, {485,133}, {547,244} }
local defcon = { {295,75}, {527,103}, {99,106}, {175,94}, {151,91}, {356,65}, {483,126}, {545,226} }
return {
  start = function()
    host.present("org.hackerelite.base:gateway.title", "org.hackerelite.base:gateway.help", 2000)
    local points = host.defcon_map() and defcon or original
    for i = 1, #cities do
      host.location(i - 1, points[i][1], points[i][2],
        "org.hackerelite.base:gateway.city." .. cities[i], "org.hackerelite.base:gateway.location-tooltip")
    end
    return nil
  end,
  activate = function(index)
    host.request_gateway(index)
    return nil
  end
}

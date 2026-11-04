local original = { {282,69}, {514,104}, {91,125}, {171,98}, {138,88}, {331,70}, {485,133}, {547,244} }
local defcon = { {295,75}, {527,103}, {99,106}, {175,94}, {151,91}, {356,65}, {483,126}, {545,226} }
return {
  coordinate = function(index, use_defcon, axis)
    local points = use_defcon and defcon or original
    return points[index + 1][axis == "x" and 1 or 2]
  end
}

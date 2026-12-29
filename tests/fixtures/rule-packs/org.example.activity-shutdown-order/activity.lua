-- SPDX-License-Identifier: GPL-3.0-or-later
local sequences = {
    [181] = "format-files stop untrack",
    [182] = "recover stop",
    [183] = "stop stop",
    [184] = "format-files",
    [185] = "stop unknown",
}

return {update = function(computers)
    for index = 1, computers do
        host.random(0, 999)
        host.shutdown_infected_in_order(index, assert(sequences[host.infection_age(index)]))
    end
    return nil
end}

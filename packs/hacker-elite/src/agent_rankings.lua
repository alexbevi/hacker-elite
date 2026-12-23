-- SPDX-License-Identifier: GPL-3.0-or-later
return {
    open = function(player_rank)
        local agents = {}
        for index = 0, host.count() - 1 do
            agents[#agents + 1] = {index = index, score = host.score(index)}
        end
        table.sort(agents, function(a, b)
            if a.score == b.score then return a.index > b.index end
            return a.score > b.score
        end)
        for position, agent in ipairs(agents) do
            if position <= 10 then
                host.row(agent.index, position)
            elseif host.player(agent.index) then
                local index = position - 1
                local rank = position
                if player_rank == 1 then rank = index * 3 + host.draw(20) + 1
                elseif player_rank == 2 then rank = index * 2 + host.draw(10) + 1 end
                host.row(agent.index, rank)
                break
            end
        end
        return nil
    end
}
